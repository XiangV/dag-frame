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
#include <random>
#include <cstdint>

namespace dag_frame::util {

class Random {
 public:
  // 默认构造函数，使用随机设备初始化种子
  Random();

  // 指定种子的构造函数
  explicit Random(uint64_t seed);

  // 禁用拷贝构造和赋值
  Random(const Random&) = delete;
  Random& operator=(const Random&) = delete;

  // 允许移动构造和赋值
  Random(Random&&) = default;
  Random& operator=(Random&&) = default;

  // 获取 [min, max] 范围内的随机整数（闭区间）
  int GetInt(int min, int max);

  // 重置种子
  void SetSeed(uint64_t seed);

 private:
  std::mt19937_64 generator_;  // 使用 Mersenne Twister 随机数生成器
};

}  // namespace dag_frame::util
