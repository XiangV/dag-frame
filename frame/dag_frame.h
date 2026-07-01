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

#include <atomic>
#include <string>
#include <vector>

#include "core/graph.h"
#include "tbb/concurrent_queue.h"
#include "util/thread_pool.h"

#include "frame/dag_component.h"
#include "frame/dag_frame_option.h"

namespace dag_frame {

// Monitor class for thread-safe DAG frame metrics collection.
// Encapsulates all counters and provides query interfaces.
class Monitor {
 public:
  Monitor() = default;

  // Counter increment/decrement operations.
  void AddRequest() { request_num_.fetch_add(1, std::memory_order_relaxed); }
  void AddOverloadRequest() { overload_request_num_.fetch_add(1, std::memory_order_relaxed); }
  void AddExecutingRequest() { executing_request_num_.fetch_add(1, std::memory_order_relaxed); }
  void DecExecutingRequest() { executing_request_num_.fetch_sub(1, std::memory_order_relaxed); }
  void AddFrameTotalTime(int64_t time) {
    frame_total_time_.fetch_add(time, std::memory_order_relaxed);
  }
  void AddFailedRequest() { failed_num_.fetch_add(1, std::memory_order_relaxed); }

  // Query interfaces for counter values.
  int64_t GetRequestNum() const { return request_num_.load(std::memory_order_relaxed); }
  int64_t GetOverloadRequestNum() const {
    return overload_request_num_.load(std::memory_order_relaxed);
  }
  int64_t GetFrameTotalTime() const { return frame_total_time_.load(std::memory_order_relaxed); }
  int64_t GetExecutingRequestNum() const {
    return executing_request_num_.load(std::memory_order_relaxed);
  }
  int64_t GetPendingTaskNum() const { return pending_task_num_.load(std::memory_order_relaxed); }
  int64_t GetFailedNum() const { return failed_num_.load(std::memory_order_relaxed); }

  // Sets the pending task number.
  void SetPendingTaskNum(int64_t num) { pending_task_num_.store(num, std::memory_order_relaxed); }

  // Resets all counters to zero.
  void Reset() {
    request_num_.store(0, std::memory_order_relaxed);
    overload_request_num_.store(0, std::memory_order_relaxed);
    frame_total_time_.store(0, std::memory_order_relaxed);
    executing_request_num_.store(0, std::memory_order_relaxed);
    pending_task_num_.store(0, std::memory_order_relaxed);
    failed_num_.store(0, std::memory_order_relaxed);
  }

 private:
  std::atomic<int64_t> request_num_{0};            // Total number of requests.
  std::atomic<int64_t> overload_request_num_{0};   // Number of overloaded requests.
  std::atomic<int64_t> frame_total_time_{0};       // Total frame execution time.
  std::atomic<int64_t> executing_request_num_{0};  // Number of executing requests.
  std::atomic<int64_t> pending_task_num_{0};       // Number of pending tasks.
  std::atomic<int64_t> failed_num_{0};             // Number of failed requests.
};

// Execution result codes for DAG frame operations.
enum class ExecuteCode {
  kSuccess = 0,         // Operation succeeded.
  kNoGraph = 1,         // No graph available in the pool.
  kOverLoad = 2,        // Frame is overloaded.
  kGetGraphFailed = 3,  // Failed to get graph from queue.
  kExecuteFailed = 4,   // Graph execution failed.
};

// Main DAG frame class for managing graph execution.
// This class handles graph pool management, thread pool execution, and component installation.
class DagFrame {
 public:
  DagFrame() = default;
  virtual ~DagFrame();

  // Builds the DAG frame with the given configuration options.
  // This initializes the graph pool, thread pool, and registers all nodes.
  //
  // Args:
  //   option: The DAG frame configuration options.
  void Build(const DagFrameOption& option);

  // Destroys the DAG frame and releases all resources.
  // This includes destroying the graph pool, thread pool, and clearing node registrations.
  void Destroy();

  // Distributes a graph from the pool for execution.
  // Returns kSuccess if a graph was successfully obtained, otherwise returns an error code.
  //
  // Args:
  //   graph: Output pointer to the distributed graph.
  //
  // Returns:
  //   ExecuteCode indicating the result of the distribution.
  int32_t DistributeGraph(Graph** graph);

  // Executes a graph at the specified index with the given arguments.
  // This method obtains a graph from the pool, executes it, and returns the result.
  //
  // Args:
  //   graph_index: The index of the sub-graph to execute.
  //   args: Arguments to forward to the graph execution.
  //
  // Returns:
  //   ExecuteCode indicating the result of the execution.
  template <typename... Targs>
  int32_t Execute(size_t graph_index, Targs&&... args) {
    Graph* graph = nullptr;
    int32_t ret = DistributeGraph(&graph);
    if (ret != static_cast<int32_t>(ExecuteCode::kSuccess))
      return ret;
    graph->ExecuteGraph(graph_index, std::forward<Targs>(args)...);
    return static_cast<int32_t>(ExecuteCode::kSuccess);
  }

  // Attempts to get a graph from the queue.
  //
  // Args:
  //   graph: Output pointer to the graph.
  //
  // Returns:
  //   True if a graph was successfully obtained, false otherwise.
  bool GetGraph(Graph** graph) { return graph_queue_.try_pop(*graph); }

  // Waits for all executing graphs to complete.
  // This method blocks until all graphs that were started via Execute() have finished.
  // It uses the monitor's executing request counter to determine completion.
  //
  // Args:
  //   timeout_ms: Maximum time to wait in milliseconds. Default is 300ms.
  //               If 0, waits indefinitely (legacy behavior).
  //
  // Returns:
  //   True if all graphs completed successfully, false if timeout occurred.
  bool Wait(uint32_t timeout_ms = 300);

 protected:
  // Installs components (exp_flags, exp_vars, tracker, logger, etc.) on the given graph.
  //
  // Args:
  //   graph: The graph to install components on.
  void InstallComponents(Graph* graph);

  // Destroys a graph. Can be overridden by subclasses for custom destruction logic.
  //
  // Args:
  //   graph: The graph to destroy.
  virtual void DestroyGraph(Graph* graph) { graph->Destroy(); }

  // Pre-execution callback called before graph execution.
  //
  // Args:
  //   graph: The graph about to be executed.
  void PreExecutor(Graph* graph);

  // Post-execution callback called after graph execution completes.
  //
  // Args:
  //   graph: The graph that was executed.
  //   time_start: The timestamp when execution started.
  void PostExecutor(Graph* graph, int64_t time_start);

 private:
  // Queue of available graphs for execution.
  ::tbb::concurrent_queue<Graph*> graph_queue_;

  // Pool of graphs for reuse.
  Graph* graph_pool_ = nullptr;

  // Thread pool for parallel graph execution.
  util::ThreadPool* dag_thread_pool_ = nullptr;

  // DAG frame configuration options.
  DagFrameOption option_;

  // Graph configuration options.
  GraphOption graph_option_;

  // Graph constructor function for creating graph instances.
  GraphConstructor* graph_constructor_ = nullptr;

  // Monitor for DAG frame metrics.
  Monitor monitor_;
};

}  // namespace dag_frame
