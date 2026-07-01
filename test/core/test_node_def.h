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

#pragma once

#include <string>

#include "test/core/common_test.h"
#include "core/node.h"
#include "gtest/gtest.h"
#include "util/timestamp.h"

namespace dag_frame {

// Sleep time in microseconds for simulating work in test nodes.
static const int32_t kSleepTimeUs = 20000;

// Common work function for test nodes.
// Performs logging and updates the response with execution information.
//
// Args:
//   name: The name of the node.
//   context: The node execution context.
inline void CommonWork(const std::string& name, NodeContext* context) {
  LOG(ERROR) << "name: " << name << " thread_id = " << std::this_thread::get_id();
  usleep(kSleepTimeUs);
  auto& request = context->GraphContextField<TestRequest>(0);
  auto* response = context->MutableGraphContextField<TestResponse>(1);
  response->result_lock.lock();
  response->result.append(name);
  response->thread_ids.insert(std::this_thread::get_id());
  response->result_lock.unlock();
  LOG(ERROR) << name << " time cost = " << util::GetTimestamp() - context->NodeStartTime();
}

// Test node A for basic functionality testing.
class ANode : public Node {
 public:
  explicit ANode(const NodeConstruction& option) : Node(option) {
    EXPECT_EQ(true, Option().BoolAttr(0));
    EXPECT_EQ(true, Option().BoolAttr("type"));
  }

  // Executes the node's main work.
  //
  // Args:
  //   context: The node execution context.
  virtual void DoWork(NodeContext* context) const override { CommonWork(Name(), context); }
};

// End node for testing.
// Triggers closure completion if graph context field is configured.
class EndNode : public Node {
 public:
  explicit EndNode(const NodeConstruction& option) : Node(option) {
    EXPECT_EQ(8, Option().IntAttr(0));
    EXPECT_EQ(8, Option().IntAttr("type"));
  }

  // Executes the node's main work.
  //
  // Args:
  //   context: The node execution context.
  virtual void DoWork(NodeContext* context) const override {
    CommonWork(Name(), context);
    if (context->HasGraphContextField(2)) {
      auto* cb = context->MutableGraphContextField<Callback>(2);
      if (cb && *cb) (*cb)();
    }
  }
};

// Async callback function for asynchronous node execution.
//
// Args:
//   name: The name of the node.
//   context: The node execution context.
//   done: Callback to execute when async work completes.
inline void AsyncFunc(const std::string& name, NodeContext* context, Callback done) {
  CommonWork(name, context);
  int* a = context->AllocateVar<int>("a");
  *a = 10;
  context->SetOutput(0, a);
  LOG(ERROR) << "Async name: " << name << " = " << std::this_thread::get_id();
  done();
}

// Async process node for testing asynchronous execution.
class AsyncProcessNode : public AsyncNode {
 public:
  explicit AsyncProcessNode(const NodeConstruction& option) : AsyncNode(option) {
    EXPECT_GT(Option().DoubleAttr(0), 1.19);
    EXPECT_LT(Option().DoubleAttr(0), 1.21);
    EXPECT_GT(Option().DoubleAttr("type"), 1.19);
    EXPECT_LT(Option().DoubleAttr("type"), 1.21);
  }

  virtual ~AsyncProcessNode() = default;

  // Executes asynchronous work.
  //
  // Args:
  //   context: The node execution context.
  //   done: Callback to execute when async work completes.
  virtual void AsyncDoWork(NodeContext* context, Callback done) const override {
    SubmitTask([name = Name(), context, done = std::move(done)]() mutable {
      AsyncFunc(name, context, std::move(done));
    });
  }
};

// Node F for testing input aggregation.
class FNode : public Node {
 public:
  explicit FNode(const NodeConstruction& option) : Node(option) {
    EXPECT_EQ("hello", Option().StringAttr(0));
    EXPECT_EQ("hello", Option().StringAttr("type"));
  }

  // Executes the node's main work.
  //
  // Args:
  //   context: The node execution context.
  virtual void DoWork(NodeContext* context) const override {
    int a = context->Input<int>(0);
    int b = context->Input<int>(1);
    EXPECT_EQ(10, a);
    EXPECT_EQ(10, b);
    CommonWork(Name(), context);
    if (context->HasGraphContextField(2)) {
      auto* cb = context->MutableGraphContextField<Callback>(2);
      if (cb && *cb) (*cb)();
    }
  }
};

// Partition node for testing partitioned execution.
// Inherits from PartitionNode to verify PartitionNode logic.
class PartitionTestNode : public PartitionNode {
 public:
  explicit PartitionTestNode(const NodeConstruction& option) : PartitionNode(option) {
    SetPartitionNum(3);
  }

  // Executes work for a specific partition.
  //
  // Args:
  //   context: The node execution context.
  //   partition_index: The index of the partition to execute.
  virtual void PartitionDoWork(NodeContext* context, int32_t partition_index) const override {
    // Get input from previous node
    if (context->HasInput(0)) {
      int input_value = context->Input<int>(0);
      (void)input_value;  // Use input to avoid unused warning
    }

    CommonWork(Name() + "_p" + std::to_string(partition_index), context);

    // Set output for next node
    int* output = context->AllocateVar<int>("output");
    *output = partition_index;
    context->SetOutput(0, output);
  }

  // Pre-work initialization.
  //
  // Args:
  //   context: The node execution context.
  virtual void CustomPreWork(NodeContext* context) const override {
    // Initialize if needed
  }

  // Post-work verification.
  //
  // Args:
  //   context: The node execution context.
  virtual void CustomPostWork(NodeContext* context) const override {
    // Verification if needed
  }
};

}  // namespace dag_frame
