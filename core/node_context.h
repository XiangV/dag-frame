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

#include <cstdint>
#include <atomic>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "base/callback.h"
#include "core/dag_schema.pb.h"
#include "core/dag_schema_dict.h"
#include "core/node_def.pb.h"
#include "core/op/op_base.h"
#include "core/rank_list.h"
#include "tbb/concurrent_unordered_map.h"
#include "util/thread_pool.h"

namespace dag_frame {

class Graph;
class Node;
class Edge;
class NodeWrapper;

// #define ENABLE_DEBUG
#ifdef ENABLE_DEBUG
#define DAG_DEBUG LOG(ERROR)
#else
#define DAG_DEBUG VLOG(10)
#endif

// Context value wrapper for storing typed data with deletion and placement functions.
class ContextValue {
 public:
  // Constructs a ContextValue with the given value, type name, and deletion function.
  //
  // Args:
  //   value: Pointer to the value to store.
  //   type_name: Name of the type (for debugging).
  //   delete_func: Function to delete the value.
  ContextValue(void* value, const std::string& type_name,
               std::function<void(void**)> delete_func)  // NOLINT
      : value_(value), type_name_(type_name), delete_func_(delete_func) {}

  // Prevent accidental copies (would cause double-free).
  ContextValue(const ContextValue&) = delete;
  ContextValue& operator=(const ContextValue&) = delete;

  // Allow moves.
  ContextValue(ContextValue&& other) noexcept
      : value_(other.value_),
        type_name_(std::move(other.type_name_)),
        delete_func_(std::move(other.delete_func_)),
        placement_func_(std::move(other.placement_func_)) {
    other.value_ = nullptr;
    other.delete_func_ = nullptr;
  }
  ContextValue& operator=(ContextValue&& other) noexcept {
    if (this != &other) {
      if (delete_func_)
        delete_func_(&value_);
      value_ = other.value_;
      type_name_ = std::move(other.type_name_);
      delete_func_ = std::move(other.delete_func_);
      placement_func_ = std::move(other.placement_func_);
      other.value_ = nullptr;
      other.delete_func_ = nullptr;
    }
    return *this;
  }

  ~ContextValue() {
    if (delete_func_) {
      delete_func_(&value_);
    }
  }

  // Returns the value as the specified type.
  template <typename T>
  const T& Value() const {
    return *static_cast<T*>(value_);
  }

  // Returns a mutable pointer to the value as the specified type.
  template <typename T>
  T* MutableValue() {
    return static_cast<T*>(value_);
  }

  // Resets the value to a new pointer.
  void ResetValue(void* value) {
    if (delete_func_) {
      delete_func_(&value_);
    }
    value_ = value;
  }

  // Resets the value to a new borrowed pointer (no deletion of old value).
  void ResetBorrowedValue(void* value) { value_ = value; }

  // Calls the placement function (e.g., destructor or Clear).
  void Placement() {
    if (placement_func_) {
      placement_func_(&value_);
    }
  }

  // Deletes the value and sets it to nullptr.
  void Delete() {
    if (delete_func_) {
      delete_func_(&value_);
    }
    value_ = nullptr;
  }

 private:
  void* value_;
  std::string type_name_;
  std::function<void(void**)> delete_func_;  // NOLINT
 public:
  // Placement function called after each graph execution.
  std::function<void(void**)> placement_func_;  // NOLINT
};
// Graph execution context containing input data, status, and execution state.
// This context is shared across all nodes in a graph execution.
class GraphContext {
  friend class Graph;
  friend class SubGraph;
  friend class NodeContext;

 public:
  GraphContext();
  ~GraphContext();

  // Clears all context data for reuse.
  void Clear();

  // Checks if a field exists at the given index.
  //
  // Args:
  //   index: The field index to check.
  //
  // Returns:
  //   True if the field exists, false otherwise.
  bool HasField(size_t index) const { return index < input_.size(); }

  // Returns the field value at the given index.
  //
  // Args:
  //   index: The field index.
  //
  // Returns:
  //   Const reference to the field value.
  template <typename T>
  const T& Field(size_t index) const {
    return *static_cast<T*>(input_[index]);
  }

