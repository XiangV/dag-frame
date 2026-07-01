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
#include <unordered_map>
#include <string>
#include "component/tracker.h"

namespace dag_frame {
namespace example {
class DagTracker : public dag_frame::TrackerBase {
 public:
  virtual ~DagTracker() = default;
  virtual void Clear() override {
    info_.clear();
    node_pre_log_.clear();
    node_post_log_.clear();
  }
  // node dowork 开始前执行
  virtual void PreDoWork(dag_frame::NodeContext* context) override {
    node_pre_log_.append(context->NodeName());
  }
  // node dowork 结束后执行
  virtual void PostDoWork(dag_frame::NodeContext* context) override {
    node_post_log_.append(context->NodeName());
  }
  void Trace() {}
  std::unordered_map<std::string, std::string> info_;
  std::string node_pre_log_;
  std::string node_post_log_;
};
}  // namespace example
}  // namespace dag_frame
