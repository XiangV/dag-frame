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

#include "example/node/a_node.h"
#include <string>
#include <vector>
#include <utility>

#include "example/graph/example_dag_frame.h"

namespace dag_frame {
namespace example {
ANode::ANode(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {
  Option().BoolAttr(dag_tool::kANodeAttrFlagA);
}
void ANode::DoWork(dag_frame::NodeContext* context) const {
  // 修改 exp_vars
  // 方法一：单个设置
  std::vector<std::pair<std::string, std::string>> flag_values;  // NOLINT
  SET_EXP_VAR(context, 100, "a", "100");
  SET_EXP_VAR(context, 100, "b", "test");
  SET_EXP_VAR(context, 101, "a", "true");
  SET_EXP_VAR(context, 101, "b", "1.0");
  SET_EXP_VAR_BY_LOCAL_KEYS(context, flag_values);

  // 写日志
  DAG_PROTO_LOGGER(context, ::dag::ExampleLog).set_num(1);
  DAG_PROTO_LOGGER(context, ::dag::ExampleLog).set_time(10.3333);
  DAG_PROTO_LOGGER(context, ::dag::ExampleLog).set_info("abcd");
  DAG_PROTO_LOGGER(context, ::dag::ExampleLog).set_flag(true);

  // 写 trace 日志
  DAG_TRACKER(context).info_.emplace(Name(), "trace");

  // 申请变量空间
  int* a = context->AllocateVar<int>("a");
  *a = 10;
  dag_tool::SetANodeOutputA(context, a);
  CHECK(dag_tool::HasANodeOutputA(context));
  context->SetUniqueId("1");
  context->EnableDebug();
}
}  // namespace example
}  // namespace dag_frame
