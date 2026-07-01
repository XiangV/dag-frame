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
#include "tbb/concurrent_unordered_map.h"

namespace dag_frame {
#define DAG_WRITE_LOG(c, value) \
  (c->GetGraphData<dag_frame::DagComponent>()->GetLogger()->WriteLog(c->NodeName(), value))
#define DAG_READ_LOG(c, name) \
  (c->GetGraphData<dag_frame::DagComponent>()->GetLogger()->ReadLog(name))
#define DAG_READ_All_LOG(c, out) \
  (c->GetGraphData<dag_frame::DagComponent>()->GetLogger()->ReadAllLog(out))
class Logger {
 public:
  Logger() = default;
  void Clear() {
    std::for_each(
        node_log_map_.begin(), node_log_map_.end(),
        [](std::unordered_map<std::string, std::string>::reference r) { r.second.clear(); });
  }
  bool RegisterLog(const std::string& name) {
    auto it = node_log_map_.find(name);
    if (it != node_log_map_.end())
      return false;
    node_log_map_.emplace(name, "");
    node_order_.emplace_back(name);
    return true;
  }
  bool WriteLog(const std::string& name, const std::string& log_data) {
    auto it = node_log_map_.find(name);
    if (it == node_log_map_.end())
      return false;
    it->second = log_data;
    return true;
  }
  const std::string& ReadLog(const std::string& name) const {
    auto it = node_log_map_.find(name);
    static const std::string empty_log = "";
    if (it == node_log_map_.end())
      return empty_log;
    return it->second;
  }
  void ReadAllLog(std::string* out) const {
    for (auto&& name : node_order_) {
      auto it = node_log_map_.find(name);
      if (it == node_log_map_.end())
        continue;
      out->append(it->second);
    }
  }

 private:
  tbb::concurrent_unordered_map<std::string, std::string> node_log_map_;
  std::vector<std::string> node_order_;
};
}  // namespace dag_frame