  // Returns a mutable pointer to the field value at the given index.
  //
  // Args:
  //   index: The field index.
  //
  // Returns:
  //   Mutable pointer to the field value.
  template <typename T>
  T* MutableField(size_t index) const {
    return static_cast<T*>(input_[index]);
  }

  // Returns the graph data of the specified type.
  //
  // Returns:
  //   Pointer to the graph data, or nullptr if not set.
  template <typename T>
  T* GetGraphData() {
    return static_cast<T*>(graph_data_);
  }

 private:
  // Creates or returns existing graph data of the specified type.
  //
  // Args:
  //   args: Arguments to forward to the graph data constructor.
  //
  // Returns:
  //   Pointer to the graph data.
  template <typename T, typename... Targs>
  T* CreateGraphData(Targs&&... args) {
    if (graph_data_)
      return static_cast<T*>(graph_data_);
    T* graph_data = new T(std::forward<Targs>(args)...);
    graph_data_delete_func_ = [graph_data]() -> void {
      DAG_DEBUG << "delete graph data:" << typeid(*graph_data).name();
      delete graph_data;
    };
    graph_data_ = graph_data;
    return graph_data;
  }

  // Adds a field to the graph input.
  void AddField(const void* in) { input_.push_back(const_cast<void*>(in)); }

  // Records the execution status code and reason.
  inline void RecordStatus(int32_t code, const std::string& reason) {
    status_code_ = code;
    status_code_reason_ = reason;
  }

  // Retrieves the execution status code and reason.
  void GetStatus(int32_t* code, std::string* reason) const {
    if (code)
      *code = status_code_;
    if (reason)
      *reason = status_code_reason_;
  }

  // Returns the execution status code.
  int32_t StatusCode() const { return status_code_; }

  // Returns the execution status reason.
  const std::string& StatusReason() const { return status_code_reason_; }

  // Sets the unique ID for this graph execution.
  inline void SetUniqueId(const std::string& id) { unique_id_ = id; }

  // Returns the unique ID for this graph execution.
  const std::string& UniqueId() const { return unique_id_; }

  // Enables debug logging for this execution.
  void EnableDebug() { enable_debug_ = true; }

  // Checks if debug logging is enabled.
  bool IsDebug() const { return enable_debug_; }

  // Returns the condition value for the given name.
  const std::string* ConditionValue(const std::string& name) const;

  // Sets a condition value with a C string.
  void SetConditionValue(const std::string& name, const char* value);

  // Sets a condition value with a string.
  void SetConditionValue(const std::string& name, const std::string& value);

  // Sets a condition value with a boolean.
  void SetConditionValue(const std::string& name, bool value);

  // Sets a condition value with a generic value type.
  template <typename ValueType>
  void SetConditionValue(const std::string& name, const ValueType& value) {
    condition_values_[name] = std::to_string(value);
  }

  // Graph input fields, need to be cleared after execution.
  std::vector<void*> input_;
  // Counter for end node calls, need to be cleared after execution.
  std::atomic<uint32_t> end_node_counter_;
  // Execution status code.
  int32_t status_code_ = 0;
  // Reason for the execution status code.
  std::string status_code_reason_;
  // Unique ID for this graph execution.
  std::string unique_id_;
  // Whether debug logging is enabled.
  bool enable_debug_ = false;
  // Condition values for conditional execution.
  std::unordered_map<std::string, std::string> condition_values_;
  // Graph business data, only visible to the framework.
  void* graph_data_ = nullptr;
  // Destructor function for graph_data_, used by framework to reclaim memory.
  std::function<void()> graph_data_delete_func_;
  // Index of the current sub-graph being executed.
  size_t sub_graph_index_ = 0;
  // Graph execution start time in microseconds.
  int64_t start_time_ = 0;
  // Total graph execution time in microseconds.
  int64_t time_cost_ = 0;
  // Pre-execution logic for the graph.
  Callback pre_executor_;
  // Post-execution logic for the graph.
  Callback post_executor_;
  // Thread pool for task execution.
  util::ThreadPool* thread_pool_ = nullptr;
};

// Node construction context containing node definition and attributes.
// This provides access to node configuration and registered attributes.
class NodeConstruction {
  friend class Graph;
  friend class Node;
  friend class NodeContext;
  friend class NodeWrapper;
  friend class NodeRegister;

