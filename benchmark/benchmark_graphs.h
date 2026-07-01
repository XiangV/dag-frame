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

#include "frame/dag_frame.h"

namespace dag_frame {
namespace benchmark {

// Binary Tree: bench_start -> bench_end (2 nodes, minimal overhead)
class BinaryTreeGraph : public dag_frame::GraphConstructor {
 public:
  ~BinaryTreeGraph() override = default;
  void Build(dag_frame::GraphOption* option) const override {
    option->AddStartNode(0, "bench_start");
    option->AddEdge(0, "bench_start", 0, "bench_end", 0);
  }
};

// Linear Chain: bench_n0 -> bench_n1 -> ... -> bench_n{N-2} -> bench_end
// Set chain length via LinearChainGraph::GetChainLength() before Build.
class LinearChainGraph : public dag_frame::GraphConstructor {
 public:
  ~LinearChainGraph() override = default;

  void Build(dag_frame::GraphOption* option) const override {
    int len = GetChainLength();
    option->AddStartNode(0, "bench_n0");
    for (int i = 0; i < len - 2; ++i) {
      std::string src = "bench_n" + std::to_string(i);
      std::string dst = "bench_n" + std::to_string(i + 1);
      option->AddEdge(0, src, 0, dst, 0);
    }
    std::string last = "bench_n" + std::to_string(len - 2);
    option->AddEdge(0, last, 0, "bench_end", 0);
  }

  static int& GetChainLength() {
    static int length = 10;
    return length;
  }
};

// Fan-out/Fan-in: bench_start -> bench_n{0..N-1} -> bench_end
// Set fan width via FanOutFanInGraph::GetFanWidth() before Build.
class FanOutFanInGraph : public dag_frame::GraphConstructor {
 public:
  ~FanOutFanInGraph() override = default;

  void Build(dag_frame::GraphOption* option) const override {
    int width = GetFanWidth();
    option->AddStartNode(0, "bench_start");
    for (int i = 0; i < width; ++i) {
      std::string mid = "bench_n" + std::to_string(i);
      option->AddEdge(0, "bench_start", 0, mid, 0);
      option->AddEdge(0, mid, 0, "bench_end", i);
    }
  }

  static int& GetFanWidth() {
    static int width = 10;
    return width;
  }
};

}  // namespace benchmark
}  // namespace dag_frame
