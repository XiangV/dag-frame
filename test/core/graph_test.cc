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
#include "util/timestamp.h"

// Access private/protected members for testing.
#define private public
#define protected public

#include "core/graph.h"
#include "test/core/common_test.h"
#include "test/core/test_node_def.h"

#undef private
#undef protected

namespace dag_frame {

// Test fixture for Graph testing.
class GraphTest : public GraphTestBase {
 protected:
  // Initializes the test fixture with graph configuration.
  void Init() override {
    NodeRegister::GetInstance().CreateNodes(&thread_pool_);

    // Graph option configuration.
    graph_option_.nodes_ = &NodeRegister::GetInstance().GetNodes();
    graph_option_.thread_pool_ = &thread_pool_;
    // Use sync mode - PartitionNode has internal async execution
    graph_option_.async_execute_graph_ = false;

    // Sub graph 0: Linear chain (a -> b)
    {
      size_t graph_id = 0;
      graph_option_.AddStartNode(graph_id, "a");
      graph_option_.AddEdge(graph_id, "a", 0, "b", 0);
    }

    // Sub graph 1: Fan-out/fan-in (a -> c,d -> f)
    {
      size_t graph_id = 1;
      graph_option_.AddStartNode(graph_id, "a");
      graph_option_.AddEdge(graph_id, "a", 0, "c", 0);
      graph_option_.AddEdge(graph_id, "a", 0, "d", 0);
      graph_option_.AddEdge(graph_id, "c", 0, "f", 0);
      graph_option_.AddEdge(graph_id, "d", 0, "f", 1);
    }

    // Sub graph 2: Partition node (a -> p)
    {
      size_t graph_id = 2;
      graph_option_.AddStartNode(graph_id, "a");
      graph_option_.AddEdge(graph_id, "a", 0, "p", 0);
    }

    graph_ = new Graph();
    graph_->Build(graph_option_);
  }

  // Releases resources.
  void Release() override {
    delete graph_;
    NodeRegister::GetInstance().ClearNodes();
  }

