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

#include "example/node/f_node.h"
#include <string>
#include <vector>
#include <utility>

#include "example/graph/example_dag_frame.h"

namespace dag_frame {
namespace example {
FNode::FNode(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {
  Option().StringAttr(dag_tool::kFNodeAttrFlagA);
}
void FNode::DoWork(dag_frame::NodeContext* context) const {
  // 获取输入
  CHECK(context->HasInput(dag_tool::kFNodeInputA));
  CHECK(dag_tool::HasFNodeInputA(context));
  CHECK(dag_tool::HasFNodeInputB(context));
  [[maybe_unused]] int a = dag_tool::FNodeInputA(context);
  [[maybe_unused]] int b = dag_tool::FNodeInputB(context);
  [[maybe_unused]] int a2 = dag_tool::FNodeInputAWithDefault(context, 10);

  GET_EXP_VARS(context).GetVarValue("100", "a");
  (void)GET_EXP_VAR(context, a);
  (void)GET_EXP_VAR(context, b);
  (void)GET_EXP_VAR(context, a1);
  (void)GET_EXP_VAR(context, b1);
  std::string proto_log;
  DAG_GET_PROTO_LOG(context, &proto_log);

  CHECK(dag_tool::HasExampleServiceInterfaceClosure(context));
  auto* cb = dag_tool::ExampleServiceInterfaceClosure(context);
  if (cb && *cb) (*cb)();
}
}  // namespace example
}  // namespace dag_frame
