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
#include <cstdint>
#include <chrono>

namespace dag_frame {
namespace util {
template <typename CLOCK = std::chrono::steady_clock>
class Timer {
 public:
  Timer() {
    start_time_ = std::chrono::time_point<CLOCK>();
    last_stop_ = std::chrono::time_point<CLOCK>();
  }

  ~Timer() {}

  void Start() {
    start_time_ = CLOCK::now();
    last_stop_ = start_time_;
  }

  int64_t Stop() {
    auto stop_time = CLOCK::now();
    last_stop_ = stop_time;
    return std::chrono::duration_cast<std::chrono::microseconds>(stop_time - start_time_).count();
  }

  int64_t Interval() {
    auto stop_time = CLOCK::now();
    auto delta_time = stop_time - last_stop_;
    last_stop_ = stop_time;
    return std::chrono::duration_cast<std::chrono::microseconds>(delta_time).count();
  }

 private:
  std::chrono::time_point<CLOCK> start_time_;
  std::chrono::time_point<CLOCK> last_stop_;
};
}  // namespace util
}  // namespace dag_frame
