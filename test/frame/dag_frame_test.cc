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

#include "frame/dag_frame.h"
#include "frame/dag_frame_option.h"
#include "test/test_graph.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Simple test nodes for dag_frame_core_test
class TestNodeA : public dag_frame::Node {
 public:
  explicit TestNodeA(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class TestNodeB : public dag_frame::Node {
 public:
  explicit TestNodeB(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class TestNodeC : public dag_frame::AsyncNode {
 public:
  explicit TestNodeC(const dag_frame::NodeConstruction& option) : dag_frame::AsyncNode(option) {}
  void AsyncDoWork(dag_frame::NodeContext* context, Callback done) const override { done(); }
};

class TestNodeD : public dag_frame::AsyncNode {
 public:
  explicit TestNodeD(const dag_frame::NodeConstruction& option) : dag_frame::AsyncNode(option) {}
  void AsyncDoWork(dag_frame::NodeContext* context, Callback done) const override { done(); }
};

class TestNodeF : public dag_frame::Node {
 public:
  explicit TestNodeF(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class TestNodeG : public dag_frame::Node {
 public:
  explicit TestNodeG(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

// Register test nodes
REGISTER_NODE(TestNodeA, a).Output("b", "int");
REGISTER_NODE(TestNodeB, b).Input("a", "int", false);
REGISTER_NODE(TestNodeC, c).Input("a", "int", false).Output("b", "int");
REGISTER_NODE(TestNodeD, d).Input("a", "int", false).Output("b", "int");
REGISTER_NODE(TestNodeF, f).Input("a", "int", true).Input("b", "int", true);
REGISTER_NODE(TestNodeG, g).Input("a", "int", false);

// Use TestGraph from test/test_graph.h for testing
// It provides valid graph topologies with registered nodes

// Tests DagFrame default construction.
TEST(DagFrameTest, DefaultConstruction) {
  DagFrame frame;
  // DagFrame should construct without errors.
}

// Tests DagFrame Build and Destroy.
TEST(DagFrameTest, BuildAndDestroy) {
  DagFrame frame;

  DagFrameOption option;
  option.graph_num_ = 2;
  option.thread_num_ = 2;
  option.InstallGraphConstructor<TestGraph>();

  // Build should succeed.
  ASSERT_NO_THROW(frame.Build(option));

  // Destroy should succeed.
  ASSERT_NO_THROW(frame.Destroy());
}

// Tests DagFrame DistributeGraph with no graphs available.
TEST(DagFrameTest, DistributeGraphNoGraphs) {
  DagFrame frame;

  DagFrameOption option;
  option.graph_num_ = 1;
  option.thread_num_ = 1;
  option.InstallGraphConstructor<TestGraph>();

  frame.Build(option);

  Graph* graph = nullptr;
  int32_t ret = frame.DistributeGraph(&graph);

  // Should succeed in getting a graph.
  EXPECT_EQ(static_cast<int32_t>(ExecuteCode::kSuccess), ret);
  EXPECT_NE(nullptr, graph);

  frame.Destroy();
}

// Tests DagFrame Execute method.
TEST(DagFrameTest, Execute) {
  DagFrame frame;

  DagFrameOption option;
  option.graph_num_ = 2;
  option.thread_num_ = 2;
  option.InstallGraphConstructor<TestGraph>();

  frame.Build(option);

  // Execute should succeed.
  int32_t ret = frame.Execute(0);
  EXPECT_EQ(static_cast<int32_t>(ExecuteCode::kSuccess), ret);

  frame.Destroy();
}

// Tests DagFrame GetGraph method.
TEST(DagFrameTest, GetGraph) {
  DagFrame frame;

  DagFrameOption option;
  option.graph_num_ = 1;
  option.thread_num_ = 1;
  option.InstallGraphConstructor<TestGraph>();

  frame.Build(option);

  Graph* graph = nullptr;
  bool ret = frame.GetGraph(&graph);

  // Should succeed in getting a graph.
  EXPECT_TRUE(ret);
  EXPECT_NE(nullptr, graph);

  frame.Destroy();
}

// Tests DagFrame with multiple graphs.
TEST(DagFrameTest, MultipleGraphs) {
  DagFrame frame;

  DagFrameOption option;
  option.graph_num_ = 10;
  option.thread_num_ = 4;
  option.InstallGraphConstructor<TestGraph>();

  frame.Build(option);

  // Execute multiple times.
  for (int i = 0; i < 10; ++i) {
    int32_t ret = frame.Execute(0);
    EXPECT_EQ(static_cast<int32_t>(ExecuteCode::kSuccess), ret);
  }

  frame.Destroy();
}

// Tests DagFrameOption default values.
TEST(DagFrameOptionTest, DefaultValues) {
  DagFrameOption option;

  EXPECT_EQ(0, option.graph_num_);
  EXPECT_EQ(0, option.thread_num_);
  EXPECT_EQ(nullptr, option.graph_constructor_);
  EXPECT_FALSE(option.enable_exp_flags_);
  EXPECT_FALSE(option.enable_var_flags_);
  EXPECT_FALSE(option.enable_tracker_);
  EXPECT_FALSE(option.enable_logger_);
  EXPECT_FALSE(option.enable_proto_logger_);
}

// Tests DagFrameOption with custom values.
TEST(DagFrameOptionTest, CustomValues) {
  DagFrameOption option;
  option.graph_num_ = 4;
  option.thread_num_ = 8;
  option.enable_exp_flags_ = true;
  option.enable_logger_ = true;

  EXPECT_EQ(4, option.graph_num_);
  EXPECT_EQ(8, option.thread_num_);
  EXPECT_TRUE(option.enable_exp_flags_);
  EXPECT_TRUE(option.enable_logger_);
}

// Tests ExecuteCode enum values.
TEST(ExecuteCodeTest, EnumValues) {
  EXPECT_EQ(0, static_cast<int>(ExecuteCode::kSuccess));
  EXPECT_EQ(1, static_cast<int>(ExecuteCode::kNoGraph));
  EXPECT_EQ(2, static_cast<int>(ExecuteCode::kOverLoad));
  EXPECT_EQ(3, static_cast<int>(ExecuteCode::kGetGraphFailed));
  EXPECT_EQ(4, static_cast<int>(ExecuteCode::kExecuteFailed));
}

}  // namespace dag_frame
