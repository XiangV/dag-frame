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
#include <atomic>
#include <functional>
#include <iostream>
#include <thread>
#include <type_traits>
#include <vector>

#include "util/lock_free_queue.h"

namespace dag_frame {
namespace util {

using Func = std::function<void()>;

class ThreadPool {
 public:
  explicit ThreadPool();
  explicit ThreadPool(int num);

  ~ThreadPool();

  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;

  ThreadPool(ThreadPool&&) = delete;
  ThreadPool& operator=(ThreadPool&&) = delete;

  template <typename Call>
  void AddTask(Call&&);

  void JoinAll();

 private:
  void Loop();

  // Default queue capacity: 8192 slots. Should be large enough for typical
  // DAG workloads while keeping memory footprint reasonable.
  static constexpr size_t kDefaultQueueCapacity = 8192;

  LockFreeQueue<Func> queue_;
  std::vector<std::thread> thrs_;
  std::atomic<bool> stop_{false};
};

template <typename Call>
void ThreadPool::AddTask(Call&& task) {
  if (stop_.load(std::memory_order_relaxed)) {
    std::cerr << "WARNING: ThreadPool::AddTask called after shutdown, task dropped" << std::endl;
    return;
  }
  static_assert(std::is_invocable_v<std::remove_reference_t<Call>>,
                "AddTask requires a callable object (e.g., lambda, std::function)");
  queue_.Enqueue(std::forward<Call>(task));
}

}  // namespace util
}  // namespace dag_frame
