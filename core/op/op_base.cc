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

#include "core/op/op_base.h"

#include "util/timestamp.h"

namespace dag_frame {

OpBase::OpBase() {}

OpBase::~OpBase() {}

bool OpBase::do_work(NodeContext* context) {
  if (debug_level_ > 0) {
    cost_ -= util::GetTimestamp();

    ++counter_;
    bool status = DoWork(context);
    if (!status) {
      ++failed_counter_;
    }
    if (debug_level_ == 2) {
      PrintDebugInfo(context);
    }

    cost_ += util::GetTimestamp();

    return status;
  }
  return DoWork(context);
}

}  // namespace dag_frame
