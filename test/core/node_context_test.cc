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
#include "test/core/common_test.h"
#include "test/core/test_node_def.h"

#undef private
#undef protected

namespace dag_frame {

// Tests NodeContext base functionality including variable allocation and clearing.
TEST(NodeContextTest, NodeContextBaseTest) {
  TestRequest request;
  TestResponse response;
  GraphContext graph_ctx;
  graph_ctx.AddField(&request);
  graph_ctx.AddField(&response);

  NodeDef def;
  def.set_name("a");
  NodeConstruction a_cst(def);
  *a_cst.AllocateAttr<bool>("type") = true;
  Node* a = new ANode(a_cst);
  NodeContext a_ctx(a->Option(), &graph_ctx);
  a_ctx.input_vec_ = {a, a};
  a_ctx.output_vec_ = {a, a};
  *a_ctx.AllocateVar<std::string>("ctx_string") = "1234567890123456789012345678901234567890";
  EXPECT_EQ(a, a_ctx.input_vec_[0]);
  a_ctx.Clear();
  EXPECT_EQ(nullptr, a_ctx.input_vec_[0]);
  EXPECT_EQ(nullptr, a_ctx.input_vec_[1]);
  EXPECT_EQ(nullptr, a_ctx.output_vec_[0]);
  EXPECT_EQ(nullptr, a_ctx.output_vec_[1]);
  delete a;
}

// Tests condition value handling with different types.
// Verifies string conversion of various input types.
TEST(NodeContextTest, ConditionTest) {
  GraphContext graph_ctx;
  NodeDef def;
  def.set_name("a");
  NodeConstruction a_cst(def);
  NodeContext a_ctx(a_cst, &graph_ctx);

  a_ctx.SetConditionValue("a", "true");
  a_ctx.SetConditionValue("b", true);
  a_ctx.SetConditionValue("c", "1");
  a_ctx.SetConditionValue("d", 1);
  a_ctx.SetConditionValue("e", 1.1);

  EXPECT_EQ("true", *a_ctx.ConditionValue("a"));
  EXPECT_EQ("true", *a_ctx.ConditionValue("b"));
  EXPECT_EQ("1", *a_ctx.ConditionValue("c"));
  EXPECT_EQ("1", *a_ctx.ConditionValue("d"));
  EXPECT_EQ("1.100000", *a_ctx.ConditionValue("e"));
}

}  // namespace dag_frame
