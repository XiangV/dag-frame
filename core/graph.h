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

#include <algorithm>
#include <cxxabi.h>
#include <functional>
#include <list>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/node.h"
#include "util/thread_pool.h"
#include "util/timestamp.h"

namespace dag_frame {

// Configuration options for building a graph.
// This struct contains all the settings needed to construct a DAG graph.
struct GraphOption {
  // Adds an edge between two nodes in a sub-graph.
  // Parameters:
  //   sub_graph_num - The index of the sub-graph
  //   pre_node_name - The name of the source (parent) node
  //   out_index - The output index of the source node
  //   next_node_name - The name of the destination (child) node
  //   in_index - The input index of the destination node
  void AddEdge(size_t sub_graph_num, const std::string& pre_node_name, size_t out_index,
               const std::string& next_node_name, size_t in_index) {
    sub_graph_config_[sub_graph_num].push_back(
        std::make_tuple(pre_node_name, out_index, next_node_name, in_index));
  }

  // Adds a start node to a sub-graph.
  // Multiple start nodes can be added.
  // Parameters:
  //   sub_graph_num - The index of the sub-graph
  //   node_name - The name of the start node
  void AddStartNode(size_t sub_graph_num, const std::string& node_name) {
    sub_graph_config_[sub_graph_num].push_back(std::make_tuple("", 0, node_name, 0));
  }

  // Map of node names to node instances.
  const std::map<std::string, Node*>* nodes_ = nullptr;

  // Thread pool for parallel execution of nodes.
  mutable util::ThreadPool* thread_pool_ = nullptr;

  // Whether to execute the graph asynchronously.
  bool async_execute_graph_ = true;

  // Configuration for each sub-graph.
  // Maps sub-graph index to a list of edge definitions.
  // Each edge is represented as a tuple: (source_node, output_index,
  //                                      dest_node, input_index)
  std::map<size_t, std::vector<std::tuple<std::string, size_t, std::string,
                                          size_t>>>
      sub_graph_config_;  // NOLINT
};
class GraphConstructor {
 public:
  virtual ~GraphConstructor() = default;
  virtual void Build(GraphOption* option) const = 0;
};

// Represents a sub-graph within a larger graph.
// A sub-graph is a collection of nodes and edges that can be executed
// independently or as part of a larger DAG.
class SubGraph {
  friend Graph;

 public:
  SubGraph() = default;

 private:
  // Clears the sub-graph state for reuse.
  void Clear();

  // Destroys the sub-graph and releases resources.
  void Destroy();

  // Builds the sub-graph from the configuration.
  // Returns true if build succeeded.
  bool Build();

  // Adds an edge between two nodes.
  // Parameters:
  //   pre_node_name - The name of the source node
  //   out_index - The output index of the source node
  //   next_node_name - The name of the destination node
  //   in_index - The input index of the destination node
  void AddEdge(const std::string& pre_node_name, size_t out_index,
               const std::string& next_node_name, size_t in_index);

  // Adds a start node to the sub-graph.
  // Parameters:
  //   node_name - The name of the start node
  void AddStartNode(const std::string& node_name);

  // Checks if the sub-graph is valid (has both start and end nodes, no cycles).
  // Returns true if the graph is valid.
  bool CheckGraph() const {
    return !start_nodes_.empty() && !end_nodes_.empty() && !HasCycle();
  }

  // Detects cycles in the sub-graph using DFS.
  // Returns true if a cycle is detected.
  bool HasCycle() const;

  // Creates a node wrapper for the given node name.
  // Parameters:
  //   name - The name of the node
  // Returns a pointer to the created node wrapper.
  NodeWrapper* CreateNodeWrapper(const std::string& name);

  // Executes the sub-graph.
  void Execute();

  // Asynchronously executes the current node.
  // Parameters:
  //   cur_node - The node to execute
  inline void AsyncExecuteCurNode(NodeWrapper* cur_node) {
    Callback done = [this, cur_node]() { ExecuteNextNode(cur_node); };
    graph_option_->thread_pool_->AddTask(
        [cur_node, done = std::move(done)]() mutable { cur_node->Execute(std::move(done)); });
  }