 public:
  explicit NodeConstruction(const NodeDef& def);
  ~NodeConstruction();

  // Returns the string attribute at the given index.
  //
  // Args:
  //   index: The attribute index.
  //
  // Returns:
  //   Const reference to the attribute value.
  const std::string& StringAttr(size_t index) const { return attrs_[index]->Value<std::string>(); }

  // Returns the string attribute with the given name.
  //
  // Args:
  //   name: The attribute name.
  //
  // Returns:
  //   Const reference to the attribute value.
  const std::string& StringAttr(const std::string& name) const {
    return attrs_map_.at(name)->Value<std::string>();
  }

  // Returns the int64 attribute at the given index.
  //
  // Args:
  //   index: The attribute index.
  //
  // Returns:
  //   The attribute value.
  int64_t IntAttr(size_t index) const { return attrs_[index]->Value<int64_t>(); }

  // Returns the int64 attribute with the given name.
  //
  // Args:
  //   name: The attribute name.
  //
  // Returns:
  //   The attribute value.
  int64_t IntAttr(const std::string& name) const { return attrs_map_.at(name)->Value<int64_t>(); }

  // Returns the double attribute at the given index.
  //
  // Args:
  //   index: The attribute index.
  //
  // Returns:
  //   The attribute value.
  double DoubleAttr(size_t index) const { return attrs_[index]->Value<double>(); }

  // Returns the double attribute with the given name.
  //
  // Args:
  //   name: The attribute name.
  //
  // Returns:
  //   The attribute value.
  double DoubleAttr(const std::string& name) const { return attrs_map_.at(name)->Value<double>(); }

  // Returns the boolean attribute at the given index.
  //
  // Args:
  //   index: The attribute index.
  //
  // Returns:
  //   The attribute value.
  bool BoolAttr(size_t index) const { return attrs_[index]->Value<bool>(); }

  // Returns the boolean attribute with the given name.
  //
  // Args:
  //   name: The attribute name.
  //
  // Returns:
  //   The attribute value.
  bool BoolAttr(const std::string& name) const { return attrs_map_.at(name)->Value<bool>(); }

  // Checks if this node has an associated operator.
  //
  // Returns:
  //   True if an operator is registered, false otherwise.
  bool HasOp() const { return node_schema_ != nullptr; }

  // Returns the node schema item.
  //
  // Returns:
  //   Const reference to the node schema.
  const NodeSchemaItem& GetNodeSchema() const {
    CHECK(node_schema_) << "NodeSchema is null. DagSchemaDict may not have loaded successfully.";
    return *node_schema_;
  }

 private:
  // Disables copy assignment.
  NodeConstruction& operator=(NodeConstruction&) = delete;
  NodeConstruction& operator=(const NodeConstruction&) = delete;

  // Returns the node definition.
  const NodeDef& GetNodeDef() const { return node_def_; }

  // Returns the class name of this node.
  const std::string& ClassName() const { return node_def_.class_name(); }

  // Returns the name of this node.
  const std::string& Name() const { return node_def_.name(); }

  // Returns the list of required input indices.
  const std::vector<size_t>& RequiredInputs() const { return required_inputs_; }

  // Allocates an attribute of the specified type.
  //
  // Args:
  //   context_name: The attribute name.
  //   args: Arguments to forward to the attribute constructor.
  //
  // Returns:
  //   Pointer to the allocated attribute.
  template <typename ContextValueType, typename... Targs>
  ContextValueType* AllocateAttr(const std::string& context_name, Targs&&... args) {
    auto it = attrs_map_.find(context_name);
    if (it != attrs_map_.end())
      return it->second->MutableValue<ContextValueType>();
    ContextValueType* value = new ContextValueType(std::forward<Targs>(args)...);
    auto del_func = [](void** v) -> void {
      VLOG(1) << "delete context value";
      if (*v)
        delete static_cast<ContextValueType*>(*v);
      *v = nullptr;
    };
    auto ret = attrs_map_.emplace(
        context_name, new ContextValue(value, typeid(ContextValueType).name(), del_func));
    attrs_.emplace_back(ret.first->second);

    return value;
  }

