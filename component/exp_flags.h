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
#include <utility>
#include <algorithm>
#include <vector>
#include <functional>
#include <unordered_map>
#include "util/strings.h"
#include "glog/logging.h"

namespace dag_frame {
#define EXP_FLAGS_DECLARE_BEGIN                        \
  class DagExpFlags : public dag_frame::ExpFlagsBase { \
   public:                                             \
    DagExpFlags() { Register(); }                      \
    virtual ~DagExpFlags() = default;                  \
    virtual void Clear() override { Register(); }      \
                                                       \
   protected:                                          \
    void Register();                                   \
                                                       \
   public:

#define EXP_FLAGS_DECLARE_END \
  }                           \
  ;

#define DECLARE_BOOL_EXP_FLAG(key) bool key
#define DECLARE_INT_EXP_FLAG(key) int key
#define DECLARE_DOUBLE_EXP_FLAG(key) double key
#define DECLARE_STRING_EXP_FLAG(key) std::string key

#define EXP_FLAGS_DEFINE_BEGIN   \
  void DagExpFlags::Register() { \
    exp_flags_map_.clear();
#define EXP_FLAGS_DEFINE_END }
#define DEFINE_INT_EXP_FLAG(key, value, note)                                   \
  exp_flags_map_.emplace(#key, FlagValue(&key, ExpFlagsBase::SetIntFlagValue)); \
  key = value
#define DEFINE_DOUBLE_EXP_FLAG(key, value, note)                                   \
  exp_flags_map_.emplace(#key, FlagValue(&key, ExpFlagsBase::SetDoubleFlagValue)); \
  key = value
#define DEFINE_STRING_EXP_FLAG(key, value, note)                                   \
  exp_flags_map_.emplace(#key, FlagValue(&key, ExpFlagsBase::SetStringFlagValue)); \
  key = value
#define DEFINE_BOOL_EXP_FLAG(key, value, note)                                   \
  exp_flags_map_.emplace(#key, FlagValue(&key, ExpFlagsBase::SetBoolFlagValue)); \
  key = value

#define SET_EXP_FLAGS(c, key)                                                       \
  (const_cast<dag_frame::DagComponent*>(c->GetGraphData<dag_frame::DagComponent>()) \
       ->template GetExpFlags<DagExpFlags>()                                        \
       ->SetFlagsValue(key))
#define SET_EXP_FLAG(c, key, value) GET_EXP_FLAG(c, key) = value
#define GET_EXP_FLAG(c, key)                                                        \
  (const_cast<dag_frame::DagComponent*>(c->GetGraphData<dag_frame::DagComponent>()) \
       ->template GetExpFlags<DagExpFlags>()                                        \
       ->key)

class ExpFlagsBase {
 public:
  ExpFlagsBase() = default;
  virtual ~ExpFlagsBase() = default;
  virtual void Clear() = 0;
  void SetFlagsValue(const std::vector<std::pair<std::string, std::string> >& flag_values) {
    for (auto&& p : flag_values) {
      auto it = exp_flags_map_.find(p.first);
      if (it == exp_flags_map_.end()) {
        VLOG(1) << "Set value error " << p.first << "=" << p.second;
        continue;
      }
      it->second.set_func_(p.second, it->second.value_);
    }
  }
  void SetOneFlagValue(const std::string& key, const std::string& value) {
    auto it = exp_flags_map_.find(key);
    if (it == exp_flags_map_.end()) {
      VLOG(1) << "Set value error " << key << "=" << value;
      return;
    }
    it->second.set_func_(value, it->second.value_);
  }

 protected:
  struct FlagValue {
    FlagValue(void* value, std::function<void(const std::string&, void*)>&& set_func)
        : value_(value), set_func_(set_func) {}
    // context 内存指针
    void* value_;
    // context delete 函数
    std::function<void(const std::string&, void*)> set_func_;
  };
  static void SetIntFlagValue(const std::string& value, void* p) {
    if (!util::StringToInt(value, reinterpret_cast<int*>(p))) {
      LOG(ERROR) << "Set Exp int flag error[" << value << "]";
    }
  }
  static void SetDoubleFlagValue(const std::string& value, void* p) {
    if (!util::StringToDouble(value, reinterpret_cast<double*>(p))) {
      LOG(ERROR) << "Set Exp double flag error[" << value << "]";
    }
  }
  static void SetStringFlagValue(const std::string& value, void* p) {
    *reinterpret_cast<std::string*>(p) = value;
  }
  static void SetBoolFlagValue(const std::string& value, void* p) {
    std::string str(value);
    std::transform(str.begin(), str.end(), str.begin(), tolower);
    if (str == "true") {
      *reinterpret_cast<bool*>(p) = true;
    } else if (str == "false") {
      *reinterpret_cast<bool*>(p) = false;
    } else {
      LOG(ERROR) << "Set Exp bool flag error[" << value << "]";
    }
  }
  std::unordered_map<std::string, FlagValue> exp_flags_map_;
};
}  // namespace dag_frame
