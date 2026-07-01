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

#include "glog/logging.h"
#include "gtest/gtest.h"
#include "tbb/concurrent_unordered_map.h"

// Access private/protected members for testing.
#define private public
#define protected public

#include "core/graph.h"
#include "core/node.h"

#undef private
#undef protected

namespace dag_frame {

// Test node for graph node testing.
class TestNode : public Node {
 public:
  explicit TestNode(const NodeConstruction& option) : Node(option) {
    EXPECT_EQ(true, Option().BoolAttr(0));
    EXPECT_EQ(true, Option().BoolAttr("type"));
  }

  virtual void DoWork(NodeContext* context) const override {}
};

// Registers test node for graph node testing.
REGISTER_NODE(TestNode, graph_test_node_a)
    .Input("a", "int", true)
    .Output("b", "int")
    .Output("c", "int")
    .Attr("type", true);

// Test fixture for GraphNode testing.
class GraphNodeTest : public testing::Test {
 public:
  static void SetUpTestCase() {
    // Create nodes without thread pool.
    NodeRegister::GetInstance().CreateNodes(nullptr);
  }

  static void TearDownTestCase() {
    // Clean up nodes after all tests in this suite.
    NodeRegister::GetInstance().ClearNodes();
  }
};

// Tests basic node execution.
TEST_F(GraphNodeTest, NodeTest) {
  // Verifies that our test node is registered.
  EXPECT_GE(NodeRegister::GetInstance().NodeNum(), 1);
  Node* a = NodeRegister::GetInstance().GetNodes().at("graph_test_node_a");
  EXPECT_NE(nullptr, a);
  NodeContext c(a->Option(), nullptr);
  a->DoWork(&c);
}

// Tests NodeWrapper functionality.
// Verifies edge handling, context checking, and call semantics.
TEST_F(GraphNodeTest, NodeWrapperTest) {
  Node* a = NodeRegister::GetInstance().GetNodes().at("graph_test_node_a");
  GraphContext g_c;
  NodeContext c(a->Option(), &g_c);
  NodeWrapper n_w;
  n_w.node_ = a;
  n_w.node_context_ = &c;

  EXPECT_EQ(0, c.InputIndex("a"));
  EXPECT_EQ(0, c.OutputIndex("b"));

  EXPECT_EQ(true, n_w.IsEnd());
  EXPECT_EQ(false, n_w.CheckContext());

  Edge e1(nullptr, 1, nullptr, 1);
  n_w.out_edges_.push_back(&e1);
  int ia = 1;
  c.input_vec_[0] = &ia;
  EXPECT_EQ(false, n_w.IsEnd());
  EXPECT_EQ(true, n_w.CheckContext());

  n_w.in_edges_.push_back(&e1);
  n_w.in_edges_.push_back(&e1);
  EXPECT_EQ(false, n_w.Call());
  EXPECT_EQ(true, n_w.Call());
  n_w.Clear();
  EXPECT_EQ(false, n_w.Call());
  EXPECT_EQ(true, n_w.Call());
  n_w.Clear();
}

// Tests NodeContext input/output handling.
// Verifies index lookup and field access.
TEST_F(GraphNodeTest, NodeContextTest) {
  Node* a = NodeRegister::GetInstance().GetNodes().at("graph_test_node_a");
  GraphContext g_c;
  NodeContext c(a->Option(), &g_c);

  EXPECT_EQ(0, c.InputIndex("a"));
  EXPECT_FALSE(c.HasInput(0));
  EXPECT_FALSE(c.HasInput("a"));
  EXPECT_EQ(0, c.OutputIndex("b"));
  EXPECT_EQ(1, c.OutputIndex("c"));
  EXPECT_FALSE(c.HasOutput("b"));
  EXPECT_FALSE(c.HasOutput("c"));
  int ia = 1;
  c.input_vec_[0] = &ia;
  EXPECT_TRUE(c.HasInput(0));
  EXPECT_TRUE(c.HasInput("a"));
  c.output_vec_[0] = &ia;
  c.output_vec_[1] = &ia;
  EXPECT_TRUE(c.HasOutput("b"));
  EXPECT_TRUE(c.HasOutput("c"));
}

}  // namespace dag_frame
