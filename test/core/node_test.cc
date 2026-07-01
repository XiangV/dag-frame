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

// Tests basic node execution functionality.
TEST(NodeTest, Test1) {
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
  NodeWrapper aw;
  aw.node_ = a;
  aw.node_context_ = &a_ctx;
  aw.Execute(nullptr);

  // Verify node execution result.
  EXPECT_EQ("a", response.result);

  delete a;
}

}  // namespace dag_frame
