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

#include "core/op/dynamic_creater.h"
#include "core/op/op_base.h"

// Macro to register an operator class derived directly from OpBase.
// Usage: REGISTER_OP_BASE(MyOp)
#define REGISTER_OP_BASE(T)           \
  class T : public dag_frame::OpBase, \
            public dag_frame::DynamicCreater<dag_frame::OpBase, T>  // NOLINT

// Macro to register an operator class derived from a base operator class.
// Usage: REGISTER_OP(MyOp, BaseOp)
#define REGISTER_OP(T, BaseT) \
  class T : public BaseT, public dag_frame::DynamicCreater<dag_frame::OpBase, T>

namespace dag_frame {

// Creates an operator by name.
//
// Args:
//   op_name: The name of the operator to create.
//
// Returns:
//   Pointer to the created operator, or nullptr if not found.
inline OpBase* CreateOpByName(const std::string& op_name) {
  return ObjectFactory<OpBase>::Instance()->Create(op_name);
}

// Creates an operator of the specified base type by name.
//
// Args:
//   op_name: The name of the operator to create.
//
// Returns:
//   Pointer to the created operator, or nullptr if not found.
template <typename BaseT>
inline BaseT* CreateOpByName(const std::string& op_name) {
  return ObjectFactory<BaseT>::Instance()->Create(op_name);
}

// Creates an operator of the specified type using type information.
//
// Returns:
//   Pointer to the created operator, or nullptr if not found.
template <typename BaseT, typename T>
inline T* CreateOpByName() {
  char* demangle_name = abi::__cxa_demangle(typeid(T).name(), nullptr, nullptr, nullptr);  // NOLINT
  std::string type_name;
  if (nullptr != demangle_name) {
    type_name = demangle_name;
    free(demangle_name);
  }
  return static_cast<T*>(ObjectFactory<BaseT>::Instance()->Create(type_name));
}

}  // namespace dag_frame
