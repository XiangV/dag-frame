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

#include "example/node/example_async_node.h"
#include <string>
#include <vector>
#include <utility>

#include "example/graph/example_dag_frame.h"

namespace dag_frame {
namespace example {
void AsyncFunc([[maybe_unused]] const std::string name, dag_frame::NodeContext* context,
               Callback done) {
  int* a = context->AllocateVar<int>("a");
  *a = 10;
  dag_tool::SetExampleAsyncNodeOutputB(context, a);
  CHECK(dag_tool::HasExampleAsyncNodeOutputB(context));
  *dag_tool::MutableExampleAsyncNodeOutputB(context) = 10;
  done();
}
ExampleAsyncNode::ExampleAsyncNode(const dag_frame::NodeConstruction& option)
    : dag_frame::AsyncNode(option) {
  Option().DoubleAttr(dag_tool::kExampleAsyncNodeAttrFlagA);
}
void ExampleAsyncNode::AsyncDoWork(dag_frame::NodeContext* context, Callback done) const {
  std::string name = Name();
  SubmitTask([name, context, done = std::move(done)]() mutable {
    AsyncFunc(name, context, std::move(done));
  });
}
}  // namespace example
}  // namespace dag_frame
