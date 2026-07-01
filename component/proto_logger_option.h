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

namespace dag_frame {
struct ProtoLoggerOption {
  // glog 日志等级 0:INFO 1:WARNING 2:ERROR
  int32_t severity = 0;
  // 日志前缀
  std::string prefix;
  // 日志输入格式, 0 : json
  int32_t format = 0;
  // 日志采样率, 0 ~ 100
  int32_t sampling_ratio = 100;
};
}  // namespace dag_frame
