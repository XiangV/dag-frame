// Copyright 2026 DagFrame Authors. All rights reserved.

#include "core/node_context.h"

#include <cstring>
#include <string>
#include <vector>

#include "core/node_def.pb.h"
#include "util/strings.h"

namespace dag_frame {

// GraphContext implementation.

GraphContext::GraphContext() {
  Clear();
}

GraphContext::~GraphContext() {
  if (graph_data_) {
    graph_data_delete_func_();
    graph_data_ = nullptr;
  }
}

void GraphContext::Clear() {
  // Resize to 0 keeps allocated capacity for reuse.
  input_.resize(0);
  end_node_counter_ = 0;
  status_code_ = 0;
  // string::clear() already preserves capacity in most implementations,
  // but resize(0) is guaranteed to preserve capacity.
  status_code_reason_.resize(0);
  sub_graph_index_ = 0;
  start_time_ = 0;
  time_cost_ = 0;
  unique_id_.resize(0);
  enable_debug_ = false;
  // Erase elements but keep bucket array allocated to avoid rehashing.
  for (auto it = condition_values_.begin(); it != condition_values_.end();) {
    it = condition_values_.erase(it);
  }
  pre_executor_ = nullptr;
  post_executor_ = nullptr;
}

const std::string* GraphContext::ConditionValue(const std::string& name) const {
  auto it = condition_values_.find(name);
  if (it == condition_values_.end()) {
    return nullptr;
  }
  return &it->second;
}

void GraphContext::SetConditionValue(const std::string& name, const char* value) {
  condition_values_[name] = value;
}

void GraphContext::SetConditionValue(const std::string& name, const std::string& value) {
  condition_values_[name] = value;
}

void GraphContext::SetConditionValue(const std::string& name, bool value) {
  condition_values_[name] = value ? "true" : "false";
}

// NodeConstruction implementation.

NodeConstruction::NodeConstruction(const NodeDef& def) : node_def_(def) {
  input_num_ = def.input_arg_size();
  output_num_ = def.output_arg_size();
  for (auto i = 0; i < def.input_arg_size(); ++i) {
    if (def.input_arg(i).is_required())
      required_inputs_.push_back(i);
  }
  for (auto&& attr : def.attr()) {
    if (attr.type() == "b") {
      // DAG_DEBUG << "bool default_value " << attr.default_value();
      bool* tmp = AllocateAttr<bool>(attr.name());
      if (attr.default_value() == "true" || attr.default_value() == "1") {
        *tmp = true;
      } else {
        *tmp = false;
      }
    } else if (attr.type() == "d") {
      double* tmp = AllocateAttr<double>(attr.name());
      util::StringToDouble(attr.default_value(), tmp);
    } else if (attr.type() == "i") {
      int64_t* tmp = AllocateAttr<int64_t>(attr.name());
      util::StringToInt64(attr.default_value(), tmp);
    } else if (attr.type() == "string") {
      std::string* tmp = AllocateAttr<std::string>(attr.name());
      *tmp = attr.default_value();
    }
  }
}

NodeConstruction::~NodeConstruction() {
  for (auto&& it : attrs_map_) {
    it.second->Delete();
    delete it.second;
  }
  attrs_map_.clear();
  attrs_.clear();
}

// NodeContext implementation.

NodeContext::NodeContext(const NodeConstruction& option, GraphContext* graph_context)
    : node_name_(option.Name()), graph_context_(graph_context) {
  input_vec_.resize(option.GetNodeDef().input_arg_size());
  output_vec_.resize(option.GetNodeDef().output_arg_size());
  for (auto i = 0; i < option.GetNodeDef().input_arg_size(); ++i) {
    input_name_index_[option.GetNodeDef().input_arg(i).name()] = i;
  }
  for (auto i = 0; i < option.GetNodeDef().output_arg_size(); ++i) {
    output_name_index_[option.GetNodeDef().output_arg(i).name()] = i;
  }
  Clear();
}

NodeContext::~NodeContext() {
  for (auto&& it : var_map_) {
    it.second->Delete();
    delete it.second;
  }
  var_map_.clear();
}

void NodeContext::Clear() {
  // Use memset for contiguous pointer arrays instead of per-element loop.
  if (!input_vec_.empty()) {
    std::memset(input_vec_.data(), 0, input_vec_.size() * sizeof(input_vec_[0]));
  }
  if (!output_vec_.empty()) {
    std::memset(output_vec_.data(), 0, output_vec_.size() * sizeof(output_vec_[0]));
  }
  // Reuses memory by calling placement function.
  for (auto&& it : var_map_) {
    it.second->Placement();
  }
  // clear() removes all elements while preserving bucket capacity.
  op_loop_config_map_.clear();
  start_time_ = 0;
  time_cost_ = 0;
  for (auto&& it : op_list_) {
    delete it;
  }
  op_list_.clear();
  // clear() removes all elements while preserving bucket capacity.
  op_map_.clear();
}

OpBase* NodeContext::CreateOp(const std::string& op_name) {
  // Each operator will be instantiated only once.
  auto it = op_map_.find(op_name);
  if (it != op_map_.end()) {
    return it->second;
  }
  OpBase* op = ObjectFactory<OpBase>::Instance()->Create(op_name);
  if (op) {
    op->SetName(op_name);
    op_list_.push_back(op);
    // Only valid and properly initialized operators are executed.
    if (op->RegistrationRule(this) && op->Init(this)) {
      op_map_[op_name] = op;
    } else {
      op_map_[op_name] = nullptr;
      return nullptr;
    }
  } else {
    LOG(ERROR) << "Can't find the op implementation: " << op_name;
  }
  return op;
}

const std::string* NodeContext::ConditionValue(const std::string& name) const {
  return graph_context_->ConditionValue(name);
}
}  // namespace dag_frame