  // Clears all attributes.
  void Clear() {
    for (auto&& attr : attrs_) {
      attr->Delete();
      delete attr;
    }
    attrs_.clear();
  }

  // List of attribute values.
  std::vector<ContextValue*> attrs_;
  // Map from attribute name to attribute value.
  std::unordered_map<std::string, ContextValue*> attrs_map_;
  // Indices of required inputs.
  std::vector<size_t> required_inputs_;
  // Number of inputs.
  size_t input_num_ = 0;
  // Number of outputs.
  size_t output_num_ = 0;
  // Pointer to the node schema.
  const NodeSchemaItem* node_schema_ = nullptr;
  // Node definition.
  const NodeDef node_def_;
};

// Configuration for loop operations with time cutting.
struct OpLoopConfig {
  // Time quota in microseconds before cutting the loop.
  uint64_t time_cut_quota_us = 0;
  // Whether time cutting is enabled.
  bool is_time_cut = false;
};

// Node execution context providing access to inputs, outputs, and variables.
// This context is passed to the node's DoWork method for data access.
class NodeContext {
  friend class Graph;
  friend class SubGraph;
  friend class NodeWrapper;

 public:
  // Constructs a NodeContext with the given node construction and graph context.
  //
  // Args:
  //   option: The node construction containing node definition.
  //   graph_context: The parent graph execution context.
  explicit NodeContext(const NodeConstruction& option, GraphContext* graph_context);
  virtual ~NodeContext();

  // Returns the input index for the given input name.
  //
  // Args:
  //   name: The input name.
  //
  // Returns:
  //   The input index.
  size_t InputIndex(const std::string& name) const { return input_name_index_.at(name); }

  // Returns the output index for the given output name.
  //
  // Args:
  //   name: The output name.
  //
  // Returns:
  //   The output index.
  size_t OutputIndex(const std::string& name) const { return output_name_index_.at(name); }

  // Returns the input value with the given name.
  //
  // Args:
  //   name: The input name.
  //
  // Returns:
  //   Const reference to the input value.
  template <typename ContextValueType>
  const ContextValueType& Input(const std::string& name) const {
    return Input<ContextValueType>(InputIndex(name));
  }

  // Returns the input value at the given index.
  //
  // Args:
  //   index: The input index.
  //
  // Returns:
  //   Const reference to the input value.
  template <typename ContextValueType>
  const ContextValueType& Input(size_t index) const {
    return *static_cast<const ContextValueType*>(input_vec_[index]);
  }

  // Returns a mutable pointer to the input value with the given name.
  // Returns nullptr if the input is not registered.
  //
  // Args:
  //   name: The input name.
  //
  // Returns:
  //   Mutable pointer to the input value, or nullptr.
  template <typename ContextValueType>
  ContextValueType* MutableInput(const std::string& name) {
    return MutableInput<ContextValueType>(InputIndex(name));
  }

  // Returns a mutable pointer to the input value at the given index.
  // Returns nullptr if the input is not registered.
  //
  // Args:
  //   index: The input index.
  //
  // Returns:
  //   Mutable pointer to the input value, or nullptr.
  template <typename ContextValueType>
  ContextValueType* MutableInput(size_t index) {
    return static_cast<ContextValueType*>(const_cast<void*>(input_vec_[index]));
  }

  // Sets the input value with the given name.
  //
  // Args:
  //   name: The input name.
  //   var: Pointer to the input value.
  template <typename ContextValueType>
  void SetInput(const std::string& name, const ContextValueType* var) {
    SetInput(InputIndex(name), var);
  }

  // Sets the input value at the given index.
  //
  // Args:
  //   index: The input index.
  //   var: Pointer to the input value.
  template <typename ContextValueType>
  void SetInput(size_t index, const ContextValueType* var) {
    input_vec_[index] = var;
  }

