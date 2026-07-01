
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
#include <cassert>
#include <cstddef>
#include <new>
#include <thread>
#include <type_traits>

namespace dag_frame {
namespace util {

// A bounded lock-free MPMC (Multi-Producer, Multi-Consumer) queue based on
// Dmitry Vyukov's algorithm. The queue uses a fixed-size ring buffer with
// per-slot sequence counters to coordinate concurrent access without mutexes.
//
// Template parameter T must be move-constructible or copy-constructible.
//
// Usage:
//   LockFreeQueue<int> queue(1024);  // capacity rounded up to power of 2
//   queue.Enqueue(42);               // blocks if full
//   int value;
//   queue.Dequeue(value);            // blocks if empty
//
template <typename T>
class LockFreeQueue {
  static_assert(std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>,
                "T must be move-constructible or copy-constructible");

 public:
  // Constructs a queue with the given capacity, rounded up to the nearest
  // power of two. Minimum capacity is 2.
  explicit LockFreeQueue(size_t capacity);

  ~LockFreeQueue();

  LockFreeQueue(const LockFreeQueue&) = delete;
  LockFreeQueue& operator=(const LockFreeQueue&) = delete;
  LockFreeQueue(LockFreeQueue&&) = delete;
  LockFreeQueue& operator=(LockFreeQueue&&) = delete;

  // Enqueue an item. Blocks (spin + yield) if the queue is full.
  void Enqueue(const T& item);
  void Enqueue(T&& item);

  // Dequeue an item. Blocks (spin + yield) if the queue is empty.
  void Dequeue(T& item);

  // Try to enqueue an item without blocking.
  // Returns true on success, false if the queue is full.
  bool TryEnqueue(const T& item);
  bool TryEnqueue(T&& item);

  // Try to dequeue an item without blocking.
  // Returns true on success, false if the queue is empty.
  bool TryDequeue(T& item);

  // Returns the capacity of the queue (always a power of two).
  size_t Capacity() const { return capacity_; }

 private:
  struct Slot {
    std::atomic<size_t> sequence;
    typename std::aligned_storage<sizeof(T), alignof(T)>::type storage;

    T* DataPtr() { return reinterpret_cast<T*>(&storage); }
  };

  // Back-off strategy: spin a few times, then yield, then short sleep.
  static void Backoff(size_t iteration);

  // Round up to the nearest power of two. Minimum is 2.
  static size_t RoundUpPowerOfTwo(size_t value);

  template <typename U>
  bool TryEnqueueImpl(U&& item);

  // Cache line size for padding to avoid false sharing.
  static constexpr size_t kCacheLineSize = 64;

  // Padding to separate atomic variables into distinct cache lines.
  struct alignas(kCacheLineSize) PaddedAtomic {
    std::atomic<size_t> value{0};
  };

  Slot* slots_;
  size_t capacity_;
  size_t mask_;  // capacity_ - 1, for fast modulo via bitwise AND

