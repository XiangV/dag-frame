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

#include <mutex>
#include <set>
#include <string>

#include "core/graph.h"
#include "gtest/gtest.h"
#include "util/job_waiter.h"
#include "util/thread_pool.h"

namespace dag_frame {

// Test request structure for graph execution.
struct TestRequest {
  // Clears the request fields.
  void Clear() { time_start = 0; }

  // Request start timestamp.
  uint64_t time_start = 0;
};

// Test response structure for graph execution results.
struct TestResponse {
  // Clears the response fields.
  void Clear() {
    result.clear();
    thread_ids.clear();
    graph_context_result.clear();
  }

  // Mutex for thread-safe result access.
  std::mutex result_lock;

  // Execution result string.
  std::string result;

  // Set of thread IDs that executed nodes.
  std::set<std::thread::id> thread_ids;

  // Graph context result string.
  std::string graph_context_result;
};

// Base class for graph test fixtures.
// Provides common setup, teardown, and utility methods for graph tests.
class GraphTestBase : public testing::Test {
 public:
  GraphTestBase() : thread_pool_(100) {}

  virtual ~GraphTestBase() { thread_pool_.JoinAll(); }

  // Sets up the test fixture.
  // Clears request/response and calls Init() for custom initialization.
  virtual void SetUp() override {
    request_.Clear();
    response_.Clear();
    Init();
  }

  // Tears down the test fixture.
  // Calls Release() for custom cleanup.
  virtual void TearDown() override { Release(); }

  // Sets up the test case (called once per test suite).
  static void SetUpTestCase() {}

  // Tears down the test case (called once per test suite).
  static void TearDownTestCase() {}

  // Initializes the test fixture.
  // Override this method for custom initialization.
  virtual void Init() {}

  // Releases resources.
  // Override this method for custom cleanup.
  virtual void Release() {}

 protected:
  // Thread pool for parallel execution.
  util::ThreadPool thread_pool_;

  // Job waiter for synchronizing asynchronous operations.
  util::FastJobWaiter job_waiter_;

  // Test request.
  TestRequest request_;

  // Test response.
  TestResponse response_;

  // Pointer to the graph under test.
  Graph* graph_ = nullptr;
};

}  // namespace dag_frame
