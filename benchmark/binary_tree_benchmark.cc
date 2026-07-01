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

#include <cstdio>

#include "gflags/gflags.h"
#include "glog/logging.h"

#include "benchmark/benchmark_graphs.h"
#include "benchmark/benchmark_runner.h"

DEFINE_int32(benchmark_rounds, 1000, "Number of benchmark rounds");
DEFINE_int32(warmup_rounds, 100, "Number of warmup rounds");
DEFINE_int32(thread_num, 1, "Thread pool size");
DEFINE_int32(graph_num, 4, "Graph pool size");

int main(int argc, char* argv[]) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  google::InitGoogleLogging(argv[0]);

  printf("Binary Tree DAG Benchmark\n");
  printf("Config: threads=%d, graph_pool=%d, rounds=%d, warmup=%d\n", FLAGS_thread_num,
         FLAGS_graph_num, FLAGS_benchmark_rounds, FLAGS_warmup_rounds);

  // Build DagFrame with BinaryTreeGraph
  dag_frame::DagFrame frame;
  dag_frame::DagFrameOption option;
  option.graph_num_ = FLAGS_graph_num;
  option.thread_num_ = FLAGS_thread_num;
  option.InstallGraphConstructor<dag_frame::benchmark::BinaryTreeGraph>();
  frame.Build(option);

  // Run benchmark
  auto stats =
      dag_frame::benchmark::RunBenchmark(&frame, FLAGS_warmup_rounds, FLAGS_benchmark_rounds);

  dag_frame::benchmark::PrintResults("BinaryTree", stats);

  frame.Destroy();
  return 0;
}
