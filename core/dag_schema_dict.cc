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

#include "core/dag_schema_dict.h"

#include <fstream>
#include <google/protobuf/text_format.h>
#include <gflags/gflags.h>
#include <glog/logging.h>
#include <string>
#include <vector>

namespace dag_frame {

// Flag for the DAG schema configuration file path.
DEFINE_string(dag_schema_config_file, "",
              "Path to the schema configuration file, e.g., ../data/dag_schema_config.txt");

bool DagSchemaDict::Load() {
  if (FLAGS_dag_schema_config_file.empty())
    return false;
  flow_rule_support_dimensions_.clear();
  nodes_.clear();
  op_types_.clear();
  strategy_types_.clear();
  debug_level_ = 0;
  std::ifstream fin(FLAGS_dag_schema_config_file, std::ios::binary);
  if (!fin.is_open()) {
    LOG(ERROR) << "DagSchemaDict cannot open " << FLAGS_dag_schema_config_file;
    return false;
  }
  std::stringstream buffer;
  buffer << fin.rdbuf();
  // Parses the schema from the text format.
  if (google::protobuf::TextFormat::ParseFromString(buffer.str(), &dag_schema_)) {
    VLOG(1) << "Parsed successfully:\n" << dag_schema_.DebugString();
  } else {
    LOG(ERROR) << "Dag Schema proto parse failed for " << FLAGS_dag_schema_config_file;
  }

  for (auto i = 0; i < dag_schema_.nodes_size(); ++i) {
    auto&& node_schema = dag_schema_.nodes(i);
    if (node_schema.node_name().empty() || node_schema.condition_functions_size() == 0)
      continue;
    nodes_[node_schema.node_name()] = &node_schema;
  }

  LOG(INFO) << "Loaded DagSchemaDict. Node count: " << nodes_.size()
            << " file: " << FLAGS_dag_schema_config_file;
  return true;
}

const std::unordered_set<std::string>* DagSchemaDict::GetFlowRuleDimensions() const {
  return &flow_rule_support_dimensions_;
}

const NodeSchemaItem* DagSchemaDict::GetNodeSchema(const std::string& node_name) const {
  auto it = nodes_.find(node_name);
  if (it == nodes_.end())
    return nullptr;
  return it->second;
}

int32_t DagSchemaDict::GetOpType(const std::string& op_name) const {
  return op_types_.find(op_name) == op_types_.end() ? -1 : op_types_.at(op_name);
}

int32_t DagSchemaDict::GetStrategyType(const std::string& op_name) const {
  return strategy_types_.find(op_name) == strategy_types_.end() ? -1 : strategy_types_.at(op_name);
}

}  // namespace dag_frame
