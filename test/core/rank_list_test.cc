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

#include <algorithm>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "core/rank_list.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Custom comparison function for integer sorting.
//
// Args:
//   a: Pointer to first integer.
//   b: Pointer to second integer.
//
// Returns:
//   Negative if a < b, zero if a == b, positive if a > b.
int compare_ints(const void* a, const void* b) {
  int val1 = *static_cast<const int*>(a);
  int val2 = *static_cast<const int*>(b);
  return val1 - val2;
}

// Test fixture for RankList testing.
class RankListTest : public ::testing::Test {
 protected:
  // Initializes the test fixture before each test.
  void SetUp() override { list.clear(); }

  RankList list;
};

// Tests constructor and empty state.
TEST_F(RankListTest, ConstructorAndEmpty) {
  EXPECT_TRUE(list.empty());
  EXPECT_EQ(list.size(), 0);
}

// Tests push_back insertion.
TEST_F(RankListTest, PushBack) {
  int a = 1, b = 2;
  list.push_back(&a);
  list.push_back(&b);
  EXPECT_EQ(list.size(), 2);
  EXPECT_EQ(*static_cast<int*>(list[0]), 1);
  EXPECT_EQ(*static_cast<int*>(list[1]), 2);
}

// Tests sort functionality.
TEST_F(RankListTest, Sort) {
  int a = 5, b = 3, c = 7, d = 3;
  list.push_back(&a);
  list.push_back(&b);
  list.push_back(&c);
  list.push_back(&d);
  list.sort(compare_ints);

  EXPECT_EQ(list.size(), 4);
  EXPECT_EQ(*static_cast<int*>(list[0]), 3);
  EXPECT_EQ(*static_cast<int*>(list[1]), 3);
  EXPECT_EQ(*static_cast<int*>(list[2]), 5);
  EXPECT_EQ(*static_cast<int*>(list[3]), 7);
}

// Tests erase by value.
TEST_F(RankListTest, EraseByValue) {
  int a = 5, b = 3, c = 7;
  list.push_back(&a);
  list.push_back(&b);
  list.push_back(&c);
  list.sort(compare_ints);
  list.erase(&b, compare_ints);

  EXPECT_EQ(list.size(), 2);
  EXPECT_EQ(*static_cast<int*>(list[0]), 5);
  EXPECT_EQ(*static_cast<int*>(list[1]), 7);
}

// Tests erase by index.
TEST_F(RankListTest, EraseByIndex) {
  int a = 1, b = 2, c = 3;
  list.push_back(&a);
  list.push_back(&b);
  list.push_back(&c);
  list.erase(1);

  EXPECT_EQ(list.size(), 2);
  EXPECT_EQ(*static_cast<int*>(list[0]), 1);
  EXPECT_EQ(*static_cast<int*>(list[1]), 3);
}

// Tests get_by_rank and get_rank methods.
TEST_F(RankListTest, GetByRankAndGetRank) {
  int a = 5, b = 3, c = 7;
  list.push_back(&a);
  list.push_back(&b);
  list.push_back(&c);
  list.sort(compare_ints);

  EXPECT_EQ(*static_cast<int*>(list.get_by_rank(1)), 5);
  EXPECT_EQ(list.get_rank(&a, compare_ints), 1);
}

// Tests iterator traversal.
TEST_F(RankListTest, Iterator) {
  int a = 1, b = 2, c = 3;
  list.push_back(&a);
  list.push_back(&b);
  list.push_back(&c);
  list.sort(compare_ints);

  std::vector<int> expected = {1, 2, 3};
  int index = 0;
  for (void* val : list) {
    EXPECT_EQ(*static_cast<int*>(val), expected[index++]);
  }
}

// Tests out-of-range access exceptions.
TEST_F(RankListTest, OutOfRangeAccess) {
  EXPECT_THROW(list.get_by_rank(0), std::out_of_range);
  EXPECT_THROW(list.at(0), std::out_of_range);
}

// Tests capacity management.
TEST_F(RankListTest, Capacity) {
  int a = 1, b = 2;
  list.push_back(&a);
  list.push_back(&b);
  size_t capacity = list.capacity();
  list.reserve(10);
  EXPECT_GE(list.capacity(), 10);
  list.shrink_to_fit();
  EXPECT_EQ(list.capacity(), 2);
}

// Tests insert and replace operations.
TEST_F(RankListTest, InsertAndReplace) {
  int a = 1, b = 2, c = 3;
  list.insert(0, &a);
  list.insert(1, &b);
  list.replace(1, &c);
  list.sort(compare_ints);

  EXPECT_EQ(*static_cast<int*>(list[0]), 1);
  EXPECT_EQ(*static_cast<int*>(list[1]), 3);
}

// Tests clear operation.
TEST_F(RankListTest, Clear) {
  int a = 1, b = 2;
  list.push_back(&a);
  list.push_back(&b);
  list.clear();

  EXPECT_TRUE(list.empty());
  EXPECT_EQ(list.size(), 0);
}

}  // namespace dag_frame
