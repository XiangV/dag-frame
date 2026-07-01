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

#include "example/component/exp_vars_example.h"

namespace dag_frame {
namespace example {
EXP_VARS_DEFINE_BEGIN
// 格式： 本地变量名 , 实验 id , bts 变量名 ,  默认值 ,  注释
DEFINE_INT_EXP_VAR(a, 100, a, 0, "description");
DEFINE_STRING_EXP_VAR(b, 100, b, "", "description");
DEFINE_BOOL_EXP_VAR(a1, 101, a, false, "description");
DEFINE_DOUBLE_EXP_VAR(b1, 101, b, 0, "description");
EXP_VARS_DEFINE_END
}  // namespace example
}  // namespace dag_frame
