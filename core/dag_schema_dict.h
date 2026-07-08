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
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/dag_schema.pb.h"

namespace dag_frame {

// Name of the DAG schema dictionary.
static const std::string& kDagSchemaDictName = "dag_schema_dict";

// Experiment flag configuration item.
struct ExpVarItem {
  std::string raw_key;
  // Experiment ID. Pass -1 to GetVarValue to get empty string for non-existent exp_id.
  int32_t exp_id = -1;
  std::string flag_name;
  std::string expect_value;

  // Returns a string representation of this item.
  //
  // Returns:
  //   String representation containing all fields.
  std::string ToString() {
    std::stringstream ss;
    ss << "raw_key:" << raw_key << ", exp_id:" << exp_id << ", flag_name:" << flag_name
       << ", expect_value:" << expect_value;
    return ss.str();
  }
};

// Comparison type for condition evaluation.
enum class CompareType {
  kEqual = 0,
  kNotEqual = 1,
  kLessThan = 2,
  kLessEqual = 3,
  kGreaterThan = 4,
  kGreaterEqual = 5,
};

// Traffic rule configuration item.
struct ConditionItem {
  std::string key;
  CompareType compare_type = CompareType::kEqual;
  std::unordered_set<std::string> values;

  // Returns a string representation of this condition.
  //
  // Returns:
  //   String representation containing all fields.
  std::string ToString() {
    std::stringstream ss;
    ss << "key:" << key << ", compare_type:" << static_cast<int>(compare_type) << ", values:";
    for (auto it = values.begin(); it != values.end(); ++it) {
      ss << *it << ",";
    }
    return ss.str();
  }
};

// Type alias for node schema item.
using NodeSchemaItem = NodeSchema;

// DAG schema dictionary managing node schemas and configurations.
// This class loads and provides access to node schemas and their configurations.
class DagSchemaDict {
 public:
  DagSchemaDict() {}
  ~DagSchemaDict() {}

  // Loads the DAG schema from the configuration file.
  //
  // Returns:
  //   True if loading succeeded, false otherwise.
  bool Load();

  // Returns the supported flow rule dimensions.
  //
  // Returns:
  //   Pointer to the set of supported dimensions, or nullptr if not available.
  const std::unordered_set<std::string>* GetFlowRuleDimensions() const;

  // Returns the node schema for the given node name.
  //
  // Args:
  //   node_name: The name of the node.
  //
  // Returns:
  //   Pointer to the node schema, or nullptr if not found.
  const NodeSchemaItem* GetNodeSchema(const std::string& node_name) const;

  // Returns the operator type for the given operator name.
  //
  // Args:
  //   op_name: The name of the operator.
  //
  // Returns:
  //   The operator type, or -1 if not found.
  int32_t GetOpType(const std::string& op_name) const;

  // Returns the strategy type for the given operator name.
  //
  // Args:
  //   op_name: The name of the operator.
  //
  // Returns:
  //   The strategy type, or -1 if not found.
  int32_t GetStrategyType(const std::string& op_name) const;

  // Returns the debug level.
  //
  // Returns:
  //   The debug level.
  int32_t DebugLevel() const { return debug_level_; }

 private:
  // Map from node name to node schema.
  std::unordered_map<std::string, const NodeSchemaItem*> nodes_;
  // Set of supported flow rule dimensions.
  std::unordered_set<std::string> flow_rule_support_dimensions_;
  // Map from operator name to operator type.
  std::unordered_map<std::string, int32_t> op_types_;
  // Map from operator name to strategy type.
  std::unordered_map<std::string, int32_t> strategy_types_;
  // Debug level for logging.
  int32_t debug_level_ = 0;
  // Namespace prefix for node names.
  std::string namespace_prefix_;
  // DAG schema protobuf message.
  DagSchema dag_schema_;
};

}  // namespace dag_frame