  PaddedAtomic enqueue_pos_;
  PaddedAtomic dequeue_pos_;
};

// ============================================================================
// Implementation
// ============================================================================

template <typename T>
LockFreeQueue<T>::LockFreeQueue(size_t capacity)
    : capacity_(RoundUpPowerOfTwo(capacity)), mask_(capacity_ - 1) {
  slots_ = new Slot[capacity_];
  for (size_t i = 0; i < capacity_; ++i) {
    slots_[i].sequence.store(i, std::memory_order_relaxed);
  }
  enqueue_pos_.value.store(0, std::memory_order_relaxed);
  dequeue_pos_.value.store(0, std::memory_order_relaxed);
}

template <typename T>
LockFreeQueue<T>::~LockFreeQueue() {
  // Drain remaining elements and call their destructors.
  T item;
  while (TryDequeue(item)) {
    // item destructor handles cleanup
  }
  delete[] slots_;
}

template <typename T>
size_t LockFreeQueue<T>::RoundUpPowerOfTwo(size_t value) {
  if (value < 2)
    return 2;
  // If already a power of two, return as-is.
  if ((value & (value - 1)) == 0)
    return value;
  // Round up to next power of two.
  size_t result = 1;
  while (result < value) {
    result <<= 1;
  }
  return result;
}

template <typename T>
void LockFreeQueue<T>::Backoff(size_t iteration) {
  constexpr size_t kSpinLimit = 16;
  constexpr size_t kYieldLimit = 32;
  if (iteration < kSpinLimit) {
    // Spin: emit pause instruction to hint the CPU.
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    __builtin_ia32_pause();
#elif defined(__aarch64__)
    asm volatile("yield" ::: "memory");
#endif
  } else if (iteration < kYieldLimit) {
    std::this_thread::yield();
  } else {
    std::this_thread::sleep_for(std::chrono::microseconds(1));
  }
}

// ---- Enqueue ----

template <typename T>
template <typename U>
bool LockFreeQueue<T>::TryEnqueueImpl(U&& item) {
  size_t pos = enqueue_pos_.value.load(std::memory_order_relaxed);
  for (;;) {
    Slot& slot = slots_[pos & mask_];
    size_t seq = slot.sequence.load(std::memory_order_acquire);
    intptr_t diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos);
    if (diff == 0) {
      // Slot is ready for writing. Try to claim this position.
      if (enqueue_pos_.value.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
        // Successfully claimed. Construct the element in-place.
        ::new (slot.DataPtr()) T(std::forward<U>(item));
        // Publish: signal to consumers that this slot is filled.
        slot.sequence.store(pos + 1, std::memory_order_release);
        return true;
      }
      // CAS failed, another producer took this slot. Retry with updated pos.
    } else if (diff < 0) {
      // Queue is full.
      return false;
    } else {
      // Another producer is writing to this slot. Reload pos and retry.
      pos = enqueue_pos_.value.load(std::memory_order_relaxed);
    }
  }
}

template <typename T>
bool LockFreeQueue<T>::TryEnqueue(const T& item) {
  return TryEnqueueImpl(item);
}

template <typename T>
bool LockFreeQueue<T>::TryEnqueue(T&& item) {
  return TryEnqueueImpl(std::move(item));
}

template <typename T>
void LockFreeQueue<T>::Enqueue(const T& item) {
  size_t backoff_count = 0;
  while (!TryEnqueue(item)) {
    Backoff(backoff_count++);
  }
}

template <typename T>
void LockFreeQueue<T>::Enqueue(T&& item) {
  size_t backoff_count = 0;
  while (!TryEnqueue(std::move(item))) {
    Backoff(backoff_count++);
  }
}

// ---- Dequeue ----

template <typename T>
bool LockFreeQueue<T>::TryDequeue(T& item) {
  size_t pos = dequeue_pos_.value.load(std::memory_order_relaxed);
  for (;;) {
    Slot& slot = slots_[pos & mask_];
    size_t seq = slot.sequence.load(std::memory_order_acquire);
    intptr_t diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos + 1);
    if (diff == 0) {
      // Slot has data ready. Try to claim this position.
      if (dequeue_pos_.value.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
        // Successfully claimed. Move the element out.
        item = std::move(*slot.DataPtr());
        // Destroy the element in the slot.
        slot.DataPtr()->~T();
        // Recycle: signal to producers that this slot is available again.
        slot.sequence.store(pos + mask_ + 1, std::memory_order_release);
        return true;
      }
      // CAS failed, another consumer took this slot. Retry with updated pos.
    } else if (diff < 0) {
      // Queue is empty.
      return false;
    } else {
      // Another consumer is reading from this slot. Reload pos and retry.
      pos = dequeue_pos_.value.load(std::memory_order_relaxed);
    }
  }
}

template <typename T>
void LockFreeQueue<T>::Dequeue(T& item) {
  size_t backoff_count = 0;
  while (!TryDequeue(item)) {
    Backoff(backoff_count++);
  }
}

}  // namespace util
}  // namespace dag_frame
