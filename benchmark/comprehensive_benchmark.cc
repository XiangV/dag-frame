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

#include "gflags/gflags.h"
#include "glog/logging.h"
#include "gtest/gtest.h"

#include "benchmark/benchmark_graphs.h"
#include "benchmark/benchmark_runner.h"

DEFINE_int32(benchmark_rounds, 1000, "Number of benchmark rounds");
DEFINE_int32(warmup_rounds, 100, "Number of warmup rounds");
DEFINE_int32(thread_num, 1, "Thread pool size");
DEFINE_int32(graph_num, 4, "Graph pool size");
DEFINE_int32(chain_length, 10, "Linear chain node count");
DEFINE_int32(fan_width, 10, "Fan-out width");

namespace dag_frame {
namespace benchmark {

// Helper: build a DagFrame with given GraphConstructor and run benchmark.
template <typename GraphType>
static void RunTopologyBenchmark(const std::string& name) {
  dag_frame::DagFrame frame;
  dag_frame::DagFrameOption option;
  option.graph_num_ = FLAGS_graph_num;
  option.thread_num_ = FLAGS_thread_num;
  option.InstallGraphConstructor<GraphType>();
  frame.Build(option);

  auto stats = RunBenchmark(&frame, FLAGS_warmup_rounds, FLAGS_benchmark_rounds);
  PrintResults(name, stats);

  frame.Destroy();
}

TEST(ComprehensiveBenchmark, BinaryTree) {
  RunTopologyBenchmark<BinaryTreeGraph>("BinaryTree");
}

TEST(ComprehensiveBenchmark, LinearChain) {
  LinearChainGraph::GetChainLength() = FLAGS_chain_length;
  RunTopologyBenchmark<LinearChainGraph>(
      "LinearChain (length=" + std::to_string(FLAGS_chain_length) + ")");
}

TEST(ComprehensiveBenchmark, FanOutFanIn) {
  FanOutFanInGraph::GetFanWidth() = FLAGS_fan_width;
  RunTopologyBenchmark<FanOutFanInGraph>("FanOutFanIn (width=" + std::to_string(FLAGS_fan_width) +
                                         ")");
}

}  // namespace benchmark
}  // namespace dag_frame

int main(int argc, char* argv[]) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  google::InitGoogleLogging(argv[0]);
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
