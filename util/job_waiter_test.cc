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

#include "util/thread_pool.h"
#include "util/job_waiter.h"
#include <atomic>
#include <cassert>
#include <thread>
#include <chrono>

using namespace dag_frame::util;

std::atomic<int> n{0};
void func(Callback done) {
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  ++n;
  done();
}

int main(int argc, char** argv) {
  FastJobWaiter waiter;
  ThreadPool pool(2);
  for (int i = 0; i < 10; ++i) {
    pool.AddTask([done = waiter.NewJob()]() mutable { func(std::move(done)); });
  }
  waiter.Wait();
  assert(n.load() == 10);
  return 0;
}
