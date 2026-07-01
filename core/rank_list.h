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

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <vector>

namespace dag_frame {

// A ranked list container that supports sorting and rank-based operations.
//
// Important notes:
// - Post-sort operations: All operations that depend on sorting (e.g., get_by_rank,
//   get_rank, erase by value) must be used after calling sort().
// - Iterator validity: Calling sort() or clear() invalidates all iterators.
// - Memory management: RankList does not manage the memory pointed to by void* pointers.
//   Users are responsible for freeing the memory themselves.
class RankList {
 private:
  std::vector<void*> data_;

  // Custom comparison function adapter (for std::sort and std::lower_bound).
  struct CompareAdapter {
    std::function<int(const void*, const void*)> cmp;  // NOLINT
    bool operator()(const void* a, const void* b) const { return cmp(a, b) < 0; }
  };

 public:
  // Default constructor.
  RankList() = default;

  // Inserts an element at the end (unsorted).
  //
  // Args:
  //   value: Pointer to the element to insert.
  void push_back(void* value) { data_.push_back(value); }

  // Sorts the list using the provided comparison function.
  //
  // Args:
  //   comp: Comparison function that returns < 0 if a < b, 0 if a == b, > 0 if a > b.
  void sort(std::function<int(const void*, const void*)> comp) {  // NOLINT
    std::sort(data_.begin(), data_.end(), CompareAdapter{comp});  // NOLINT
  }

  // Erases the first occurrence of the specified value (requires sorted list).
  //
  // Args:
  //   value: Pointer to the value to erase.
  //   comp: Comparison function used for searching.
  void erase(void* value, std::function<int(const void*, const void*)> comp) {            // NOLINT
    auto it = std::lower_bound(data_.begin(), data_.end(), value, CompareAdapter{comp});  // NOLINT
    if (it != data_.end() && comp(*it, value) == 0) {
      data_.erase(it);
    }
  }

  // Erases the element at the specified position.
  //
  // Args:
  //   index: The index of the element to erase.
  //
  // Throws:
  //   std::out_of_range if index is out of range.
  void erase(size_t index) {
    if (index >= data_.size()) {
      throw std::out_of_range("Index out of range");
    }
    data_.erase(data_.begin() + index);
  }

  // Erases elements in the specified range [start, end).
  //
  // Args:
  //   start: The start index (inclusive).
  //   end: The end index (exclusive).
  //
  // Throws:
  //   std::out_of_range if the range is invalid.
  void erase(size_t start, size_t end) {
    if (start > end || end > data_.size()) {
      throw std::out_of_range("Invalid range");
    }
    data_.erase(data_.begin() + start, data_.begin() + end);
  }

  // Returns the element at the specified rank (index).
  //
  // Args:
  //   rank: The rank (index) of the element.
  //
  // Returns:
  //   Pointer to the element.
  //
  // Throws:
  //   std::out_of_range if rank is out of range.
  void* get_by_rank(size_t rank) const {
    if (rank >= data_.size()) {
      throw std::out_of_range("Rank out of range");
    }
    return data_[rank];
  }

  // Returns the rank (index) of the specified value (requires sorted list).
  //
  // Args:
  //   value: Pointer to the value to search for.
  //   comp: Comparison function used for searching.
  //
  // Returns:
  //   The rank (index) of the value.
  //
  // Throws:
  //   std::out_of_range if the value is not found.
  size_t get_rank(void* value, std::function<int(const void*, const void*)> comp) const {  // NOLINT
    auto it = std::lower_bound(data_.begin(), data_.end(), value, CompareAdapter{comp});   // NOLINT
    if (it == data_.end() || comp(*it, value) != 0) {
      throw std::out_of_range("Value not found");
    }
    return std::distance(data_.begin(), it);
  }

  // Iterator type aliases.
  using iterator = typename std::vector<void*>::iterator;
  using const_iterator = typename std::vector<void*>::const_iterator;

  iterator begin() { return data_.begin(); }
  iterator end() { return data_.end(); }

  const_iterator begin() const { return data_.begin(); }
  const_iterator end() const { return data_.end(); }

  // Returns the number of elements in the list.
  size_t size() const { return data_.size(); }

  // Checks if the list is empty.
  bool empty() const { return data_.empty(); }

  // Clears all elements from the list.
  void clear() { data_.clear(); }

  // Returns the element at the specified index with bounds checking.
  //
  // Args:
  //   index: The index of the element.
  //
  // Returns:
  //   Pointer to the element.
  //
  // Throws:
  //   std::out_of_range if index is out of range.
  void* at(size_t index) {
    if (index >= data_.size()) {
      throw std::out_of_range("Index out of range");
    }
    return data_[index];
  }

  // Returns the element at the specified index with bounds checking (const version).
  //
  // Args:
  //   index: The index of the element.
  //
  // Returns:
  //   Const pointer to the element.
  //
  // Throws:
  //   std::out_of_range if index is out of range.
  const void* at(size_t index) const {
    if (index >= data_.size()) {
      throw std::out_of_range("Index out of range");
    }
    return data_[index];
  }

  // Subscript operator for element access (no bounds checking).
  //
  // Args:
  //   index: The index of the element.
  //
  // Returns:
  //   Pointer to the element.
  void* operator[](size_t index) { return data_[index]; }

  // Subscript operator for element access (const version, no bounds checking).
  //
  // Args:
  //   index: The index of the element.
  //
  // Returns:
  //   Const pointer to the element.
  const void* operator[](size_t index) const { return data_[index]; }

  // Returns the current capacity of the list.
  size_t capacity() const { return data_.capacity(); }

  // Reserves space for at least new_cap elements.
  //
  // Args:
  //   new_cap: The new capacity.
  void reserve(size_t new_cap) { data_.reserve(new_cap); }

  // Requests the removal of unused capacity.
  void shrink_to_fit() { data_.shrink_to_fit(); }

  // Inserts an element at the specified position (unsorted).
  //
  // Args:
  //   index: The insertion position.
  //   value: Pointer to the element to insert.
  //
  // Throws:
  //   std::out_of_range if index is out of range.
  void insert(size_t index, void* value) {
    if (index > data_.size()) {
      throw std::out_of_range("Index out of range");
    }
    data_.insert(data_.begin() + index, value);
  }

  // Replaces the element at the specified position.
  //
  // Args:
  //   index: The index of the element to replace.
  //   value: Pointer to the new element.
  //
  // Throws:
  //   std::out_of_range if index is out of range.
  void replace(size_t index, void* value) {
    if (index >= data_.size()) {
      throw std::out_of_range("Index out of range");
    }
    data_[index] = value;
  }
};

}  // namespace dag_frame
