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
#include <string>
#include <vector>
#include <string_view>
#include <cstdint>  // 添加此头文件，用于 int64_t

namespace dag_frame::util {

size_t SplitString(const std::string& input, const std::string& delimiter,
                   std::vector<std::string>* result);

size_t SplitString(std::string_view input, std::string_view delimiter,
                   std::vector<std::string>* result);
std::vector<std::string> SplitString(const std::string& input, const std::string& delimiter);

// 字符串转整数函数
// 参数：
//   str: 输入字符串
//   value: 输出整数指针
// 返回：转换是否成功
bool StringToInt(const std::string& str, int* value);

// 添加：字符串转 64 位整数函数
// 参数：
//   str: 输入字符串
//   value: 输出 64 位整数指针
// 返回：转换是否成功
bool StringToInt64(const std::string& str, int64_t* value);

// 添加：字符串转双精度浮点数函数
// 参数：
//   str: 输入字符串
//   value: 输出双精度浮点数指针
// 返回：转换是否成功
bool StringToDouble(const std::string& str, double* value);

}  // namespace dag_frame::util
