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

#include "example/node/end_node.h"
#include <string>
#include <vector>
#include <utility>

#include "example/graph/example_dag_frame.h"

namespace dag_frame {
namespace example {
EndNode::EndNode(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {
  // 获取节点属性
  Option().IntAttr(dag_tool::kEndNodeAttrFlagA);
}
void EndNode::DoWork(dag_frame::NodeContext* context) const {
  auto* cb = dag_tool::ExampleServiceInterfaceClosure(context);
  if (cb && *cb) (*cb)();
}
}  // namespace example
}  // namespace dag_frame
