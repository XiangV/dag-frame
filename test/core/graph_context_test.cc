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

#undef private
#undef protected

namespace dag_frame {

// Test node for graph context testing.
class TestNode : public Node {
 public:
  explicit TestNode(const NodeConstruction& option) : Node(option) {
    EXPECT_EQ(true, Option().BoolAttr(0));
    EXPECT_EQ(true, Option().BoolAttr("type"));
  }

  virtual void DoWork(NodeContext* context) const override {}
};

// Registers test node for graph context testing.
REGISTER_NODE(TestNode, a).Input("a", "int", true).Output("b", "int").Attr("type", true);

// Test fixture for GraphContext testing.
class GraphContextTest : public testing::Test {
 public:
  static void SetUpTestCase() { NodeRegister::GetInstance().CreateNodes(nullptr); }
  static void TearDownTestCase() {}
};

// Tests NodeContext input handling.
TEST_F(GraphContextTest, NodeContextTest) {
  Node* a = NodeRegister::GetInstance().GetNodes().at("a");
  GraphContext g_c;
  NodeContext c(a->Option(), &g_c);
  EXPECT_EQ(false, c.HasInput(0));
  EXPECT_EQ(nullptr, c.MutableInput<int>(0));
}

}  // namespace dag_frame