  // Returns the output value with the given name.
  //
  // Args:
  //   name: The output name.
  //
  // Returns:
  //   Const reference to the output value.
  template <typename ContextValueType>
  const ContextValueType& Output(const std::string& name) const {
    return Output<ContextValueType>(OutputIndex(name));
  }

  // Returns the output value at the given index.
  //
  // Args:
  //   index: The output index.
  //
  // Returns:
  //   Const reference to the output value.
  template <typename ContextValueType>
  const ContextValueType& Output(size_t index) const {
    return *static_cast<const ContextValueType*>(output_vec_[index]);
  }

  // Returns a mutable pointer to the output value with the given name.
  // Returns nullptr if the output is not registered.
  //
  // Args:
  //   name: The output name.
  //
  // Returns:
  //   Mutable pointer to the output value, or nullptr.
  template <typename ContextValueType>
  ContextValueType* MutableOutput(const std::string& name) {
    return MutableOutput<ContextValueType>(OutputIndex(name));
  }

  // Returns a mutable pointer to the output value at the given index.
  // Returns nullptr if the output is not registered.
  //
  // Args:
  //   index: The output index.
  //
  // Returns:
  //   Mutable pointer to the output value, or nullptr.
  template <typename ContextValueType>
  ContextValueType* MutableOutput(size_t index) {
    return static_cast<ContextValueType*>(const_cast<void*>(output_vec_[index]));
  }

  // Sets the output value with the given name.
  //
  // Args:
  //   name: The output name.
  //   var: Pointer to the output value.
  template <typename ContextValueType>
  void SetOutput(const std::string& name, ContextValueType* var) {
    SetOutput(OutputIndex(name), var);
  }

  // Sets the output value at the given index.
  //
  // Args:
  //   index: The output index.
  //   var: Pointer to the output value.
  template <typename ContextValueType>
  void SetOutput(size_t index, ContextValueType* var) {
    output_vec_[index] = var;
  }

  // Sets a variable with the given name.
  // The pointer is owned by the caller and will be deleted by the ContextValue.
  //
  // Args:
  //   context_name: The variable name.
  //   p: Pointer to the variable value.
  void SetVar(const std::string& context_name, void* p) {
    auto it = var_map_.find(context_name);
    if (it != var_map_.end()) {
      // Calls constructor in-place to avoid repeated memory allocation.
      it->second->ResetValue(p);
      return;
    }
    auto del_func = [](void** v) -> void {
      VLOG(1) << "delete context value";
      if (*v)
        delete static_cast<char*>(*v);
      *v = nullptr;
    };
    var_map_.emplace(context_name, new ContextValue(p, "NoType", del_func));
  }

  // Sets a borrowed variable with the given name.
  // The pointer is NOT owned and will NOT be deleted by the ContextValue.
  // Use this for pointers that belong to containers being iterated.
  //
  // Args:
  //   context_name: The variable name.
  //   p: Borrowed pointer to the variable value.
  void SetBorrowedVar(const std::string& context_name, void* p) {
    auto it = var_map_.find(context_name);
    if (it != var_map_.end()) {
      it->second->ResetBorrowedValue(p);
      return;
    }
    var_map_.emplace(context_name, new ContextValue(p, "NoType", nullptr));
  }

  // Sets the time quota for a loop operation.
  //
  // Args:
  //   loop_name: The loop operation name.
  //   time_quota_us: Time quota in microseconds.
  void SetLoopTimeCut(const std::string& loop_name, uint64_t time_quota_us) {
    op_loop_config_map_[loop_name].time_cut_quota_us = time_quota_us;
  }

  // Returns the time quota for a loop operation.
  //
  // Args:
  //   loop_name: The loop operation name.
  //
  // Returns:
  //   Time quota in microseconds, or 0 if not set.
  uint64_t LoopTimeCut(const std::string& loop_name) const {
    auto it = op_loop_config_map_.find(loop_name);
    if (it != op_loop_config_map_.end()) {
      return it->second.time_cut_quota_us;
    }
    return 0;
  }

