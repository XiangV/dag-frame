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

#include "core/node.h"

namespace dag_frame {
namespace benchmark {

// No-op start node: empty DoWork, used as graph entry point.
class BenchmarkStartNode : public dag_frame::Node {
 public:
  explicit BenchmarkStartNode(const dag_frame::NodeConstruction& option)
      : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

// End node: retrieves Callback from GraphContext field 0 and invokes it.
class BenchmarkEndNode : public dag_frame::Node {
 public:
  explicit BenchmarkEndNode(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override;
};

// No-op passthrough node: empty DoWork, used as intermediate node.
class BenchmarkPassthroughNode : public dag_frame::Node {
 public:
  explicit BenchmarkPassthroughNode(const dag_frame::NodeConstruction& option)
      : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

}  // namespace benchmark
}  // namespace dag_frame
