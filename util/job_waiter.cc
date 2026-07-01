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

#include "util/job_waiter.h"

namespace dag_frame {
namespace util {

FastJobWaiter::FastJobWaiter() : remain_(0) {}

Callback FastJobWaiter::NewJob() {
  remain_++;
  return [this]() { FinishOne(); };
}

void FastJobWaiter::Wait() {
  std::unique_lock<std::mutex> lk(mu_);
  cv_.wait(lk, [this] { return remain_.load(std::memory_order_acquire) <= 0; });
}

void FastJobWaiter::FinishOne() {
  if (--remain_ <= 0) {
    std::lock_guard<std::mutex> lk(mu_);
    cv_.notify_all();
  }
}
}  // namespace util
}  // namespace dag_frame
