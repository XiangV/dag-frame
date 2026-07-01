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
#include <vector>
#include <unordered_map>
#include "core/node.h"

namespace dag_frame {
#define DAG_TRACKER(c) (*c->GetGraphData<dag_frame::DagComponent>()->GetTracker<DagTracker>())
class TrackerBase {
 public:
  TrackerBase() = default;
  virtual ~TrackerBase() = default;
  virtual void Clear() = 0;
  // node dowork 开始前执行
  virtual void PreDoWork([[maybe_unused]] NodeContext* context) {}
  // node dowork 结束后执行
  virtual void PostDoWork([[maybe_unused]] NodeContext* context) {}
};
}  // namespace dag_frame