  // Executes the next node after the current node completes.
  // Parameters:
  //   cur_node - The node that just completed
  void ExecuteNextNode(NodeWrapper* cur_node);

  // Traverses all outgoing edges from a node to find next nodes to execute.
  // This is called after a node completes execution.
  // Parameters:
  //   cur_node - The node that just completed
  //   next_nodes - Output list of next nodes to execute
  void TraverseEdges(NodeWrapper* cur_node, std::vector<NodeWrapper*>* next_nodes);

  // Prints debug information about the sub-graph.
  void PrintDebugInfo() const;

  // Whether to execute the graph asynchronously.
  bool async_execute_graph_ = false;

  // List of edges in the sub-graph.
  std::list<Edge> edges_;

  // List of start nodes (nodes with no incoming edges).
  std::vector<NodeWrapper*> start_nodes_;

  // List of end nodes (nodes with no outgoing edges).
  std::vector<NodeWrapper*> end_nodes_;

  // Map of node names to node wrappers.
  std::unordered_map<std::string, NodeWrapper> node_wrappers_;

  // Map of node contexts (owned by the parent Graph).
  std::unordered_map<std::string, NodeContext>* node_contexts_ = nullptr;

  // Pointer to the graph configuration options.
  const GraphOption* graph_option_ = nullptr;

  // Pointer to the graph execution context.
  GraphContext* graph_context_ = nullptr;

  // Pre-execution callback.
  Callback pre_executor_;

  // Post-execution callback.
  Callback post_executor_;
};

// Represents a complete DAG graph containing one or more sub-graphs.
// This class manages the lifecycle of graphs, including building,
// executing, and managing node contexts.
class Graph {
 public:
  Graph() = default;
  ~Graph() = default;

  // Clears the graph state for reuse.
  void Clear();

  // Builds the graph from the given configuration options.
  // Parameters:
  //   option - The graph configuration options
  // Returns true if build succeeded.
  bool Build(const GraphOption& option);

  // Destroys the graph and releases resources.
  void Destroy();

  // Returns a pointer to the specified sub-graph.
  // Parameters:
  //   num - The index of the sub-graph
  // Returns a pointer to the sub-graph.
  SubGraph* GetSubGraph(size_t num) { return &sub_graphs_[num]; }

  // Sets the pre-execution callback.
  // This callback is called before the graph starts executing.
  // Parameters:
  //   pre_executor - The closure to call before execution
  void SetPreExecutor(Callback pre_executor) {
    graph_context_.pre_executor_ = std::move(pre_executor);
  }

  // Sets the post-execution callback.
  // This callback is called after the graph finishes executing.
  void SetPostExecutor(Callback post_executor) {
    graph_context_.post_executor_ = std::move(post_executor);
  }

  void RunPreExecutor() {
    if (graph_context_.pre_executor_) {
      graph_context_.pre_executor_();
    }
  }

  // Executes the specified sub-graph with the given arguments.
  // Parameters:
  //   graph_index - The index of the sub-graph to execute
  //   args - Arguments to pass to the graph execution
  template <typename... Targs>
  inline void ExecuteGraph(size_t graph_index, Targs&&... args) {
    if (graph_index >= sub_graphs_.size())
      return;

    InitGraphContext(graph_index, std::forward<Targs>(args)...);

    // Run pre-execution callback
    RunPreExecutor();

    // Execute the sub-graph
    sub_graphs_[graph_index].Execute();

    // Only record execution time in synchronous mode.
    // In async mode, Execute() returns immediately and PostExecutor
    // handles timing, so this would produce incorrect results.
    if (!graph_option_->async_execute_graph_) {
      graph_context_.time_cost_ = util::GetTimestamp() - graph_context_.start_time_;
    }
  }

