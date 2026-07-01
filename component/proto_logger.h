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
#include <sstream>
#include <google/protobuf/message.h>
#include <google/protobuf/descriptor.h>
#include "component/proto_logger_option.h"
#include "util/random.h"
#include "util/timestamp.h"

namespace dag_frame {
// 获取 proto logger 对象，用于记录数据
#define DAG_PROTO_LOGGER(c, type) \
  c->GetGraphData<dag_frame::DagComponent>()->GetProtoLogger()->Logger<type>()
// 获取格式化后的日志
#define DAG_GET_PROTO_LOG(c, out) \
  c->GetGraphData<dag_frame::DagComponent>()->GetProtoLogger()->GetLogInfo(out)

class ProtoLogger {
 public:
  ProtoLogger(const std::function<void*()>& constructor, const ProtoLoggerOption& option)
      : option_(option), random_(util::GetTimestamp()) {
    logger_ = static_cast<::google::protobuf::Message*>(constructor());
  }
  ~ProtoLogger() { delete logger_; }
  void Clear() { logger_->Clear(); }
  template <typename T>
  T& Logger() {
    return *static_cast<T*>(logger_);
  }
  void ConvertToJson(std::stringstream* ss) const {
    *ss << "{";
    const google::protobuf::Descriptor* descriptor = logger_->GetDescriptor();
    int field_count = descriptor->field_count();
    for (int i = 0; i < field_count; ++i) {
      if (i != 0)
        *ss << ",";
      const google::protobuf::FieldDescriptor* field = descriptor->field(i);
      ParsePbField(*logger_, field, ss);
    }
    *ss << "}";
  }
  void GetLogInfo(std::string* out) const {
    std::stringstream ss;
    ConvertToJson(&ss);
    out->append(ss.str());
  }
  void Print() const {
    if (option_.sampling_ratio < 100) {
      int random_value = random_.GetInt(1, 100);
      if (random_value > option_.sampling_ratio)
        return;
    }
    std::stringstream ss;
    ConvertToJson(&ss);
    switch (option_.severity) {
      case 0:
        LOG(INFO) << option_.prefix << ss.str();
        break;
      case 1:
        LOG(WARNING) << option_.prefix << ss.str();
        break;
      case 2:
        LOG(ERROR) << option_.prefix << ss.str();
        break;
      default:
        break;
    }
  }
  bool ParsePbField(const google::protobuf::Message& message,
                    const google::protobuf::FieldDescriptor* field, std::stringstream* ss) const {
    const google::protobuf::Reflection* reflection = message.GetReflection();
    switch (field->cpp_type()) {
#define CASE_FIELD_TYPE(cpptype, method, valuetype)                                     \
  case google::protobuf::FieldDescriptor::CPPTYPE_##cpptype: {                          \
    if (!field->is_repeated()) {                                                        \
      *ss << "\"" << field->name()                                                      \
          << "\": " << static_cast<valuetype>(reflection->Get##method(message, field)); \
    }                                                                                   \
    break;                                                                              \
  }

      CASE_FIELD_TYPE(BOOL, Bool, bool);
      CASE_FIELD_TYPE(INT32, Int32, int);
      CASE_FIELD_TYPE(UINT32, UInt32, unsigned int);
      CASE_FIELD_TYPE(INT64, Int64, int64_t);
      CASE_FIELD_TYPE(UINT64, UInt64, uint64_t);
      CASE_FIELD_TYPE(FLOAT, Float, double);
      CASE_FIELD_TYPE(DOUBLE, Double, double);
#undef CASE_FIELD_TYPE
      case google::protobuf::FieldDescriptor::CPPTYPE_STRING: {
        if (!field->is_repeated()) {
          *ss << "\"" << field->name() << "\": \"" << reflection->GetString(message, field) << "\"";
        }
        break;
      }
      default:
        LOG(WARNING) << "ProtoLogger not support " << field->cpp_type();
        break;
    }
    return true;
  }

 private:
  ::google::protobuf::Message* logger_;
  ProtoLoggerOption option_;
  mutable util::Random random_;
};
}  // namespace dag_frame
