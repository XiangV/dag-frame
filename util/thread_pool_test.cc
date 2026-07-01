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
#include "timer.h"
#include <iostream>
#include <unistd.h>

using namespace dag_frame::util;

void test_func(ThreadPool* pool) {
  std::atomic<int> v{0};

  for (int i = 0; i < 100; ++i) {
    pool->AddTask([i, &v]() {
      ++v;
      std::cout << "print  " << i << std::endl;
    });
  }
  while (v.load() < 100) {
    sleep(1);
  }
  std::cout << "func v = " << v.load() << std::endl;
}

void func(std::atomic<int>* v) {
  std::cout << "test callback " << (*v)++ << std::endl;
}

void test_closure(ThreadPool* pool) {
  std::atomic<int> v{0};
  for (int i = 0; i < 100; ++i) {
    pool->AddTask([&v]() { func(&v); });
  }

  while (v.load() < 100) {
    sleep(1);
  }

  std::cout << "callback v = " << v.load() << std::endl;
}

int main(int argc, char** argv) {
  Timer tm;
  tm.Start();
  ThreadPool pool(4);
  test_func(&pool);
  int64_t cost1 = tm.Interval();

  test_closure(&pool);
  int64_t cost2 = tm.Stop();

  std::cout << "cost " << cost1 << ", cost " << cost2 << std::endl;

  return 0;
}