  // Creates graph data of the specified type.
  // Parameters:
  //   args - Arguments to pass to the graph data constructor
  // Returns a pointer to the created graph data.
  template <typename TGraphData, typename... Targs>
  TGraphData* CreateGraphData(Targs&&... args) {
    return graph_context_.CreateGraphData<TGraphData>(std::forward<Targs>(args)...);
  }

  // Returns the graph data of the specified type.
  // Returns a pointer to the graph data, or nullptr if not found.
  template <typename TGraphData>
  TGraphData* GetGraphData() {
    return graph_context_.GetGraphData<TGraphData>();
  }

  // Returns the time cost of the last graph execution in microseconds.
  int64_t TimeCost() const { return graph_context_.time_cost_; }

  // Returns the start time of the last graph execution.
  int64_t StartTime() const { return graph_context_.start_time_; }

  // Sets custom pre/post work callbacks for all nodes.
  // These callbacks are called before/after each node executes.
  // Parameters:
  //   pre_func - Function to call before node execution
  //   post_func - Function to call after node execution
  void SetNodeCustomerInterface(std::function<void(NodeContext*)> pre_func,     // NOLINT
                                std::function<void(NodeContext*)> post_func) {  // NOLINT
    for (auto&& it : node_contexts_) {
      NodeContext& context = it.second;
      context.pre_work_ = pre_func;
      context.post_work_ = post_func;
    }
  }

  // Finds a node context by node name.
  // Parameters:
  //   name - The name of the node
  // Returns a pointer to the node context, or nullptr if not found.
  NodeContext* FindNodeContextByName(const std::string& name) {
    auto it = node_contexts_.find(name);
    if (it == node_contexts_.end())
      return nullptr;
    return &it->second;
  }

  // Finds a node by name.
  // Parameters:
  //   name - The name of the node
  // Returns a pointer to the node, or nullptr if not found.
  const Node* FindNodeByName(const std::string& name) const {
    auto it = graph_option_->nodes_->find(name);
    if (it == graph_option_->nodes_->end())
      return nullptr;
    return it->second;
  }

  // Prints debug information about the graph.
  void PrintDebugInfo() const;

  // Returns true if the graph is configured for asynchronous execution.
  bool IsAsyncExecute() const {
    return graph_option_ && graph_option_->async_execute_graph_;
  }

  // Records the graph execution time cost in microseconds.
  // This is used for async mode where time_cost_ cannot be
  // recorded in ExecuteGraph() because execution continues asynchronously.
  void RecordTimeCost() {
    graph_context_.time_cost_ = util::GetTimestamp() - graph_context_.start_time_;
  }

 private:
  // Adds fields to the graph context from a tuple.
  // Parameters:
  //   graph_context - The graph context to modify
  //   theTuple - The tuple containing fields to add
  template <typename... Ts>
  inline void AddGraphContextFields(GraphContext& graph_context,
                                    std::tuple<Ts...> const& theTuple) {
    std::apply(
        [&graph_context](Ts const&... tupleArgs) { ((graph_context.AddField(tupleArgs)), ...); },
        theTuple);
  }

  // Initializes the graph context for execution.
  // Parameters:
  //   graph_index - The index of the sub-graph
  //   args - Arguments to add to the graph context
  template <typename... Targs>
  inline void InitGraphContext(size_t graph_index, Targs&&... args) {
    graph_context_.thread_pool_ = graph_option_->thread_pool_;
    graph_context_.sub_graph_index_ = graph_index;
    graph_context_.start_time_ = util::GetTimestamp();
    auto in_args = std::forward_as_tuple(args...);
    AddGraphContextFields(graph_context_, in_args);
  }

  // Returns all node contexts.
  const std::unordered_map<std::string, NodeContext>& GetNodeContexts() const {
    return node_contexts_;
  }

  // Vector of sub-graphs.
  std::vector<SubGraph> sub_graphs_;

  // The graph execution context.
  GraphContext graph_context_;

  // Map of node names to node contexts.
  std::unordered_map<std::string, NodeContext> node_contexts_;

  // Pointer to the graph configuration options.
  const GraphOption* graph_option_ = nullptr;
};

}  // namespace dag_frame
