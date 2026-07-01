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

#include "frame/dag_frame.h"

#include <chrono>
#include <thread>

#include "util/timestamp.h"

namespace dag_frame {

void PreNodeDoWork(NodeContext* context) {
  // Get the tracker from the graph component and call PreDoWork.
  if (context->template GetGraphData<DagComponent>()->GetBaseTracker()) {
    context->template GetGraphData<DagComponent>()->GetBaseTracker()->PreDoWork(context);
  }
}

void PostNodeDoWork(NodeContext* context) {
  // Get the tracker from the graph component and call PostDoWork.
  if (context->template GetGraphData<DagComponent>()->GetBaseTracker()) {
    context->template GetGraphData<DagComponent>()->GetBaseTracker()->PostDoWork(context);
  }
}

// ============================================================================
// DagFrame Implementation
// ============================================================================

DagFrame::~DagFrame() {
  Destroy();
}

void DagFrame::Destroy() {
  VLOG(1) << "start DagFrame::Destroy";

  // Destroy the thread pool and wait for all tasks to complete.
  if (dag_thread_pool_) {
    dag_thread_pool_->JoinAll();
    delete dag_thread_pool_;
    dag_thread_pool_ = nullptr;
  }

  // Destroy all graphs in the pool.
  if (graph_pool_) {
    for (size_t i = 0; i < option_.graph_num_; ++i) {
      DestroyGraph(graph_pool_ + i);
    }
    delete[] graph_pool_;
    graph_pool_ = nullptr;
  }

  // Destroy the graph constructor.
  if (graph_constructor_) {
    delete graph_constructor_;
    graph_constructor_ = nullptr;
  }

  // Clear all registered nodes.
  NodeRegister::GetInstance().ClearNodes();
  VLOG(1) << "finish DagFrame::Destroy";
}

void DagFrame::Build(const DagFrameOption& option) {
  option_ = option;
  // Validate configuration.
  CHECK_GT(option_.graph_num_, 0);
  CHECK_GT(option_.thread_num_, 0);

  // Create the graph pool with the specified number of graphs.
  graph_pool_ = new Graph[option_.graph_num_];
  dag_thread_pool_ = new util::ThreadPool(option_.thread_num_);

  // Create all registered nodes in the thread pool.
  NodeRegister::GetInstance().CreateNodes(dag_thread_pool_);

  // Create the graph constructor and build the graph configuration.
  graph_constructor_ = static_cast<GraphConstructor*>(option_.graph_constructor_());
  graph_option_.nodes_ = &NodeRegister::GetInstance().GetNodes();
  graph_option_.thread_pool_ = dag_thread_pool_;
  graph_option_.async_execute_graph_ = true;
  graph_constructor_->Build(&graph_option_);

  // Initialize each graph in the pool and add it to the queue.
  for (size_t i = 0; i < option_.graph_num_; ++i) {
    Graph* graph = graph_pool_ + i;
    CHECK(graph->Build(graph_option_));
    // Create graph data component and install additional components.
    graph->template CreateGraphData<DagComponent>();
    InstallComponents(graph);
    // Add graph to the queue for execution.
    graph_queue_.push(graph);
  }
}

int32_t DagFrame::DistributeGraph(Graph** graph) {
  int64_t start_time = util::GetTimestamp();

  // Record incoming request.
  monitor_.AddRequest();

  // Attempt to pop a graph from the queue (atomic, no TOCTOU).
  if (!graph_queue_.try_pop(*graph)) {
    monitor_.AddOverloadRequest();
    return static_cast<int32_t>(ExecuteCode::kNoGraph);
  }

  // Set up pre and post execution callbacks.
  Graph* g = *graph;
  (*graph)->SetPreExecutor([this, g]() { PreExecutor(g); });
  (*graph)->SetPostExecutor([this, g, start_time]() { PostExecutor(g, start_time); });

  monitor_.AddExecutingRequest();
  return static_cast<int32_t>(ExecuteCode::kSuccess);
}

void DagFrame::InstallComponents(Graph* graph) {
  // Install experiment flags component if enabled.
  if (option_.enable_exp_flags_) {
    graph->template CreateGraphData<DagComponent>()->InstallExpFlags(
        option_.exp_flags_constructor_);
  }

  // Install experiment variables component if enabled.
  if (option_.enable_var_flags_) {
    graph->template CreateGraphData<DagComponent>()->InstallExpVars(option_.exp_vars_constructor_);
  }

  // Install tracker component if enabled.
  if (option_.enable_tracker_) {
    graph->template CreateGraphData<DagComponent>()->InstallTracker(option_.tracker_constructor_);
  }

  // Install logger component if enabled.
  // Registers all nodes to the logger in order.
  if (option_.enable_logger_) {
    graph->template GetGraphData<DagComponent>()->InstallLogger();
    Logger* logger = graph->template GetGraphData<DagComponent>()->GetLogger();
    if (logger) {
      for (auto&& it : *graph_option_.nodes_) {
        logger->RegisterLog(it.first);
      }
    }
  }

  // Install proto logger component if enabled.
  if (option_.enable_proto_logger_) {
    graph->template GetGraphData<DagComponent>()->InstallProtoLogger(
        option_.proto_logger_constructor_, option_.proto_logger_option_);
  }

  // Set up pre and post work callbacks for all nodes.
  graph->SetNodeCustomerInterface(PreNodeDoWork, PostNodeDoWork);
}

void DagFrame::PreExecutor([[maybe_unused]] Graph* graph) {}

void DagFrame::PostExecutor([[maybe_unused]] Graph* graph, [[maybe_unused]] int64_t time_start) {
  // Record graph execution time for async mode.
  // In sync mode, time_cost_ is already set in ExecuteGraph().
  if (graph->IsAsyncExecute()) {
    graph->RecordTimeCost();
  }

  // Print proto logger output if enabled.
  if (option_.enable_proto_logger_) {
    graph->template GetGraphData<DagComponent>()->GetProtoLogger()->Print();
  }

  // Print debug information about the graph execution.
  graph->PrintDebugInfo();

  // Clear graph data and reset for reuse.
  if (graph->template GetGraphData<DagComponent>()) {
    graph->template GetGraphData<DagComponent>()->Clear();
  }
  graph->Clear();

  // Return the graph to the queue for reuse.
  graph_queue_.push(graph);

  // Update monitoring metrics.
  monitor_.DecExecutingRequest();
  monitor_.AddFrameTotalTime(util::GetTimestamp() - time_start);
}

bool DagFrame::Wait(uint32_t timeout_ms) {
  auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
  while (monitor_.GetExecutingRequestNum() > 0) {
    if (std::chrono::steady_clock::now() >= deadline) {
      return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return true;
}

}  // namespace dag_frame
