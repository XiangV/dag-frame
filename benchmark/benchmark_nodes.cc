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

#include "benchmark/benchmark_nodes.h"

#include "core/node_context.h"

namespace dag_frame {
namespace benchmark {

void BenchmarkEndNode::DoWork(dag_frame::NodeContext* context) const {
  if (context->HasGraphContextField(0)) {
    auto* done = context->MutableGraphContextField<Callback>(0);
    if (done && *done) {
      (*done)();
    }
  }
}

}  // namespace benchmark
}  // namespace dag_frame

// ========== Node Registration ==========
// All REGISTER_NODE calls must be at global scope.

using dag_frame::benchmark::BenchmarkEndNode;
using dag_frame::benchmark::BenchmarkPassthroughNode;
using dag_frame::benchmark::BenchmarkStartNode;

// Start node: 1 output
REGISTER_NODE(BenchmarkStartNode, bench_start).Output("out", "int");

// End node: 32 optional inputs (supports up to fan-out width of 32)
REGISTER_NODE(BenchmarkEndNode, bench_end)
    .Input("in0", "int", false)
    .Input("in1", "int", false)
    .Input("in2", "int", false)
    .Input("in3", "int", false)
    .Input("in4", "int", false)
    .Input("in5", "int", false)
    .Input("in6", "int", false)
    .Input("in7", "int", false)
    .Input("in8", "int", false)
    .Input("in9", "int", false)
    .Input("in10", "int", false)
    .Input("in11", "int", false)
    .Input("in12", "int", false)
    .Input("in13", "int", false)
    .Input("in14", "int", false)
    .Input("in15", "int", false)
    .Input("in16", "int", false)
    .Input("in17", "int", false)
    .Input("in18", "int", false)
    .Input("in19", "int", false)
    .Input("in20", "int", false)
    .Input("in21", "int", false)
    .Input("in22", "int", false)
    .Input("in23", "int", false)
    .Input("in24", "int", false)
    .Input("in25", "int", false)
    .Input("in26", "int", false)
    .Input("in27", "int", false)
    .Input("in28", "int", false)
    .Input("in29", "int", false)
    .Input("in30", "int", false)
    .Input("in31", "int", false);

// Pre-register 32 passthrough nodes: 1 input, 1 output each.
REGISTER_NODE(BenchmarkPassthroughNode, bench_n0).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n1).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n2).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n3).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n4).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n5).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n6).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n7).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n8).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n9).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n10).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n11).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n12).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n13).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n14).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n15).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n16).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n17).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n18).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n19).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n20).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n21).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n22).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n23).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n24).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n25).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n26).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n27).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n28).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n29).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n30).Input("in", "int", false).Output("out", "int");
REGISTER_NODE(BenchmarkPassthroughNode, bench_n31).Input("in", "int", false).Output("out", "int");
