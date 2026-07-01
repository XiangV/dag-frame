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

#include "gtest/gtest.h"
#include "gflags/gflags.h"
#include "tbb/concurrent_unordered_map.h"
#include "tbb/concurrent_queue.h"
#include "glog/logging.h"
#include "core/op/op_manager.h"
#include "example/op/op_example.h"

#define private public
#define protected public
#include "example/graph/example_dag_test.h"
#undef private
#undef protected

namespace dag_frame {
DECLARE_string(dag_schema_config_file);
}  // namespace dag_frame

namespace dag_frame {
namespace example {
class ExampleNodeTest : public ExampleDagFrameTest {
 public:
  static void SetUpTestCase() {
    dag_frame::FLAGS_dag_schema_config_file = EXAMPLE_DAG_SCHEMA_PATH;
    // Initialize Google Logging before DagFrame
    google::InitGoogleLogging("example_dag_frame_test");
    // Force linking of all example ops by referencing them
    ForceLinkExampleOps();
    // Initialize the DagFrame singleton in SetUpTestCase
    static ExampleDagFrame inst;
    (void)inst;  // Suppress unused variable warning
  }
  static void TearDownTestCase() {
    // dag_frame::FLAGS_dag_schema_config_file;
  }
  virtual void SetUp() override { MockDagFrame(); }
  virtual void TearDown() override {
    // Clear the graph state to release all NodeContext resources
    // This prevents memory management issues from state sharing between tests
    if (graph_) {
      graph_->Clear();
    }
  }

 private:
  // Force linking of all example ops to ensure they are registered
  static void ForceLinkExampleOps() {
    // These references ensure the static registration happens
    (void)sizeof(dag_frame::example::ExampleOp1);
    (void)sizeof(dag_frame::example::ExampleOp2);
    (void)sizeof(dag_frame::example::ExampleOp3);
    (void)sizeof(dag_frame::example::ExampleOp4);
    (void)sizeof(dag_frame::example::ExampleOp5);
    (void)sizeof(dag_frame::example::ExampleOp6);
    (void)sizeof(dag_frame::example::ExampleOp7);
    (void)sizeof(dag_frame::example::ExampleOp8);
    (void)sizeof(dag_frame::example::ExampleOp9);
    (void)sizeof(dag_frame::example::ExampleOp10);
    (void)sizeof(dag_frame::example::ExampleOp11);
    (void)sizeof(dag_frame::example::ExampleOp12);
    (void)sizeof(dag_frame::example::ExampleOp13);
    (void)sizeof(dag_frame::example::ExampleOp14);
    (void)sizeof(dag_frame::example::InitFailedOp);
    (void)sizeof(dag_frame::example::RegistrationRuleFailedOp);
    (void)sizeof(dag_frame::example::FailedOp);
  }
};
TEST_F(ExampleNodeTest, OpTest) {
  // Test creating Op via CreateOpByName (not managed by NodeContext)
  auto* example_op1 = dag_frame::CreateOpByName("dag_frame::example::ExampleOp1");
  EXPECT_NE(nullptr, example_op1);
  EXPECT_EQ(true, example_op1->Init(op_a_context_));
  EXPECT_EQ(true, example_op1->DoWork(op_a_context_));
  // delete example_op1;  // Safe to delete as it's not managed by NodeContext

  // Test creating Op via NodeContext::CreateOp (managed by NodeContext)
  example_op1 = op_a_context_->CreateOp("dag_frame::example::ExampleOp1");
  EXPECT_NE(nullptr, example_op1);
  EXPECT_EQ(true, example_op1->Init(op_a_context_));
  EXPECT_EQ(true, example_op1->DoWork(op_a_context_));
  // Don't delete example_op1 here - it's managed by NodeContext

  EXPECT_EQ(nullptr, op_a_context_->CreateOp("dag_frame::example::InitFailedOp"));
  EXPECT_EQ(nullptr, op_a_context_->CreateOp("dag_frame::example::RegistrationRuleFailedOp"));
}

TEST_F(ExampleNodeTest, NodeTest) {
  EXPECT_NE(nullptr, op_a_node_);
  EXPECT_NE(nullptr, op_a_context_);
  op_a_context_->AllocateVar<std::string>("ops");
  op_a_context_->SetConditionValue("EXP_VAR_258_enable_exp", true);
  op_a_context_->SetConditionValue("EXP_VAR_258_int_exp", "1");
  op_a_context_->SetConditionValue("platform", 1);
  op_a_context_->SetConditionValue("bucket_id", 1);
  op_a_context_->SetConditionValue("slot_id", 52);
  op_a_context_->SetConditionValue("loop_time_cut_test", false);
  EXPECT_EQ(true, op_a_node_->Option().HasOp());
  auto& node_schema = op_a_node_->Option().GetNodeSchema();
  EXPECT_EQ("op_a", node_schema.node_name());
}

TEST_F(ExampleNodeTest, NodeLoopTimeCutTest) {
  op_a_context_->AllocateVar<std::string>("ops");
  op_a_context_->SetConditionValue("loop_time_cut_test", true);
  op_a_context_->SetLoopTimeCut("RankListTestVar", 1);
  op_a_context_->SetLoopTimeCut("StdVectorTestVar", 1);
  op_a_node_->DoWork(op_a_context_);
  LOG(ERROR) << "ops list: \n" << op_a_context_->Var<std::string>("ops");
  EXPECT_EQ(true, op_a_context_->IsLoopTimeCut("RankListTestVar"));
  EXPECT_EQ(true, op_a_context_->IsLoopTimeCut("StdVectorTestVar"));
  usleep(100);
}
}  // namespace example
}  // namespace dag_frame