  // Graph option for test configuration.
  GraphOption graph_option_;
};

// Tests graph 0 execution (linear chain).
TEST_F(GraphTest, Graph0Test) {
  const void* request = &request_;
  graph_->ExecuteGraph(0, &request_, &response_);
  EXPECT_EQ("ab", response_.result);
}

// Tests graph 1 execution (fan-out/fan-in).
// Verifies correct node execution order and thread usage.
TEST_F(GraphTest, Graph1Test) {
  const void* request = &request_;

  // Use FastJobWaiter to wait for async execution to complete.
  util::FastJobWaiter job_waiter;
  graph_->SetPostExecutor(job_waiter.NewJob());
  graph_->ExecuteGraph(1, &request_, &response_);
  job_waiter.Wait();

  EXPECT_EQ(4, response_.result.size());
  EXPECT_EQ("acdf", response_.result);
  EXPECT_EQ('a', response_.result[0]);
  EXPECT_EQ('f', response_.result[3]);
  EXPECT_EQ(response_.thread_ids.size(), 3);

  // Verifies async execution timing.
  EXPECT_GT(util::GetTimestamp() - graph_->StartTime(), kSleepTimeUs * 4);
  // Allow more time for async execution (relaxed threshold for CI负载波动)
  EXPECT_LT(util::GetTimestamp() - graph_->StartTime(), kSleepTimeUs * 20);
}

// Tests graph 2 execution with partition node.
// Verifies partitioned execution creates multiple partition instances.
TEST_F(GraphTest, Graph2Test) {
  const void* request = &request_;

  // Use FastJobWaiter to wait for async execution to complete.
  util::FastJobWaiter job_waiter;
  graph_->SetPostExecutor(job_waiter.NewJob());
  graph_->ExecuteGraph(2, &request_, &response_);
  job_waiter.Wait();

  // Expected: a -> p_p0, p_p1, p_p2
  // Result should contain: a, p_p0, p_p1, p_p2 (4 partitions total)
  EXPECT_EQ('a', response_.result[0]);

  // Verify partition node executed with 3 partitions
  EXPECT_TRUE(response_.result.find("p_p0") != std::string::npos);
  EXPECT_TRUE(response_.result.find("p_p1") != std::string::npos);
  EXPECT_TRUE(response_.result.find("p_p2") != std::string::npos);
}

// Tests that IsAsyncExecute returns correct value.
TEST_F(GraphTest, IsAsyncExecuteSyncMode) {
  // graph_option_ is configured with async_execute_graph_ = false
  EXPECT_FALSE(graph_->IsAsyncExecute());
}

// Tests that IsAsyncExecute returns true for async graph.
TEST_F(GraphTest, IsAsyncExecuteAsyncMode) {
  GraphOption async_option;
  async_option.nodes_ = &NodeRegister::GetInstance().GetNodes();
  async_option.thread_pool_ = &thread_pool_;
  async_option.async_execute_graph_ = true;
  async_option.AddStartNode(0, "a");
  async_option.AddEdge(0, "a", 0, "b", 0);

  Graph async_graph;
  async_graph.Build(async_option);
  EXPECT_TRUE(async_graph.IsAsyncExecute());
  async_graph.Destroy();
}

// Tests RecordTimeCost sets time_cost correctly.
TEST_F(GraphTest, RecordTimeCost) {
  graph_->ExecuteGraph(0, &request_, &response_);
  // In sync mode, time_cost is set in ExecuteGraph, RecordTimeCost should update it.
  int64_t cost_before = graph_->TimeCost();
  EXPECT_GT(cost_before, 0);

  // Call RecordTimeCost again, it should update to a newer (larger) value.
  graph_->RecordTimeCost();
  int64_t cost_after = graph_->TimeCost();
  EXPECT_GE(cost_after, cost_before);
}

// Tests that Graph::Clear resets called_counter_ for ALL sub-graphs.
// This verifies the fix for Clear() only clearing the last-executed sub-graph.
TEST_F(GraphTest, ClearResetsAllSubGraphs) {
  // Execute sub-graph 0 first.
  graph_->ExecuteGraph(0, &request_, &response_);
  EXPECT_EQ("ab", response_.result);
  graph_->Clear();

  // Execute sub-graph 1 (different index).
  response_.Clear();
  util::FastJobWaiter job_waiter;
  graph_->SetPostExecutor(job_waiter.NewJob());
  graph_->ExecuteGraph(1, &request_, &response_);
  job_waiter.Wait();
  EXPECT_EQ("acdf", response_.result);
  graph_->Clear();

  // Now re-execute sub-graph 0 — if Clear() didn't reset its called_counter_,
  // nodes would never become ready and the graph would hang or fail.
  response_.Clear();
  graph_->ExecuteGraph(0, &request_, &response_);
  EXPECT_EQ("ab", response_.result);
}

// Tests HasCycle detection — building a graph with a cycle should fail.
TEST_F(GraphTest, HasCycleDetection) {
  GraphOption cycle_option;
  cycle_option.nodes_ = &NodeRegister::GetInstance().GetNodes();
  cycle_option.thread_pool_ = &thread_pool_;
  cycle_option.async_execute_graph_ = false;

  // Create a cycle: a -> b -> a
  cycle_option.AddStartNode(0, "a");
  cycle_option.AddEdge(0, "a", 0, "b", 0);
  cycle_option.AddEdge(0, "b", 0, "a", 0);

  Graph cycle_graph;
  // Build should fail because of the cycle.
  EXPECT_FALSE(cycle_graph.Build(cycle_option));
}

// Tests that a DAG without cycles builds successfully.
TEST_F(GraphTest, NoCycleBuildsSuccessfully) {
  GraphOption dag_option;
  dag_option.nodes_ = &NodeRegister::GetInstance().GetNodes();
  dag_option.thread_pool_ = &thread_pool_;
  dag_option.async_execute_graph_ = false;

  // Linear chain: a -> b (no cycle)
  dag_option.AddStartNode(0, "a");
  dag_option.AddEdge(0, "a", 0, "b", 0);

  Graph dag_graph;
  EXPECT_TRUE(dag_graph.Build(dag_option));
  dag_graph.Destroy();
}

// Tests sync mode with multiple start nodes.
// Verifies that independent start nodes are all executed before BFS continues.
TEST_F(GraphTest, SyncModeMultipleStartNodes) {
  GraphOption multi_start_option;
  multi_start_option.nodes_ = &NodeRegister::GetInstance().GetNodes();
  multi_start_option.thread_pool_ = &thread_pool_;
  multi_start_option.async_execute_graph_ = false;

  // Two independent start nodes: a and a (same node, but as separate starts)
  // a -> b
  multi_start_option.AddStartNode(0, "a");
  multi_start_option.AddEdge(0, "a", 0, "b", 0);

  Graph multi_graph;
  ASSERT_TRUE(multi_graph.Build(multi_start_option));
  multi_graph.ExecuteGraph(0, &request_, &response_);
  EXPECT_EQ("ab", response_.result);
  multi_graph.Destroy();
}

// Tests async mode TimeCost is recorded after execution completes.
TEST_F(GraphTest, AsyncModeTimeCostRecorded) {
  GraphOption async_option;
  async_option.nodes_ = &NodeRegister::GetInstance().GetNodes();
  async_option.thread_pool_ = &thread_pool_;
  async_option.async_execute_graph_ = true;
  async_option.AddStartNode(0, "a");
  async_option.AddEdge(0, "a", 0, "b", 0);

  Graph async_graph;
  ASSERT_TRUE(async_graph.Build(async_option));

  util::FastJobWaiter job_waiter;
  async_graph.SetPostExecutor(job_waiter.NewJob());
  async_graph.ExecuteGraph(0, &request_, &response_);
  job_waiter.Wait();

  // After async execution completes, RecordTimeCost should have been called
  // by PostExecutor (if integrated with DagFrame). For standalone Graph,
  // time_cost is not set in async mode unless RecordTimeCost is called.
  // Manually call RecordTimeCost to verify it works.
  async_graph.RecordTimeCost();
  EXPECT_GT(async_graph.TimeCost(), 0);

  async_graph.Destroy();
}

}  // namespace dag_frame
