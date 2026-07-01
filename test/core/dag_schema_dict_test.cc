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

#include <gflags/gflags.h>
#include "gtest/gtest.h"

namespace dag_frame {

// Declare the gflags flag defined in dag_schema_dict.cc
DECLARE_string(dag_schema_config_file);

// Tests DagSchemaDict default construction.
TEST(DagSchemaDictTest, DefaultConstruction) {
  DagSchemaDict dict;

  // Default debug level should be 0.
  EXPECT_EQ(0, dict.DebugLevel());

  // No node schemas loaded.
  EXPECT_EQ(nullptr, dict.GetNodeSchema("nonexistent"));

  // No op types loaded.
  EXPECT_EQ(-1, dict.GetOpType("nonexistent"));

  // No strategy types loaded.
  EXPECT_EQ(-1, dict.GetStrategyType("nonexistent"));
}

// Tests that Load returns false when no config file is specified.
TEST(DagSchemaDictTest, LoadEmptyConfigPath) {
  DagSchemaDict dict;

  // By default, FLAGS_dag_schema_config_file is empty, Load should return false.
  EXPECT_FALSE(dict.Load());
}

// Tests that Load returns false for a non-existent config file.
TEST(DagSchemaDictTest, LoadNonExistentFile) {
  DagSchemaDict dict;

  // Temporarily set the flag to a non-existent file.
  // Note: This modifies a global flag; in a parallel test environment,
  // this could cause issues. Using a unique unlikely path.
  std::string old_value = FLAGS_dag_schema_config_file;
  FLAGS_dag_schema_config_file = "/tmp/nonexistent_dag_schema_config_12345.txt";
  EXPECT_FALSE(dict.Load());
  FLAGS_dag_schema_config_file = old_value;
}

// Tests GetFlowRuleDimensions returns an empty set initially.
TEST(DagSchemaDictTest, GetFlowRuleDimensionsEmpty) {
  DagSchemaDict dict;

  const auto* dimensions = dict.GetFlowRuleDimensions();
  ASSERT_NE(nullptr, dimensions);
  EXPECT_TRUE(dimensions->empty());
}

// Tests GetNodeSchema returns nullptr for unknown nodes.
TEST(DagSchemaDictTest, GetNodeSchemaNotFound) {
  DagSchemaDict dict;

  EXPECT_EQ(nullptr, dict.GetNodeSchema("unknown_node"));
  EXPECT_EQ(nullptr, dict.GetNodeSchema(""));
}

// Tests GetOpType returns -1 for unknown operators.
TEST(DagSchemaDictTest, GetOpTypeNotFound) {
  DagSchemaDict dict;

  EXPECT_EQ(-1, dict.GetOpType("unknown_op"));
  EXPECT_EQ(-1, dict.GetOpType(""));
}

// Tests GetStrategyType returns -1 for unknown operators.
TEST(DagSchemaDictTest, GetStrategyTypeNotFound) {
  DagSchemaDict dict;

  EXPECT_EQ(-1, dict.GetStrategyType("unknown_op"));
  EXPECT_EQ(-1, dict.GetStrategyType(""));
}

// Tests Load with a valid config file containing node schemas.
TEST(DagSchemaDictTest, LoadValidConfig) {
  // Create a temporary config file with a valid DagSchema.
  const std::string config_path = "/tmp/dag_schema_dict_test_config.txt";
  std::ofstream ofs(config_path);
  ofs << "nodes { node_name: \"test_node\" condition_functions { key: \"test_key\" } }";
  ofs.close();

  DagSchemaDict dict;

  std::string old_value = FLAGS_dag_schema_config_file;
  FLAGS_dag_schema_config_file = config_path;
  EXPECT_TRUE(dict.Load());
  FLAGS_dag_schema_config_file = old_value;

  // Verify loaded data.
  const auto* schema = dict.GetNodeSchema("test_node");
  ASSERT_NE(nullptr, schema);
  EXPECT_EQ("test_node", schema->node_name());

  // Cleanup.
  std::remove(config_path.c_str());
}

}  // namespace dag_frame
