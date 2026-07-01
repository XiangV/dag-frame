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

#include "core/op/op_manager.h"
#include "core/node_context.h"

namespace dag_frame {
namespace example {
class OpBase : public dag_frame::OpBase {
 public:
  virtual bool DoWork(dag_frame::NodeContext* context);
};
REGISTER_OP(ExampleOp1, OpBase){public : ExampleOp1(){}};
REGISTER_OP(ExampleOp2, OpBase){public : ExampleOp2(){}};
REGISTER_OP(ExampleOp3, OpBase){public : ExampleOp3(){}};
REGISTER_OP(ExampleOp4, OpBase){public : ExampleOp4(){}};
REGISTER_OP(ExampleOp5, OpBase){public : ExampleOp5(){}};
REGISTER_OP(ExampleOp6, OpBase){public : ExampleOp6(){}};
REGISTER_OP(ExampleOp7, OpBase){public : ExampleOp7(){}};
REGISTER_OP(ExampleOp8, OpBase){public : ExampleOp8(){}};
REGISTER_OP(ExampleOp9, OpBase){public : ExampleOp9(){}};
REGISTER_OP(ExampleOp10, OpBase) {
 public:
  ExampleOp10() {}
  virtual bool DoWork(dag_frame::NodeContext * context);
};
REGISTER_OP(ExampleOp11, OpBase){public : ExampleOp11(){}};
REGISTER_OP(ExampleOp12, OpBase){public : ExampleOp12(){}};
REGISTER_OP(ExampleOp13, OpBase){public : ExampleOp13(){}};
REGISTER_OP(ExampleOp14, OpBase){public : ExampleOp14(){}};
REGISTER_OP(InitFailedOp, OpBase){
  public :
      InitFailedOp(){} bool Init([[maybe_unused]] dag_frame::NodeContext * context){return false;
}  // namespace example
};  // namespace dag_frame
REGISTER_OP(RegistrationRuleFailedOp, OpBase){
  public :
      RegistrationRuleFailedOp(){} bool RegistrationRule([[maybe_unused]] dag_frame::NodeContext *
                                                         context) const {return false;
}
}
;
REGISTER_OP(FailedOp, OpBase){
  public : FailedOp(){} virtual bool DoWork([[maybe_unused]] dag_frame::NodeContext *
                                            context){return false;
}
}
;
}  // namespace example
}  // namespace dag_frame
