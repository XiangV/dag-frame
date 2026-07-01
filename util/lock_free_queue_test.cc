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

#include "util/lock_free_queue.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <set>
#include <thread>
#include <vector>

namespace dag_frame {
namespace util {
namespace {

// ============================================================================
// Basic Functionality Tests
// ============================================================================

void TestCapacityRounding() {
  printf("  TestCapacityRounding ... ");
  // Should round up to power of two
  LockFreeQueue<int> q1(1);
  assert(q1.Capacity() == 2);

  LockFreeQueue<int> q2(3);
  assert(q2.Capacity() == 4);

  LockFreeQueue<int> q3(7);
  assert(q3.Capacity() == 8);

  // Already power of two should stay
  LockFreeQueue<int> q4(8);
  assert(q4.Capacity() == 8);

  LockFreeQueue<int> q5(1024);
  assert(q5.Capacity() == 1024);
  printf("PASSED\n");
}

void TestSingleProducerSingleConsumer() {
  printf("  TestSingleProducerSingleConsumer ... ");
  LockFreeQueue<int> queue(8);

  // Enqueue and dequeue sequentially
  for (int i = 0; i < 8; ++i) {
    bool enqueued = queue.TryEnqueue(i);
    assert(enqueued);
    (void)enqueued;
  }

  // Queue should be full
  bool overflow = queue.TryEnqueue(999);
  assert(!overflow);
  (void)overflow;

  for (int i = 0; i < 8; ++i) {
    int value = -1;
    bool dequeued = queue.TryDequeue(value);
    assert(dequeued);
    assert(value == i);
    (void)dequeued;
  }

  // Queue should be empty
  {
    int dummy;
    bool underflow = queue.TryDequeue(dummy);
    assert(!underflow);
    (void)dummy;
    (void)underflow;
  }
  printf("PASSED\n");
}

void TestWrapAround() {
  printf("  TestWrapAround ... ");
  LockFreeQueue<int> queue(4);

  // Fill and drain multiple times to test wrap-around
  for (int round = 0; round < 10; ++round) {
    for (int i = 0; i < 4; ++i) {
      queue.Enqueue(round * 100 + i);
    }
    for (int i = 0; i < 4; ++i) {
      int value;
      queue.Dequeue(value);
      assert(value == round * 100 + i);
    }
  }
  printf("PASSED\n");
}

void TestMoveSemantics() {
  printf("  TestMoveSemantics ... ");
  LockFreeQueue<std::string> queue(4);

  std::string original = "hello world";
  queue.Enqueue(std::move(original));

  std::string result;
  queue.Dequeue(result);
  assert(result == "hello world");
  printf("PASSED\n");
}

void TestBlockingEnqueue() {
  printf("  TestBlockingEnqueue ... ");
  LockFreeQueue<int> queue(4);

  // Fill the queue
  for (int i = 0; i < 4; ++i) {
    queue.Enqueue(i);
  }

  std::atomic<bool> enqueued{false};

  // Enqueue in a separate thread (should block because queue is full)
  std::thread producer([&]() {
    queue.Enqueue(42);
    enqueued.store(true, std::memory_order_release);
  });

  // Give producer time to start blocking
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  assert(!enqueued.load(std::memory_order_acquire));

  // Dequeue one item to unblock the producer
  int value;
  queue.Dequeue(value);
  assert(value == 0);

  producer.join();
  assert(enqueued.load(std::memory_order_acquire));

  // Drain remaining items
  for (int expected = 1; expected <= 3; ++expected) {
    queue.Dequeue(value);
    assert(value == expected);
  }
  queue.Dequeue(value);
  assert(value == 42);
  printf("PASSED\n");
}

void TestBlockingDequeue() {
  printf("  TestBlockingDequeue ... ");
  LockFreeQueue<int> queue(4);

  std::atomic<bool> dequeued{false};
  int result = -1;

  // Dequeue in a separate thread (should block because queue is empty)
  std::thread consumer([&]() {
    queue.Dequeue(result);
    dequeued.store(true, std::memory_order_release);
  });

  // Give consumer time to start blocking
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  assert(!dequeued.load(std::memory_order_acquire));

  // Enqueue to unblock the consumer
  queue.Enqueue(99);

  consumer.join();
  assert(dequeued.load(std::memory_order_acquire));
  assert(result == 99);
  printf("PASSED\n");
}

// ============================================================================
// Concurrent Stress Tests
// ============================================================================

void TestMPMCCorrectness() {
  printf("  TestMPMCCorrectness ... ");
  constexpr int kNumProducers = 4;
  constexpr int kNumConsumers = 4;
  constexpr int kItemsPerProducer = 10000;
  constexpr int kTotalItems = kNumProducers * kItemsPerProducer;

  LockFreeQueue<int> queue(256);
  std::atomic<int> consumed_count{0};
  std::vector<std::atomic<int>> seen(kTotalItems);
  for (auto& s : seen)
    s.store(0, std::memory_order_relaxed);

  // Each producer enqueues a unique range of values
  auto producer_func = [&](int producer_id) {
    int base = producer_id * kItemsPerProducer;
    for (int i = 0; i < kItemsPerProducer; ++i) {
      queue.Enqueue(base + i);
    }
  };

  auto consumer_func = [&]() {
    while (true) {
      int count = consumed_count.load(std::memory_order_acquire);
      if (count >= kTotalItems)
        break;
      int value;
      if (queue.TryDequeue(value)) {
        assert(value >= 0 && value < kTotalItems);
        seen[value].fetch_add(1, std::memory_order_relaxed);
        consumed_count.fetch_add(1, std::memory_order_release);
      }
    }
  };

  std::vector<std::thread> threads;
  for (int i = 0; i < kNumProducers; ++i) {
    threads.emplace_back(producer_func, i);
  }
  for (int i = 0; i < kNumConsumers; ++i) {
    threads.emplace_back(consumer_func);
  }
  for (auto& thread : threads) {
    thread.join();
  }

  // Verify every item was consumed exactly once
  for (int i = 0; i < kTotalItems; ++i) {
    assert(seen[i].load(std::memory_order_relaxed) == 1);
  }
  printf("PASSED\n");
}

void TestHighContention() {
  printf("  TestHighContention ... ");
  constexpr int kNumThreads = 8;
  constexpr int kOpsPerThread = 50000;

  LockFreeQueue<int> queue(32);  // Small queue to maximize contention
  std::atomic<int> total_enqueued{0};
  std::atomic<int> total_dequeued{0};

  // Each thread alternates between enqueue and dequeue
  auto worker_func = [&](int thread_id) {
    for (int i = 0; i < kOpsPerThread; ++i) {
      int value = thread_id * kOpsPerThread + i;
      queue.Enqueue(value);
      total_enqueued.fetch_add(1, std::memory_order_relaxed);

      int result;
      queue.Dequeue(result);
      total_dequeued.fetch_add(1, std::memory_order_relaxed);
    }
  };

  std::vector<std::thread> threads;
  for (int i = 0; i < kNumThreads; ++i) {
    threads.emplace_back(worker_func, i);
  }
  for (auto& thread : threads) {
    thread.join();
  }

  assert(total_enqueued.load() == kNumThreads * kOpsPerThread);
  assert(total_dequeued.load() == kNumThreads * kOpsPerThread);
  printf("PASSED\n");
}

void TestFIFOOrdering() {
  printf("  TestFIFOOrdering ... ");
  // With a single producer and single consumer, FIFO order must be preserved
  constexpr int kNumItems = 100000;
  LockFreeQueue<int> queue(1024);

  std::thread producer([&]() {
    for (int i = 0; i < kNumItems; ++i) {
      queue.Enqueue(i);
    }
  });

  std::thread consumer([&]() {
    for (int i = 0; i < kNumItems; ++i) {
      int value;
      queue.Dequeue(value);
      assert(value == i);
    }
  });

  producer.join();
  consumer.join();
  printf("PASSED\n");
}

// ============================================================================
// Benchmark
// ============================================================================

void BenchmarkThroughput() {
  printf("  BenchmarkThroughput ... ");
  constexpr int kNumProducers = 4;
  constexpr int kNumConsumers = 4;
  constexpr int kItemsPerProducer = 500000;
  constexpr int kTotalItems = kNumProducers * kItemsPerProducer;

  LockFreeQueue<int> queue(4096);
  std::atomic<int> consumed_count{0};

  auto start = std::chrono::high_resolution_clock::now();

  std::vector<std::thread> threads;
  for (int i = 0; i < kNumProducers; ++i) {
    threads.emplace_back([&, i]() {
      int base = i * kItemsPerProducer;
      for (int j = 0; j < kItemsPerProducer; ++j) {
        queue.Enqueue(base + j);
      }
    });
  }
  for (int i = 0; i < kNumConsumers; ++i) {
    threads.emplace_back([&]() {
      while (consumed_count.load(std::memory_order_acquire) < kTotalItems) {
        int value;
        if (queue.TryDequeue(value)) {
          consumed_count.fetch_add(1, std::memory_order_release);
        }
      }
    });
  }
  for (auto& thread : threads) {
    thread.join();
  }

  auto end = std::chrono::high_resolution_clock::now();
  double elapsed_ms =
      std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0;
  double throughput = kTotalItems / (elapsed_ms / 1000.0);

  printf("PASSED  (%.1f ms, %.0f ops/sec)\n", elapsed_ms, throughput);
}

}  // namespace
}  // namespace util
}  // namespace dag_frame

int main() {
  printf("=== LockFreeQueue Tests ===\n\n");

  printf("[Basic Tests]\n");
  dag_frame::util::TestCapacityRounding();
  dag_frame::util::TestSingleProducerSingleConsumer();
  dag_frame::util::TestWrapAround();
  dag_frame::util::TestMoveSemantics();
  dag_frame::util::TestBlockingEnqueue();
  dag_frame::util::TestBlockingDequeue();

  printf("\n[Concurrent Tests]\n");
  dag_frame::util::TestMPMCCorrectness();
  dag_frame::util::TestHighContention();
  dag_frame::util::TestFIFOOrdering();

  printf("\n[Benchmark]\n");
  dag_frame::util::BenchmarkThroughput();

  printf("\n=== All tests passed! ===\n");
  return 0;
}
