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

#include <cxxabi.h>
#include <string>
#include <vector>
#include "core/node.h"
#include "util/strings.h"
#include "util/timestamp.h"

namespace dag_frame {

// ============================================================================
// Node Implementation
// ============================================================================

std::string Node::ClassName() const {
  // Demangle the C++ type name to get a human-readable form.
  char* demangle_name =
      abi::__cxa_demangle(typeid(*this).name(), nullptr, nullptr, nullptr);  // NOLINT
  std::string type_name;
  if (nullptr != demangle_name) {
    type_name = demangle_name;
    free(demangle_name);
  }
  // Split the type name by "::" to extract the class name.
  std::vector<std::string> items;
  util::SplitString(type_name, "::", &items);
  return items.back();
}

void Node::DoWork(NodeContext* context) const {
  // Execute associated operations if they exist.
  if (Option().HasOp()) {
    ExecuteOps(context);
  }
}

void Node::ExecuteOps(NodeContext* context) const {
  // Get the node schema which contains the operation definitions.
  const NodeSchemaItem& node_schema = Option().GetNodeSchema();
  // VLOG(1) << "op node:" << Name() << " schema: " << node_schema.ShortDebugString();
  // Execute the top-level condition functions from the schema.
  ExecuteNextLevelFunction(context, node_schema.condition_functions());
}

void Node::ExecuteLoop(NodeContext* context, const LoopSchema& loop,
                       const ConditionFunctionSchema& condition_function) const {
  if (loop.loop_type() == LoopSchema::kFor) {
    // Record loop start time for time quota tracking.
    uint64_t loop_start_time = util::GetTimestamp();
    // Get the time quota allocated for this loop (0 means no limit).
    uint64_t loop_time_cut_quota = context->LoopTimeCut(loop.list_name());
    switch (loop.list_type()) {
      case LoopSchema::kRankList: {
        // LOG(ERROR) << "list name " << loop.list_name();
        // Get the rank list to iterate over.
        auto* l = context->MutableVar<RankList>(loop.list_name());
        for (auto&& v : *l) {
          // Check if time quota is exceeded.
          if (loop_time_cut_quota > 0) {
            if (util::GetTimestamp() - loop_start_time >= loop_time_cut_quota) {
              context->RecordLoopTimeCut(loop.list_name());
              break;
            }
          }
          // LOG(ERROR) << "value out: " << v << " " << loop.value();
          // Set the loop variable and execute the condition function.
          context->SetBorrowedVar(loop.value(), v);
          if (!ExecuteFunction(context, condition_function)) {
            break;
          }
        }
        break;
      }
      case LoopSchema::kStdVector: {
        // LOG(ERROR) << "list name " << loop.list_name();
        // Get the standard vector to iterate over.
        auto* l = context->MutableVar<std::vector<void*>>(loop.list_name());  // NOLINT
        for (auto&& v : *l) {
          // Check if time quota is exceeded.
          if (loop_time_cut_quota > 0) {
            if (util::GetTimestamp() - loop_start_time >= loop_time_cut_quota) {
              context->RecordLoopTimeCut(loop.list_name());
              break;
            }
          }
          // LOG(ERROR) << "value out: " << v << " " << loop.value();
          // Set the loop variable and execute the condition function.
          context->SetBorrowedVar(loop.value(), v);
          if (!ExecuteFunction(context, condition_function)) {
            break;
          }
        }
        break;
      }
      default:
        LOG(FATAL) << "Unsupport list type " << loop.list_type();
    }
  }
}

bool Node::ExecuteFunction(NodeContext* context, const ConditionFunctionSchema& function) const {
  // Execute all operations in the function.
  for (auto op_i = 0; op_i < function.ops_size(); ++op_i) {
    if (!ExecuteOneOp(context, function.ops(op_i))) {
      return false;
    }
  }
  // Recursively execute nested condition functions.
  if (!ExecuteNextLevelFunction(context, function.condition_functions())) {
    return false;
  }
  return true;
}

bool Node::ExecuteNextLevelFunction(
    NodeContext* context,
    const google::protobuf::RepeatedPtrField<ConditionFunctionSchema>& condition_functions) const {
  int32_t condition_id = 0;
  for (auto f_i = 0; f_i < condition_functions.size(); ++f_i) {
    auto& condition_function = condition_functions.at(f_i);
    // Only one of loop or conditions can exist.
    // Execute loop if present.
    if (condition_function.has_loop()) {
      ExecuteLoop(context, condition_function.loop(), condition_function);
      continue;
    }
    // Skip if this condition ID already matched (for else-if logic).
    if (condition_function.id() > 0 && condition_function.id() == condition_id) {
      // LOG(ERROR) << "Else condition unmatch" << condition_function.id();
      continue;
    }
    // Check if conditions match.
    bool match_conditions = false;
    if (!condition_function.has_conditions() ||
        CheckCondition(context, condition_function.conditions())) {
      match_conditions = true;
    }
    if (!match_conditions) {
      // LOG(ERROR) << "Conditions unmatch";
      continue;
    }
    // Record the matched condition ID.
    condition_id = condition_function.id();
    // Recursively execute the matched condition function.
    if (!ExecuteFunction(context, condition_function)) {
      return false;
    }
  }
  return true;
}

bool Node::ExecuteOneOp(NodeContext* context, const OpSchema& op_schema) const {
  // Create the operation instance.
  auto* op = context->CreateOp(op_schema.name());
  if (!op) {
    // Return true if operation doesn't exist (skip silently).
    return true;
  }
  // Execute the operation.
  return op->do_work(context);
}

bool Node::CheckCondition(NodeContext* context, const ConditionSchema& op_schema) const {
  const std::string* real_value = nullptr;
  switch (op_schema.op()) {
    case ConditionSchema::kOr:
      // OR: returns true if any sub-condition is true.
      for (auto i = 0; i < op_schema.conditions_size(); ++i) {
        if (CheckCondition(context, op_schema.conditions(i))) {
          return true;
        }
      }
      return false;
    case ConditionSchema::kAnd:
      // AND: returns true only if all sub-conditions are true.
      for (auto i = 0; i < op_schema.conditions_size(); ++i) {
        if (!CheckCondition(context, op_schema.conditions(i))) {
          return false;
        }
      }
      return true;
    case ConditionSchema::kNot:
      // NOT: returns the negation of the sub-condition.
      CHECK_EQ(op_schema.conditions_size(), 1);
      return !CheckCondition(context, op_schema.conditions(0));
    case ConditionSchema::kEQ:
      // EQ: equality comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value == op_schema.value();
    case ConditionSchema::kNE:
      // NE: not-equal comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value != op_schema.value();
    case ConditionSchema::kBT:
      // BT: greater-than comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value > op_schema.value();
    case ConditionSchema::kBE:
      // BE: greater-than-or-equal comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value >= op_schema.value();
    case ConditionSchema::kLT:
      // LT: less-than comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value < op_schema.value();
    case ConditionSchema::kLE:
      // LE: less-than-or-equal comparison.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return *real_value <= op_schema.value();
    case ConditionSchema::kIn:
      // IN: checks if value exists in the values map.
      CHECK_EQ(op_schema.conditions_size(), 0);
      real_value = context->ConditionValue(op_schema.name());
      if (!real_value) {
        return false;
      }
      return op_schema.values_map().find(*real_value) != op_schema.values_map().end();
    default:
      LOG(ERROR) << "Invalid op " << op_schema.op();
  }
  return false;
}

// ============================================================================
// AsyncNode Implementation
// ============================================================================

void AsyncNode::AsyncDoWork(NodeContext* context, Callback done) const {
  if (Option().HasOp()) {
    ExecuteOps(context);
  }
  done();
}

// ============================================================================
// NodeWrapper Implementation
// ============================================================================

NodeWrapper::NodeWrapper() {
  Clear();
}

void NodeWrapper::Clear() {
  called_counter_ = 0;
  if (node_context_)
    node_context_->Clear();
}

void NodeWrapper::AsyncContinue(Callback done) {
  if (node_context_->thread_id_ != std::this_thread::get_id()) {
    node_->SubmitTask([this, done = std::move(done)]() mutable { Continue(std::move(done)); });
  } else {
    Continue(std::move(done));
  }
}

void NodeWrapper::Continue(Callback done) {
  node_->PostWork(node_context_);
  node_context_->PostWork();
  node_context_->time_cost_ = util::GetTimestamp() - node_context_->start_time_;
  VLOG(1) << "End execute node : " << node_->Name() << " time_cost=" << node_context_->time_cost_;
  if (done)
    done();
}

void NodeWrapper::Execute(Callback done) {
  VLOG(1) << "Start execute node : " << node_->Name();
  node_context_->start_time_ = util::GetTimestamp();
  node_context_->PreWork();
  node_->PreWork(node_context_);
  if (node_->IsNodeType(NodeType::kAsync)) {
    node_context_->thread_id_ = std::this_thread::get_id();
    if (done) {
      static_cast<const AsyncNode*>(node_)->AsyncDoWork(
          node_context_,
          [this, done = std::move(done)]() mutable { AsyncContinue(std::move(done)); });
    } else {
      util::FastJobWaiter job_waiter;
      static_cast<const AsyncNode*>(node_)->AsyncDoWork(
          node_context_,
          [this, job = job_waiter.NewJob()]() mutable { AsyncContinue(std::move(job)); });
      job_waiter.Wait();
    }
  } else if (node_->IsNodeType(NodeType::kPartition)) {
    node_context_->thread_id_ = std::this_thread::get_id();
    if (done) {
      static_cast<const PartitionNode*>(node_)->AsyncDoWork(
          node_context_,
          [this, done = std::move(done)]() mutable { AsyncContinue(std::move(done)); });
    } else {
      util::FastJobWaiter job_waiter;
      static_cast<const PartitionNode*>(node_)->AsyncDoWork(
          node_context_,
          [this, job = job_waiter.NewJob()]() mutable { AsyncContinue(std::move(job)); });
      job_waiter.Wait();
    }
  } else {
    // Base node: execute synchronously.
    node_->DoWork(node_context_);
    Continue(done);
  }
}

bool NodeWrapper::CheckContext() const {
  for (auto i : node_->option_.RequiredInputs()) {
    if (!node_context_->HasInput(i)) {
      return false;
    }
  }
  return true;
}

// ============================================================================
// NodeRegister Implementation
// ============================================================================

NodeRegister::NodeRegister() {}

NodeRegister::NodeRegister(const std::string& class_name, std::unique_ptr<NodeFactory> f) {
  InitInternal(class_name, std::move(f));
}

NodeRegister::NodeRegister(const std::string& class_name,
                           Node* (*create_fn)(const NodeConstruction&)) {
  InitInternal(class_name, std::make_unique<PtrNodeFactory>(create_fn));
}

NodeRegister::~NodeRegister() {
  factorys_.clear();
  node_defs_.clear();
}

void NodeRegister::InitInternal(const std::string& class_name, std::unique_ptr<NodeFactory> f) {
  GetInstance().Add(class_name, std::move(f));
}

NodeDef* NodeRegister::AddNodeDef() {
  node_defs_.push_back(NodeDef());
  return &node_defs_.back();
}

Node* NodeRegister::CreateNode(const NodeConstruction& node_construction) {
  auto it = factorys_.find(node_construction.ClassName());
  if (it != factorys_.end()) {
    return it->second.get()->Create(node_construction);
  }
  return nullptr;
}

void NodeRegister::CreateNodes(util::ThreadPool* thread_pool) {
  // Reserve space for node constructions.
  node_constructions_.reserve(node_defs_.size());
  // Load DAG schema dictionary.
  dag_schema_dict_.Load();
  for (auto&& def : node_defs_) {
    // Create node construction and load its schema.
    NodeConstruction* cst = new NodeConstruction(def);
    cst->node_schema_ = dag_schema_dict_.GetNodeSchema(cst->Name());
    // Create the node instance.
    Node* node = CreateNode(*cst);
    CHECK(node) << "Failed to create node for class: " << cst->ClassName()
                << ", name: " << cst->Name();
    node->thread_pool_ = thread_pool;
    nodes_[cst->Name()] = node;
    node_constructions_.push_back(cst);
  }
}

void NodeRegister::ClearNodes() {
  for (auto&& it : nodes_) {
    delete it.second;
  }
  nodes_.clear();
  for (auto&& it : node_constructions_) {
    delete it;
  }
  node_constructions_.clear();
}

}  // namespace dag_frame
