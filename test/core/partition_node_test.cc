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

#undef private
#undef protected

namespace dag_frame {

// Test partition node for partitioned execution testing.
class ENode : public PartitionNode {
 public:
  explicit ENode(const NodeConstruction& option) : PartitionNode(option) { SetPartitionNum(10); }

  // Executes work for a specific partition.
  //
  // Args:
  //   context: The node execution context.
  //   partition_index: The index of the partition to execute.
  virtual void PartitionDoWork(NodeContext* context, int32_t partition_index) const override {
    auto* results = context->MutableVar<std::vector<int32_t>>("r");
    results->at(partition_index) = partition_index;
  }

  // Pre-work initialization.
  // Allocates and resizes the results vector.
  //
  // Args:
  //   context: The node execution context.
  virtual void CustomPreWork(NodeContext* context) const override {
    auto* results = context->AllocateVar<std::vector<int32_t>>("r");
    results->resize(PartitionNum());
  }

  // Post-work verification.
  // Verifies the results vector size matches partition count.
  //
  // Args:
  //   context: The node execution context.
  virtual void CustomPostWork(NodeContext* context) const override {
    auto* results = context->MutableVar<std::vector<int32_t>>("r");
    EXPECT_EQ(PartitionNum(), results->size());
  }
};

// Test fixture for PartitionNode testing.
class PartitionNodeTest : public GraphTestBase {
 public:
  virtual void Init() override {}
  virtual void Release() override {}
};

// Tests partition node execution with different partition counts.
// Verifies correct partitioned execution and result aggregation.
TEST_F(PartitionNodeTest, PartitionNodeBaseTest) {
  GraphContext graph_ctx;
  NodeDef def;
  def.set_name("e");
  NodeConstruction e_cst(def);
  PartitionNode* node = new ENode(e_cst);
  node->thread_pool_ = &thread_pool_;
  NodeContext e_ctx(node->Option(), &graph_ctx);
  NodeWrapper nw;
  nw.node_ = node;
  nw.node_context_ = &e_ctx;

  // Use FastJobWaiter to wait for async execution to complete.
  util::FastJobWaiter job_waiter;
  nw.Execute(job_waiter.NewJob());
  job_waiter.Wait();

  NodeContext* context = nw.node_context_;
  auto* results = context->MutableVar<std::vector<int32_t>>("r");
  EXPECT_EQ(10, results->size());
  EXPECT_EQ(0, results->at(0));
  EXPECT_EQ(5, results->at(5));
  EXPECT_EQ(9, results->at(9));

  // Test with 1 partition.
  nw.Clear();
  node->SetPartitionNum(1);
  nw.Execute(job_waiter.NewJob());
  job_waiter.Wait();
  results = context->MutableVar<std::vector<int32_t>>("r");
  EXPECT_EQ(1, results->size());
  EXPECT_EQ(0, results->at(0));

  // Test with 3 partitions.
  nw.Clear();
  node->SetPartitionNum(3);
  nw.Execute(job_waiter.NewJob());
  job_waiter.Wait();
  results = context->MutableVar<std::vector<int32_t>>("r");
  EXPECT_EQ(3, results->size());
  EXPECT_EQ(0, results->at(0));
  EXPECT_EQ(1, results->at(1));
  EXPECT_EQ(2, results->at(2));
  delete node;
}

}  // namespace dag_frame