  // Records that a loop operation was cut due to time quota.
  //
  // Args:
  //   loop_name: The loop operation name.
  void RecordLoopTimeCut(const std::string& loop_name) {
    op_loop_config_map_[loop_name].is_time_cut = true;
  }

  // Checks if a loop operation was cut due to time quota.
  //
  // Args:
  //   loop_name: The loop operation name.
  //
  // Returns:
  //   True if the loop was cut, false otherwise.
  bool IsLoopTimeCut(const std::string& loop_name) const {
    auto it = op_loop_config_map_.find(loop_name);
    if (it != op_loop_config_map_.end()) {
      return it->second.is_time_cut;
    }
    return false;
  }
  // Allocates or reuses a variable using placement new.
  // The destructor is called in-place after each graph execution.
  // Note: Proto messages may have issues with placement new, use NewVar instead.
  //
  // Args:
  //   context_name: The variable name.
  //   args: Arguments to forward to the constructor.
  //
  // Returns:
  //   Pointer to the variable.
  template <typename ContextValueType, typename... Targs>
  ContextValueType* PlacementVar(const std::string& context_name, Targs&&... args) {
    auto it = var_map_.find(context_name);
    if (it != var_map_.end()) {
      // Calls constructor in-place to avoid repeated memory allocation.
      ContextValue* context_value = it->second;
      new (context_value->MutableValue<ContextValueType>())
          ContextValueType(std::forward<Targs>(args)...);  // NOLINT
      return context_value->MutableValue<ContextValueType>();
    }
    ContextValueType* value = new ContextValueType(std::forward<Targs>(args)...);
    auto del_func = [](void** v) -> void {
      VLOG(1) << "delete context value";
      if (*v)
        delete static_cast<ContextValueType*>(*v);
      *v = nullptr;
    };
    auto placement_func = [](void** v) -> void {
      // Explicitly calls destructor to avoid memory leaks.
      static_cast<ContextValueType*>(*v)->~ContextValueType();
    };
    auto ret = var_map_.emplace(context_name,
                                new ContextValue(value, typeid(ContextValueType).name(), del_func));
    ret.first->second->placement_func_ = placement_func;
    return ret.first->second->MutableValue<ContextValueType>();
  }

  // Allocates or reuses a variable with a Clear function.
  // Clear() is called after each graph execution.
  //
  // Args:
  //   context_name: The variable name.
  //   args: Arguments to forward to the constructor.
  //
  // Returns:
  //   Pointer to the variable.
  template <typename ContextValueType, typename... Targs>
  ContextValueType* AllocateVarWithClear(const std::string& context_name, Targs&&... args) {
    auto it = var_map_.find(context_name);
    if (it != var_map_.end()) {
      // Returns existing variable.
      ContextValue* context_value = it->second;
      return context_value->MutableValue<ContextValueType>();
    }
    ContextValueType* value = new ContextValueType(std::forward<Targs>(args)...);
    value->Clear();
    auto del_func = [](void** v) -> void {
      VLOG(1) << "delete context value";
      if (*v)
        delete static_cast<ContextValueType*>(*v);
      *v = nullptr;
    };
    auto placement_func = [](void** v) -> void {
      // Calls Clear() to reset the object.
      static_cast<ContextValueType*>(*v)->Clear();
    };
    auto ret = var_map_.emplace(context_name,
                                new ContextValue(value, typeid(ContextValueType).name(), del_func));
    ret.first->second->placement_func_ = placement_func;
    return ret.first->second->MutableValue<ContextValueType>();
  }

  // Deprecated: Use NewVar instead.
  template <typename ContextValueType, typename... Targs>
  ContextValueType* AllocateVar(const std::string& context_name, Targs&&... args) {
    return NewVar<ContextValueType>(context_name, std::forward<Targs>(args)...);
  }

