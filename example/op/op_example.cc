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

#include "example/op/op_example.h"
#include <vector>

namespace dag_frame {
namespace example {
bool OpBase::DoWork(dag_frame::NodeContext* context) {
  auto* ops = context->MutableVar<std::string>("ops");
  if (ops == nullptr) {
    LOG(ERROR) << "Op DoWork, op: " << Name();
    return true;
  }
  if (!ops->empty())
    *ops += ",";
  *ops += Name().substr(std::string("dag_frame::example::").length());
  if (!context->HasVar("RankListTestVar")) {
    auto* test_string = context->NewVar<std::vector<std::string>>("test_string");  // NOLINT
    test_string->push_back("1");
    test_string->push_back("2");
    test_string->push_back("3");
    test_string->push_back("error");
    test_string->push_back("xxx");
    auto* test_var = context->NewVar<dag_frame::RankList>("RankListTestVar");
    for (auto&& s : *test_string) {
      test_var->push_back(&s);
    }
  }
  if (!context->HasVar("StdVectorTestVar")) {
    auto* test_string = context->NewVar<std::vector<std::string>>("test_vector_string");  // NOLINT
    test_string->push_back("4");
    test_string->push_back("5");
    test_string->push_back("6");
    test_string->push_back("error");
    test_string->push_back("xxx");
    auto* test_var = context->NewVar<std::vector<void*>>("StdVectorTestVar");  // NOLINT
    for (auto&& s : *test_string) {
      test_var->push_back(&s);
    }
  }
  return true;
};

bool ExampleOp10::DoWork(dag_frame::NodeContext* context) {
  auto* ops = context->MutableVar<std::string>("ops");
  if (ops != nullptr) {
    if (context->HasVar("TestVar")) {
      if (context->Var<std::string>("TestVar") == "error")
        return false;
      if (!ops->empty())
        *ops += ",";
      *ops += "For:";
      *ops += context->Var<std::string>("TestVar");
    }
  }
  return OpBase::DoWork(context);
};
}  // namespace example
}  // namespace dag_frame
