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

#include "example/node/example_node.h"
#include <string>
#include <vector>
#include <utility>

#include "example/graph/example_dag_frame.h"

namespace dag_frame {
namespace example {
ExampleNode::ExampleNode(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {
  // 获取 FlagA 属性，kExampleNodeAttrFlagA 由脚本自动生成
  Option().StringAttr(dag_tool::kExampleNodeAttrFlagA);
}
void ExampleNode::DoWork(dag_frame::NodeContext* context) const {
  {
    // 获取 InputA 输入 , dag_tool::HasExampleNodeInputA 由脚本自动生成
    CHECK(dag_tool::HasExampleNodeInputA(context));
    // 下面接口由脚本自动生成，等价于 int a = context->Input<int>(kDagExampleNodeInputA);
    [[maybe_unused]] int a = dag_tool::ExampleNodeInputA(context);
    [[maybe_unused]] int* m_a = dag_tool::MutableExampleNodeInputA(context);
  }

  {
    // 申请变量空间
    int* b = context->AllocateVar<int>("b");
    *b = 10;
    // 设置 OutputB 输出 , dag_tool::SetExampleNodeOutputB 由脚本自动生成
    dag_tool::SetExampleNodeOutputB(context, b);
    CHECK(dag_tool::HasExampleNodeOutputB(context));
  }

  // 获取图的输入参数，包含 request response closure
  // 下面三个接口由脚本自动生成
  [[maybe_unused]] auto& request = dag_tool::ExampleServiceInterfaceRequest(context);
  [[maybe_unused]] auto* response = dag_tool::ExampleServiceInterfaceResponse(context);
  [[maybe_unused]] auto* closure = dag_tool::ExampleServiceInterfaceClosure(context);

  // 获取节点的开始执行时间戳
  context->NodeStartTime();
  // 获取图的开始执行时间戳
  context->GraphStartTime();
}
}  // namespace example
}  // namespace dag_frame
