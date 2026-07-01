/*
Copyright 2026 The DagFrame Authors

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/dag_schema.pb.h"
#include "core/dag_schema_dict.h"
#include "core/node_context.h"
#include "core/node_def.pb.h"
#include "core/op/op_base.h"
#include "core/op/op_manager.h"
#include "core/rank_list.h"
#include "tbb/concurrent_unordered_map.h"
#include "util/job_waiter.h"
#include "util/thread_pool.h"

namespace dag_frame {

// Forward declarations
class Graph;
class Node;
class Edge;
class NodeWrapper;

// Node type enumeration
enum class NodeType {
  kBase = 0,       // Base synchronous node
  kAsync = 1,      // Asynchronous node
  kPartition = 2,  // Partition node for parallel processing
};

// Base node class for synchronous execution.
// Subclasses must implement DoWork() to define the node's behavior.
class Node {
  friend class Graph;
  friend class SubGraph;
  friend class NodeContext;
  friend class NodeWrapper;
  friend class NodeRegister;

 public:
  // Constructs a node with the given construction options.
  explicit Node(const NodeConstruction& option) : option_(option) {}

  // Virtual destructor for proper cleanup of derived classes.
  virtual ~Node() = default;

  // Returns the name of this node.
  inline const std::string& Name() const { return option_.Name(); }

  // Returns the construction options for this node.
  inline const NodeConstruction& Option() const { return option_; }

  // Returns true if this node is of the specified type.
  // Returns true if the node type matches.
  virtual bool IsNodeType(NodeType type) const { return type == NodeType::kBase; }

 protected:
  // Performs the node's main work. Subclasses must implement this method.
  // This is called by the framework when the node is executed.
  // Parameters:
  //   context - The node context containing inputs, outputs, and other execution data
  virtual void DoWork(NodeContext* context) const;

  // Called before DoWork() to allow custom pre-processing.
  // Override this method to add custom logic before the main work.
  // Parameters:
  //   context - The node context
  virtual void CustomPreWork([[maybe_unused]] NodeContext* context) const {}

  // Called after DoWork() to allow custom post-processing.
  // Override this method to add custom logic after the main work.
  // Parameters:
  //   context - The node context
  virtual void CustomPostWork([[maybe_unused]] NodeContext* context) const {}

  // Executes all operations (ops) associated with this node.
  // This is called internally by the framework.
  // Parameters:
  //   context - The node context
  void ExecuteOps(NodeContext* context) const;

  // Submits a task to the thread pool for asynchronous execution.
  // Parameters:
  //   task - The closure to execute
  void SubmitTask(Callback task) const { thread_pool_->AddTask(std::move(task)); }

  // Called during node initialization. Override for custom initialization.
  // Parameters:
  //   context - The node context
  virtual void InitOnStartup([[maybe_unused]] NodeContext* context) const {}

 private:
  // Internal pre-work processing.
  void PreWork(NodeContext* context) const {
    CustomPreWork(context);
    DAG_DEBUG << "Dag graph: Run node " << Name();
  }

  // Internal post-work processing.
  void PostWork(NodeContext* context) const {
    CustomPostWork(context);
    DAG_DEBUG << Name() << " complete";
  }

  // Disallow copy and assignment.
  Node& operator=(Node&) = delete;
  Node& operator=(const Node&) = delete;

  // Returns the class name of this node.
  std::string ClassName() const;

  // Executes a loop operation.
  void ExecuteLoop(NodeContext* context, const LoopSchema& loop,
                   const ConditionFunctionSchema& condition_function) const;

  // Executes a function operation.
  // Returns true if execution succeeded.
  bool ExecuteFunction(NodeContext* context, const ConditionFunctionSchema& function) const;

  // Executes next-level function operations.
  // Returns true if execution succeeded.
  bool ExecuteNextLevelFunction(
      NodeContext* context,
      const google::protobuf::RepeatedPtrField<ConditionFunctionSchema>& condition_functions) const;

  // Checks if a condition is satisfied.
  // Returns true if the condition is satisfied.
  bool CheckCondition(NodeContext* context, const ConditionSchema& op_schema) const;

  // Executes a single operation.
  // Returns true if execution succeeded.
  bool ExecuteOneOp(NodeContext* context, const OpSchema& op_schema) const;

  // The node construction options.
  const NodeConstruction& option_;

  // Pointer to the thread pool for task execution.
  util::ThreadPool* thread_pool_ = nullptr;
};

// Asynchronous node class for I/O-bound or long-running operations.
// Subclasses must implement AsyncDoWork() to define async behavior.
class AsyncNode : public Node {
 public:
  explicit AsyncNode(const NodeConstruction& option) : Node(option) {}
  virtual ~AsyncNode() = default;

  // Performs asynchronous work. Subclasses must implement this method.
  // After completing the async work, the implementation must call done->Run()
  // to signal completion and continue execution.
  // Parameters:
  //   context - The node context
  //   done - The closure to call when async work is complete
  virtual void AsyncDoWork(NodeContext* context, Callback done) const;

  // Returns true if this node is an async node.
  bool IsNodeType(NodeType type) const override { return type == NodeType::kAsync; }
};

// Partition node class for parallel processing of data partitions.
// The work is divided into multiple partitions and executed in parallel.
class PartitionNode : public Node {
 public:
  explicit PartitionNode(const NodeConstruction& option) : Node(option) {}
  virtual ~PartitionNode() = default;

  // Performs work on a specific partition. Subclasses must implement this method.
  // Parameters:
  //   context - The node context
  //   partition_index - The index of the partition to process
  virtual void PartitionDoWork(NodeContext* context, int32_t partition_index) const = 0;

  // Performs asynchronous work by dividing it into partitions.
  // Each partition is executed in parallel using the thread pool.
  // After all partitions complete, done() is called to continue execution.
  virtual void AsyncDoWork(NodeContext* context, Callback done) const {
    auto counter = std::make_shared<std::atomic<int32_t>>(0);
    auto shared_done = std::make_shared<Callback>(std::move(done));

    for (int32_t index = 0; index < partition_num_; ++index) {
      SubmitTask([this, context, index, counter, shared_done]() {
        this->PartitionDoWork(context, index);
        if (++(*counter) == this->partition_num_) {
          (*shared_done)();
        }
      });
    }
  }

  // Sets the number of partitions.
  virtual void SetPartitionNum(int32_t partition_num) { partition_num_ = partition_num; }

  // Returns the number of partitions.
  virtual int32_t PartitionNum() const { return partition_num_; }

  // Returns true if this node is a partition node.
  bool IsNodeType(NodeType type) const override { return type == NodeType::kPartition; }

 private:

  // The number of partitions to divide work into.
  int32_t partition_num_ = 1;
};

// Represents a directed edge between two nodes in the DAG.
// An edge defines the data flow from a source node's output to a
// destination node's input.
class Edge {
  friend class Graph;
  friend class SubGraph;

 public:
  // Constructs an edge connecting a source node to a destination node.
  // Parameters:
  //   src - The source (producer) node
  //   output_index - The index of the source node's output
  //   dst - The destination (consumer) node
  //   input_index - The index of the destination node's input
  Edge(NodeWrapper* src, size_t output_index, NodeWrapper* dst, size_t input_index)
      : src_(src), dst_(dst), output_index_(output_index), input_index_(input_index) {}

 private:
  // The source node that produces the data for this edge.
  NodeWrapper* src_ = nullptr;

  // The destination node that consumes the data from this edge.
  NodeWrapper* dst_ = nullptr;

  // The index of the output from the source node.
  // A source node may have multiple output edges.
  size_t output_index_;

  // The index of the input to the destination node.
  // A destination node may have multiple input edges.
  size_t input_index_;
};

// Wrapper class for Node that manages execution state and dependencies.
// This class tracks incoming/outgoing edges and manages the execution
// of the wrapped node.
class NodeWrapper {
  friend class Graph;
  friend class SubGraph;

 public:
  NodeWrapper();

 private:
  // Executes the wrapped node.
  // Parameters:
  //   done - Callback to invoke when execution is complete
  void Execute(Callback done);

  // Returns true if this node has no outgoing edges (is an end node).
  inline bool IsEnd() const { return out_edges_.empty(); }

  // Increments the call counter and returns true when all parent nodes
  // have called this node (ready to execute).
  inline bool Call() { return ++called_counter_ == in_edges_.size(); }

  // Continues execution after the node's work is complete.
  // Traverses outgoing edges to execute child nodes.
  // Parameters:
  //   done - Callback to invoke when continuation is complete
  void Continue(Callback done);

  // Asynchronously continues execution.
  // Parameters:
  //   done - Callback to invoke when continuation is complete
  void AsyncContinue(Callback done);

  // Checks if the node context is valid.
  // Returns true if the context is valid.
  bool CheckContext() const;

  // Clears the node wrapper state for reuse.
  void Clear();

  // The wrapped node.
  const Node* node_ = nullptr;

  // The node's execution context.
  NodeContext* node_context_ = nullptr;

  // Incoming edges from parent nodes.
  std::vector<Edge*> in_edges_;

  // Outgoing edges to child nodes.
  std::vector<Edge*> out_edges_;

  // Counter tracking how many times this node has been called by parents.
  // This is reset after each execution.
  std::atomic<uint32_t> called_counter_;
};

// Marker type for static initialization of nodes.
// This is used by the REGISTER_NODE macro to ensure nodes are
// registered at program startup.
struct InitOnStartupMarker {
  InitOnStartupMarker operator<<(InitOnStartupMarker) const { return *this; }

  template <typename T>
  InitOnStartupMarker operator<<(T&& v) const {
    return std::forward<T>(v)();
  }
};

// Abstract factory class for creating Node instances.
// Subclasses implement the Create() method to instantiate specific node types.
class NodeFactory {
 public:
  virtual ~NodeFactory() = default;

  // Creates a node instance with the given construction options.
  // Parameters:
  //   option - The node construction options
  // Returns a pointer to the created node. Caller takes ownership.
  virtual Node* Create(const NodeConstruction& option) = 0;
};

// Singleton registry for managing node factories and instances.
// This class handles node registration, creation, and lifecycle management.
class NodeRegister {
 public:
  NodeRegister();

  // Constructor for registering a factory by class name.
  // Parameters:
  //   class_name - The name of the node class
  //   f - The factory for creating nodes of this class
  NodeRegister(const std::string& class_name, std::unique_ptr<NodeFactory> f);

  // Constructor for registering a factory function.
  // Parameters:
  //   class_name - The name of the node class
  //   create_fn - Function pointer for creating nodes
  NodeRegister(const std::string& class_name, Node* (*create_fn)(const NodeConstruction&));

  ~NodeRegister();

  // Internal initialization method.
  // Parameters:
  //   name - The node name
  //   f - The factory to register
  void InitInternal(const std::string& name, std::unique_ptr<NodeFactory> f);

  // Adds a new node definition to the registry.
  // Returns a pointer to the newly created NodeDef.
  NodeDef* AddNodeDef();

  // Returns the singleton instance of NodeRegister (Meyers singleton, thread-safe since C++11).
  static NodeRegister& GetInstance() {
    static NodeRegister instance;
    return instance;
  }

  // Creates a node instance with the given construction options.
  // Parameters:
  //   node_construction - The node construction options
  // Returns a pointer to the created node.
  Node* CreateNode(const NodeConstruction& node_construction);

  // Creates all registered node instances.
  // Parameters:
  //   thread_pool - Optional thread pool for node execution
  void CreateNodes(util::ThreadPool* thread_pool = nullptr);

  // Clears and destroys all node instances.
  void ClearNodes();

  // Returns a map of all registered node instances.
  inline const std::map<std::string, Node*>& GetNodes() const { return nodes_; }

  // Returns the number of registered nodes.
  size_t NodeNum() const { return nodes_.size(); }

  // Returns a marker for static initialization.
  InitOnStartupMarker operator()() { return InitOnStartupMarker(); }

 private:
  // Factory implementation that uses a function pointer.
  struct PtrNodeFactory : public NodeFactory {
    explicit PtrNodeFactory(Node* (*create_func)(const NodeConstruction&))
        : create_func_(create_func) {}

    Node* Create(const NodeConstruction& option) override { return (*create_func_)(option); }

    Node* (*create_func_)(const NodeConstruction&);
  };

  // Returns all node definitions.
  inline const std::vector<NodeDef>& GetNodeDefs() const { return node_defs_; }

  // Registers a factory for a node class.
  // Parameters:
  //   class_name - The name of the node class
  //   f - The factory to register
  void Add(const std::string& class_name, std::unique_ptr<NodeFactory> f) {
    if (factorys_.find(class_name) == factorys_.end()) {
      factorys_[class_name] = std::move(f);
    }
  }

  // DAG schema configuration dictionary.
  DagSchemaDict dag_schema_dict_;

  // Map of class names to their factories.
  std::map<std::string, std::unique_ptr<NodeFactory>> factorys_;

  // Vector of node definitions (protobuf format).
  std::vector<NodeDef> node_defs_;

  // Map of node names to node instances.
  std::map<std::string, Node*> nodes_;

  // Vector of node construction options.
  std::vector<NodeConstruction*> node_constructions_;
};

// Builder class for constructing NodeDef protobuf messages.
// This class provides a fluent interface for defining node properties,
// inputs, and outputs.
class NodeDefBuilder {
 public:
  // Constructs a NodeDefBuilder for a node.
  // Parameters:
  //   class_name - The C++ class name of the node
  //   node_name - The unique name for this node instance
  explicit NodeDefBuilder(const char class_name[], const char node_name[]) {
    node_def_ = NodeRegister::GetInstance().AddNodeDef();
    node_def_->set_class_name(class_name);
    node_def_->set_name(node_name);
#ifdef ENABLE_DEBUG
    LOG(ERROR) << "NodeDefBuilder name: " << node_def_->name();
#endif
  }

  // Adds a string attribute to the node definition.
  // Parameters:
  //   name - The attribute name
  //   default_value - The default value for this attribute
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Attr(const std::string& name, const char* default_value) {
    return Attr(name, std::string(default_value));
  }

  // Adds a string attribute to the node definition.
  // Parameters:
  //   name - The attribute name
  //   default_value - The default value for this attribute
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Attr(const std::string& name, const std::string& default_value) {
    auto* attr = node_def_->add_attr();
    attr->set_name(name);
    attr->set_type("string");
    attr->set_default_value(default_value);
    return *this;
  }

  // Adds a typed attribute to the node definition.
  // Parameters:
  //   name - The attribute name
  //   default_value - The default value for this attribute
  // Returns a reference to this builder for chaining.
  template <typename T>
  NodeDefBuilder& Attr(const std::string& name, T default_value) {
    auto* attr = node_def_->add_attr();
    attr->set_name(name);
    attr->set_type(typeid(T).name());
    attr->set_default_value(std::to_string(default_value));
    return *this;
  }

  // Adds an input argument to the node definition.
  // Parameters:
  //   name - The input name
  //   type - The input type
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Input(std::string name, std::string type) { return Input(name, type, false); }

  // Adds an input argument to the node definition.
  // Parameters:
  //   name - The input name
  //   type - The input type
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Input(const char* name, std::string type) {
    return Input(std::string(name), type);
  }

  // Adds an input argument to the node definition.
  // Parameters:
  //   name - The input name
  //   type - The input type
  //   required - Whether this input is required
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Input(std::string name, std::string type, bool required) {
    auto* arg = node_def_->add_input_arg();
    arg->set_name(name);
    arg->set_type(type);
    arg->set_is_required(required);
    return *this;
  }

  // Adds an input argument to the node definition.
  // Parameters:
  //   name - The input name
  //   type - The input type
  //   required - Whether this input is required
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Input(const char* name, std::string type, bool required) {
    return Input(std::string(name), type, required);
  }

  // Adds an output argument to the node definition.
  // Parameters:
  //   name - The output name
  //   type - The output type
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Output(std::string name, std::string type) {
    auto* arg = node_def_->add_output_arg();
    arg->set_name(name);
    arg->set_type(type);
    return *this;
  }

  // Adds an output argument to the node definition.
  // Parameters:
  //   name - The output name
  //   type - The output type
  // Returns a reference to this builder for chaining.
  NodeDefBuilder& Output(const char* name, std::string type) {
    return Output(std::string(name), type);
  }

  // Returns a marker for static initialization.
  InitOnStartupMarker operator()() { return InitOnStartupMarker(); }

  // Pointer to the NodeDef being built.
  NodeDef* node_def_ = nullptr;
};

// Macro implementation for registering a node.
// This macro is used internally by REGISTER_NODE to perform the actual
// registration at program startup.
#define REGISTER_NODE_IMPL(ctr, class_name, node_name)                                         \
  static dag_frame::InitOnStartupMarker const register_node_##node_name =                      \
      dag_frame::InitOnStartupMarker() << ([]() {                                              \
        auto create_func = [](const dag_frame::NodeConstruction& option) -> dag_frame::Node* { \
          return new class_name(option);                                                       \
        };                                                                                     \
        dag_frame::NodeRegister registrar(#class_name, create_func);                           \
        (void)registrar;                                                                       \
        return dag_frame::InitOnStartupMarker();                                               \
      })() << dag_frame::NodeDefBuilder(#class_name, #node_name)

// Helper macro to generate unique IDs for initialization.
#define NEW_ID_FOR_INIT(m, ...) m(__COUNTER__, __VA_ARGS__)  // NOLINT

// Macro to register a node class with the framework.
// This should be placed in the global namespace scope.
// Usage:
//   REGISTER_NODE(MyNodeClass, my_node_name)
//       .Input("input_name", "int", false)
//       .Output("output_name", "int");
#define REGISTER_NODE(class_name, node_name) \
  NEW_ID_FOR_INIT(REGISTER_NODE_IMPL, class_name, node_name)

}  // namespace dag_frame
