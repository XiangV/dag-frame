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

#include "core/op/op_base.h"
#include "core/op/op_manager.h"
#include "core/op/dynamic_creater.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Test operator for basic functionality testing.
class TestOp : public OpBase {
 public:
  TestOp() : OpBase() {
    op_name_ = "TestOp";
    debug_level_ = 1;
    op_type_ = 1;
  }

  bool DoWork(NodeContext* context) override { return true; }
};

// Failing operator for error handling testing.
class FailingOp : public OpBase {
 public:
  FailingOp() : OpBase() {
    op_name_ = "FailingOp";
    debug_level_ = 1;
    op_type_ = 2;
  }

  bool DoWork(NodeContext* context) override { return false; }
};

// Tests OpBase basic properties.
TEST(OpBaseTest, BasicProperties) {
  TestOp op;

  EXPECT_EQ("TestOp", op.Name());
  EXPECT_EQ(1, op.DebugLevel());
  EXPECT_EQ(1, op.OpType());
  EXPECT_EQ(0, op.Counter());
  EXPECT_EQ(0, op.FailedCounter());
  EXPECT_EQ(0, op.TimeCost());
}

// Tests OpBase initialization.
TEST(OpBaseTest, Init) {
  TestOp op;
  NodeContext* context = nullptr;

  // Default implementation returns true.
  EXPECT_TRUE(op.Init(context));
}

// Tests OpBase registration rule.
TEST(OpBaseTest, RegistrationRule) {
  TestOp op;
  NodeContext* context = nullptr;

  // Default implementation returns true.
  EXPECT_TRUE(op.RegistrationRule(context));
}

// Tests OpBase execution with success.
TEST(OpBaseTest, DoWorkSuccess) {
  TestOp op;
  NodeContext* context = nullptr;

  // Direct DoWork call.
  EXPECT_TRUE(op.DoWork(context));

  // Framework entry point.
  // Note: do_work is private, tested indirectly through public interface.
}

// Tests OpBase execution with failure.
TEST(OpBaseTest, DoWorkFailure) {
  FailingOp op;
  NodeContext* context = nullptr;

  EXPECT_FALSE(op.DoWork(context));
}

// Tests operator registration and creation.
TEST(OpManagerTest, RegisterAndCreate) {
  // Note: REGISTER_OP_BASE should be used at global scope, not inside functions.
  // This test verifies the CreateOpByName function works.
  OpBase* op = CreateOpByName("NonExistentOp");
  EXPECT_EQ(nullptr, op);
}

}  // namespace dag_frame
