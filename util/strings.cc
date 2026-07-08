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

#include <cmath>
#include "util/strings.h"
#include <charconv>  // 添加此头文件（C++17）
#include <system_error>

namespace dag_frame::util {
// 字符串分割函数
// 参数：
//   input: 输入字符串
//   delimiter: 分隔符字符串
//   result: 输出结果向量
// 返回：分割后的字符串数量
size_t SplitString(const std::string& input, const std::string& delimiter,
                   std::vector<std::string>* result) {
  if (!result)
    return 0;
  result->clear();

  if (input.empty()) {
    return 0;
  }

  if (delimiter.empty()) {
    result->push_back(input);
    return 1;
  }

  size_t start = 0;
  size_t end = input.find(delimiter);

  while (end != std::string::npos) {
    result->push_back(input.substr(start, end - start));
    start = end + delimiter.length();
    end = input.find(delimiter, start);
  }

  // 添加最后一个部分
  result->push_back(input.substr(start));

  return result->size();
}

bool StringToInt64(const std::string& str, int64_t* value) {
  if (!value) {
    return false;
  }

  if (str.empty()) {
    return false;
  }

  // 使用 C++17 std::from_chars（性能最优）
  const char* begin = str.data();
  const char* end = str.data() + str.size();

  auto result = std::from_chars(begin, end, *value);

  // 检查转换是否成功且消耗了所有字符
  return result.ec == std::errc() && result.ptr == end;
}

// 重载版本：使用 string_view 提高性能（C++17）
size_t SplitString(std::string_view input, std::string_view delimiter,
                   std::vector<std::string>* result) {
  if (!result)
    return 0;
  result->clear();

  if (input.empty()) {
    return 0;
  }

  if (delimiter.empty()) {
    result->emplace_back(input);
    return 1;
  }

  size_t start = 0;
  size_t end = input.find(delimiter);

  while (end != std::string_view::npos) {
    result->emplace_back(input.substr(start, end - start));
    start = end + delimiter.length();
    end = input.find(delimiter, start);
  }

  // 添加最后一个部分
  result->emplace_back(input.substr(start));

  return result->size();
}

// 返回值版本（更现代的 C++ 风格）
std::vector<std::string> SplitString(const std::string& input, const std::string& delimiter) {
  std::vector<std::string> result;
  SplitString(input, delimiter, &result);
  return result;
}

// 添加：字符串转整数函数实现
bool StringToInt(const std::string& str, int* value) {
  if (!value) {
    return false;
  }

  if (str.empty()) {
    return false;
  }

  // 使用 C++17 std::from_chars（性能最优）
  const char* begin = str.data();
  const char* end = str.data() + str.size();

  auto result = std::from_chars(begin, end, *value);

  // 检查转换是否成功且消耗了所有字符
  return result.ec == std::errc() && result.ptr == end;
}

// 添加：字符串转双精度浮点数函数实现
bool StringToDouble(const std::string& str, double* value) {
  if (!value) {
    return false;
  }

  if (str.empty()) {
    return false;
  }

  // 注意：std::from_chars 对浮点数的支持在 C++17 中是可选的
  // 很多编译器（如 GCC < 11）尚未完全实现
  // 因此这里使用更兼容的 strtod 方法

  char* end_ptr = nullptr;
  errno = 0;

  double result = std::strtod(str.c_str(), &end_ptr);

  // 检查转换是否成功
  if (errno == ERANGE) {
    // 溢出或下溢
    return false;
  }

  if (end_ptr == str.c_str()) {
    // 没有进行任何转换
    return false;
  }

  // 检查是否消耗了所有字符（跳过尾部空格）
  while (*end_ptr != '\0') {
    if (!std::isspace(static_cast<unsigned char>(*end_ptr))) {
      return false;
    }
    ++end_ptr;
  }

  // 检查结果是否为有限数（排除 inf 和 nan）
  if (!std::isfinite(result)) {
    return false;
  }

  *value = result;
  return true;
}

}  // namespace dag_frame::util
