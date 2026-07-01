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

#include "util/random.h"
#include <stdexcept>

namespace dag_frame::util {

Random::Random() {
  // 使用随机设备获取真随机种子
  std::random_device rd;
  generator_.seed(rd());
}

Random::Random(uint64_t seed) {
  generator_.seed(seed);
}

int Random::GetInt(int min, int max) {
  // 参数验证
  if (min > max) {
    throw std::invalid_argument("Random::GetInt: min must be <= max");
  }

  // 使用均匀分布生成 [min, max] 范围内的随机数
  std::uniform_int_distribution<int> distribution(min, max);
  return distribution(generator_);
}

void Random::SetSeed(uint64_t seed) {
  generator_.seed(seed);
}

}  // namespace dag_frame::util
