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

#include "thread_pool.h"

namespace dag_frame {
namespace util {

ThreadPool::ThreadPool(int num) : queue_(kDefaultQueueCapacity) {
  for (int i = 0; i < num; ++i) {
    thrs_.emplace_back(&ThreadPool::Loop, this);
  }
}

ThreadPool::ThreadPool() : ThreadPool(std::thread::hardware_concurrency()) {}

ThreadPool::~ThreadPool() {
  JoinAll();
}

void ThreadPool::JoinAll() {
  if (stop_.exchange(true, std::memory_order_acq_rel)) {
    return;
  }
  // Send one empty Func sentinel per thread to wake them from Dequeue.
  for (size_t i = 0; i < thrs_.size(); ++i) {
    queue_.Enqueue(Func{});
  }
  for (auto& thread : thrs_) {
    thread.join();
  }
}

void ThreadPool::Loop() {
  while (true) {
    Func task;
    queue_.Dequeue(task);
    // An empty Func is the shutdown sentinel.
    if (!task) {
      break;
    }
    task();
  }
}

}  // namespace util
}  // namespace dag_frame
