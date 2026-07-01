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
#define EXP_VARS_DECLARE_BEGIN                       \
  class DagExpVars : public dag_frame::ExpVarsBase { \
   public:                                           \
    DagExpVars() { Register(); }                     \
    virtual ~DagExpVars() = default;                 \
    virtual void Clear() override { Register(); }    \
                                                     \
   protected:                                        \
    void Register();                                 \
                                                     \
   public:

#define EXP_VARS_DECLARE_END \
  }                          \
  ;

#define DECLARE_INT_EXP_VAR(local_key) int local_key             // NOLINT
#define DECLARE_DOUBLE_EXP_VAR(local_key) double local_key       // NOLINT
#define DECLARE_STRING_EXP_VAR(local_key) std::string local_key  // NOLINT
#define DECLARE_BOOL_EXP_VAR(local_key) bool local_key           // NOLINT

#define EXP_VARS_DEFINE_BEGIN   \
  void DagExpVars::Register() { \
    exp_vars_map_.clear();      \
    org_value_map_.clear();
#define EXP_VARS_DEFINE_END }
#define DEFINE_INT_EXP_VAR(local_key, id, key, value, note)                 \
  exp_vars_map_.emplace(std::string(#local_key),                            \
                        VarValue(&local_key, ExpVarsBase::SetIntVarValue)); \
  exp_vars_map_.emplace(std::string(#key) + "_" + std::string(#id),         \
                        VarValue(&local_key, ExpVarsBase::SetIntVarValue)); \
  local_key = value  // NOLINT
#define DEFINE_DOUBLE_EXP_VAR(local_key, id, key, value, note)                 \
  exp_vars_map_.emplace(std::string(#local_key),                               \
                        VarValue(&local_key, ExpVarsBase::SetDoubleVarValue)); \
  exp_vars_map_.emplace(std::string(#key) + "_" + std::string(#id),            \
                        VarValue(&local_key, ExpVarsBase::SetDoubleVarValue)); \
  local_key = value  // NOLINT
#define DEFINE_STRING_EXP_VAR(local_key, id, key, value, note)                 \
  exp_vars_map_.emplace(std::string(#local_key),                               \
                        VarValue(&local_key, ExpVarsBase::SetStringVarValue)); \
  exp_vars_map_.emplace(std::string(#key) + "_" + std::string(#id),            \
                        VarValue(&local_key, ExpVarsBase::SetStringVarValue)); \
  local_key = value  // NOLINT
#define DEFINE_BOOL_EXP_VAR(local_key, id, key, value, note)                 \
  exp_vars_map_.emplace(std::string(#local_key),                             \
                        VarValue(&local_key, ExpVarsBase::SetBoolVarValue)); \
  exp_vars_map_.emplace(std::string(#key) + "_" + std::string(#id),          \
                        VarValue(&local_key, ExpVarsBase::SetBoolVarValue)); \
  local_key = value  // NOLINT

#define SET_EXP_VAR(c, id, key, value)                                                           \
  ((c)->GetGraphData<dag_frame::DagComponent>()->template GetExpVars<DagExpVars>()->SetVarValue( \
      std::string(key) + "_" + std::string(#id), value))
#define SET_EXP_VAR_BY_LOCAL_KEY(c, key, value) GET_EXP_VAR(c, key) = value
#define SET_EXP_VAR_BY_LOCAL_KEYS(c, keys)                                                        \
  ((c)->GetGraphData<dag_frame::DagComponent>()->template GetExpVars<DagExpVars>()->SetVarsValue( \
      keys))
#define GET_EXP_VAR(c, local_key)               \
  ((c)->GetGraphData<dag_frame::DagComponent>() \
       ->template GetExpVars<DagExpVars>()      \
       ->local_key)  // NOLINT
#define GET_EXP_VARS(c) \
  (*(c)->GetGraphData<dag_frame::DagComponent>()->template GetExpVars<DagExpVars>())  // NOLINT

#define DAG_REGISTER_EXP_VARS(c, pb)          \
  dag_frame::RegisterExpVarsByExperimentNode( \
      pb, GET_DAG_COMPONENT(c)->template GetExpVars<DagExpVars>())

template <typename PbT, typename DagExpVarsT>
inline size_t RegisterExpVarsByExperimentNode(const PbT& repeated_pb, DagExpVarsT* dag_exp_var) {
  size_t exp_var_counter = 0;
  for (int i = 0; i < repeated_pb.size(); ++i) {
    auto& node = repeated_pb.Get(i);
    if (!node.has_exp_id())
      continue;
    for (int var_i = 0; var_i < node.exp_vars_size(); ++var_i) {
      auto& exp_var = node.exp_vars(var_i);
      if (!exp_var.has_key() || !exp_var.has_value())
        continue;
      dag_exp_var->SetVarValue(exp_var.key() + "_" + std::to_string((node.exp_id())),
                               exp_var.value());
      ++exp_var_counter;
    }
  }
  return exp_var_counter;
}

class ExpVarsBase {
 public:
  ExpVarsBase() = default;
  virtual ~ExpVarsBase() = default;
  virtual void Clear() = 0;
  // 批量设置变量值
  void SetVarsValue(const std::vector<std::pair<std::string, std::string> >& var_values) {
    std::for_each(
        var_values.begin(), var_values.end(),
        [this](const std::pair<std::string, std::string>& p) { SetVarValue(p.first, p.second); });
  }
  // 设置变量值
  void SetVarValue(const std::string& key, const std::string& value) {
    auto it = exp_vars_map_.find(key);
    if (it != exp_vars_map_.end()) {
      it->second.set_func_(value, it->second.value_);
    } else {
      VLOG(1) << "Set value error " << key << "=" << value;
    }
    org_value_map_[key] = value;
  }
  // 获取变量值
  const std::string& GetVarValue(const std::string& id, const std::string& key) const {
    std::string key_id = key + "_" + id;
    auto it = org_value_map_.find(key_id);
    if (it == org_value_map_.end()) {
      VLOG(1) << "Get key error " << key_id << " , key is not exist";
      static const std::string empty_value = "";
      return empty_value;
    }
    return it->second;
  }
  // 获取变量值
  // 返回 false 表示没有查询到 key
  bool GetVarValue(const std::string& id, const std::string& key, std::string* value) const {
    std::string key_id = key + "_" + id;
    auto it = org_value_map_.find(key_id);
    if (it == org_value_map_.end()) {
      VLOG(1) << "Get key error " << key_id << " , key is not exist";
      return false;
    }
    *value = it->second;
    return true;
  }

 protected:
  struct VarValue {
    VarValue(void* value, std::function<void(const std::string&, void*)>&& set_func)
        : value_(value), set_func_(set_func) {}
    // context 内存指针
    void* value_;
    // context delete 函数
    std::function<void(const std::string&, void*)> set_func_;
  };
  static void SetIntVarValue(const std::string& value, void* p) {
    if (!util::StringToInt(value, reinterpret_cast<int*>(p))) {
      LOG(ERROR) << "Set Exp int var error[" << value << "]";
    }
  }
  static void SetDoubleVarValue(const std::string& value, void* p) {
    if (!util::StringToDouble(value, reinterpret_cast<double*>(p))) {
      LOG(ERROR) << "Set Exp double var error[" << value << "]";
    }
  }
  static void SetStringVarValue(const std::string& value, void* p) {
    *reinterpret_cast<std::string*>(p) = value;
  }
  static void SetBoolVarValue(const std::string& value, void* p) {
    std::string str(value);
    std::transform(str.begin(), str.end(), str.begin(), tolower);
    if (str == "true") {
      *reinterpret_cast<bool*>(p) = true;
    } else if (str == "false") {
      *reinterpret_cast<bool*>(p) = false;
    } else {
      LOG(ERROR) << "Set Exp bool var error[" << value << "]";
    }
  }
  std::unordered_map<std::string, VarValue> exp_vars_map_;
  // original string value
  std::unordered_map<std::string, std::string> org_value_map_;
};
}  // namespace dag_frame