  // Allocates a new variable, replacing any existing variable with the same name.
  // The old variable is deleted and a new one is created.
  //
  // Args:
  //   context_name: The variable name.
  //   args: Arguments to forward to the constructor.
  //
  // Returns:
  //   Pointer to the new variable.
  template <typename ContextValueType, typename... Targs>
  ContextValueType* NewVar(const std::string& context_name, Targs&&... args) {
    ContextValueType* value = new ContextValueType(std::forward<Targs>(args)...);
    auto it = var_map_.find(context_name);
    if (it != var_map_.end()) {
      // Reallocates memory.
      ContextValue* context_value = it->second;
      context_value->ResetValue(value);
      return context_value->MutableValue<ContextValueType>();
    }
    auto del_func = [](void** v) -> void {
      VLOG(1) << "delete context value";
      if (*v)
        delete static_cast<ContextValueType*>(*v);
      *v = nullptr;
    };
    auto ret = var_map_.emplace(context_name,
                                new ContextValue(value, typeid(ContextValueType).name(), del_func));
    ret.first->second->placement_func_ = del_func;
    return ret.first->second->MutableValue<ContextValueType>();
  }

  // Returns the variable value with the given name.
  //
  // Args:
  //   context_name: The variable name.
  //
  // Returns:
  //   Const reference to the variable value.
  template <typename ContextValueType>
  const ContextValueType& Var(const std::string& context_name) const {
    return var_map_.at(context_name)->Value<ContextValueType>();
  }

  // Returns a mutable pointer to the variable value with the given name.
  // Returns nullptr if the variable does not exist.
  //
  // Args:
  //   context_name: The variable name.
  //
  // Returns:
  //   Mutable pointer to the variable value, or nullptr.
  template <typename ContextValueType>
  ContextValueType* MutableVar(const std::string& context_name) {
    auto it = var_map_.find(context_name);
    if (it == var_map_.end())
      return nullptr;
    return it->second->MutableValue<ContextValueType>();
  }

  // Checks if a variable with the given name exists.
  //
  // Args:
  //   context_name: The variable name.
  //
  // Returns:
  //   True if the variable exists, false otherwise.
  inline bool HasVar(const std::string& context_name) const {
    return var_map_.find(context_name) != var_map_.end();
  }
  // Returns the graph context field at the given index.
  //
  // Args:
  //   index: The field index.
  //
  // Returns:
  //   Const reference to the field value.
  template <typename ContextValueType>
  const ContextValueType& GraphContextField(size_t index) const {
    return graph_context_->Field<ContextValueType>(index);
  }

  // Returns a mutable pointer to the graph context field at the given index.
  //
  // Args:
  //   index: The field index.
  //
  // Returns:
  //   Mutable pointer to the field value.
  template <typename ContextValueType>
  ContextValueType* MutableGraphContextField(size_t index) {
    return graph_context_->MutableField<ContextValueType>(index);
  }

  // Checks if the graph has a field at the given index.
  //
  // Args:
  //   index: The field index.
  //
  // Returns:
  //   True if the field exists, false otherwise.
  bool HasGraphContextField(size_t index) const { return graph_context_->HasField(index); }

  // Checks if an input with the given name exists.
  //
  // Args:
  //   name: The input name.
  //
  // Returns:
  //   True if the input exists, false otherwise.
  inline bool HasInput(const std::string& name) const {
    auto it = input_name_index_.find(name);
    return (it != input_name_index_.end()) && HasInput(it->second);
  }

  // Checks if an input at the given index exists.
  //
  // Args:
  //   index: The input index.
  //
  // Returns:
  //   True if the input exists, false otherwise.
  inline bool HasInput(size_t index) const {
    return (index < input_vec_.size()) && (input_vec_[index] != nullptr);
  }

  // Checks if an output with the given name exists.
  //
  // Args:
  //   name: The output name.
  //
  // Returns:
  //   True if the output exists, false otherwise.
  inline bool HasOutput(const std::string& name) const {
    auto it = output_name_index_.find(name);
    return (it != output_name_index_.end()) && HasOutput(it->second);
  }

  // Checks if an output at the given index exists.
  //
  // Args:
  //   index: The output index.
  //
  // Returns:
  //   True if the output exists, false otherwise.
  inline bool HasOutput(size_t index) const {
    return (index < output_vec_.size()) && (output_vec_[index] != nullptr);
  }

  // Returns the node execution start time in microseconds.
  inline int64_t NodeStartTime() const { return start_time_; }

  // Returns the graph execution start time in microseconds.
  inline int64_t GraphStartTime() const { return graph_context_->start_time_; }

  // Returns the node execution time in microseconds.
  inline int64_t NodeTimeCost() const { return time_cost_; }

  // Returns the graph execution time in microseconds.
  inline int64_t GraphTimeCost() const { return graph_context_->time_cost_; }

  // Sets the graph context pointer.
  inline void SetGraphContext(GraphContext* graph_context) { graph_context_ = graph_context; }

  // Returns the graph data of the specified type.
  //
  // Returns:
  //   Pointer to the graph data, or nullptr if not set.
  template <typename T>
  T* GetGraphData() {
    return graph_context_->GetGraphData<T>();
  }

  // Returns the node name.
  const std::string& NodeName() const { return node_name_; }

  // Records the execution status code and reason.
  inline void RecordStatus(int32_t code, const std::string& reason) {
    graph_context_->RecordStatus(code, reason);
  }

  // Retrieves the execution status code and reason.
  void GetStatus(int32_t* code, std::string* reason) const {
    graph_context_->GetStatus(code, reason);
  }

  // Returns the execution status code.
  int32_t StatusCode() const { return graph_context_->StatusCode(); }

  // Returns the execution status reason.
  const std::string& StatusReason() const { return graph_context_->StatusReason(); }

  // Sets the unique ID for this graph execution.
  inline void SetUniqueId(const std::string& id) { graph_context_->SetUniqueId(id); }

  // Returns the unique ID for this graph execution.
  const std::string& UniqueId() const { return graph_context_->UniqueId(); }

  // Enables debug logging for this execution.
  void EnableDebug() { graph_context_->EnableDebug(); }

  // Checks if debug logging is enabled.
  bool IsDebug() const { return graph_context_->IsDebug(); }

  // Submits a task to the thread pool for execution.
  //
  // Args:
  //   task: The closure task to execute.
  void SubmitTask(Callback task) const { graph_context_->thread_pool_->AddTask(std::move(task)); }

  // Creates an operator with the given name.
  //
  // Args:
  //   op_name: The operator name.
  //
  // Returns:
  //   Pointer to the created operator, or nullptr on failure.
  OpBase* CreateOp(const std::string& op_name);

  // Returns the condition value for the given name.
  const std::string* ConditionValue(const std::string& name) const;

  // Sets a condition value with a generic value type.
  template <typename ValueType>
  void SetConditionValue(const std::string& name, const ValueType& value) {
    return graph_context_->SetConditionValue(name, value);
  }

 private:
  // Executes pre-work logic.
  void PreWork() {
    if (pre_work_)
      pre_work_(this);
  }

  // Executes post-work logic.
  void PostWork() {
    if (post_work_)
      post_work_(this);
  }

  // Clears the context for reuse.
  void Clear();

  // Node name.
  const std::string node_name_;
  // Parent graph execution context.
  GraphContext* graph_context_ = nullptr;
  // Variables that need to be destructed after execution.
  std::unordered_map<std::string, ContextValue*> var_map_;
  // List of created operators.
  std::list<OpBase*> op_list_;
  // Map from operator name to operator instance.
  std::unordered_map<std::string, OpBase*> op_map_;
  // Loop operation configurations.
  std::unordered_map<std::string, OpLoopConfig> op_loop_config_map_;
  // Input pointers, cleared after execution.
  std::vector<const void*> input_vec_;
  // Output pointers, cleared after execution.
  std::vector<const void*> output_vec_;
  // Map from input name to index.
  std::unordered_map<std::string, size_t> input_name_index_;
  // Map from output name to index.
  std::unordered_map<std::string, size_t> output_name_index_;
  // Node execution start time in microseconds.
  int64_t start_time_ = 0;
  // Node execution time in microseconds.
  int64_t time_cost_ = 0;
  // Pre-work function.
  std::function<void(NodeContext*)> pre_work_;  // NOLINT
  // Post-work function.
  std::function<void(NodeContext*)> post_work_;  // NOLINT
  // Thread ID where this node was executed.
  std::thread::id thread_id_;
};
}  // namespace dag_frame
