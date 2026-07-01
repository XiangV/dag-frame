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

#include <functional>
#include <string>

#include "component/proto_logger_option.h"

namespace dag_frame {

// Configuration options for DAG frame.
// This struct contains all settings needed to configure a DAG frame instance,
// including graph pool size, thread pool size, and optional components.
struct DagFrameOption {
  // Installs a graph constructor for creating graph instances.
  //
  // Template Parameters:
  //   T: The graph constructor class type.
  template <typename T>
  void InstallGraphConstructor() {
    graph_constructor_ = []() { return new T(); };
  }

  // Installs experiment flags component.
  //
  // Template Parameters:
  //   T: The experiment flags class type.
  template <typename T>
  void InstallExpFlags() {
    exp_flags_constructor_ = []() { return new T(); };
    enable_exp_flags_ = true;
  }

  // Installs experiment variables component.
  //
  // Template Parameters:
  //   T: The experiment variables class type.
  template <typename T>
  void InstallExpVars() {
    exp_vars_constructor_ = []() { return new T(); };
    enable_var_flags_ = true;
  }

  // Installs tracker component for tracking execution metrics.
  //
  // Template Parameters:
  //   T: The tracker class type.
  template <typename T>
  void InstallTracker() {
    tracker_constructor_ = []() { return new T(); };
    enable_tracker_ = true;
  }

  // Enables logger component for logging node execution.
  void InstallLogger() { enable_logger_ = true; }

  // Installs proto logger component with the given configuration.
  //
  // Template Parameters:
  //   T: The proto logger class type.
  //
  // Args:
  //   option: The proto logger configuration options.
  template <typename T>
  void InstallProtoLogger(const ProtoLoggerOption& option) {
    proto_logger_constructor_ = []() { return new T(); };
    proto_logger_option_ = option;
    enable_proto_logger_ = true;
  }

  // Graph constructor function for creating graph instances.
  std::function<void*()> graph_constructor_;

  // Number of graphs in the graph pool.
  uint32_t graph_num_ = 0;

  // Number of threads in the thread pool.
  uint32_t thread_num_ = 0;

  // Whether to enable experiment flags component.
  bool enable_exp_flags_ = false;

  // Experiment flags constructor function.
  std::function<void*()> exp_flags_constructor_;

  // Whether to enable experiment variables component.
  bool enable_var_flags_ = false;

  // Experiment variables constructor function.
  std::function<void*()> exp_vars_constructor_;

  // Whether to enable logger component.
  bool enable_logger_ = false;

  // Whether to enable tracker component.
  bool enable_tracker_ = false;

  // Tracker constructor function.
  std::function<void*()> tracker_constructor_;

  // Whether to enable proto logger component.
  bool enable_proto_logger_ = false;

  // Proto logger constructor function.
  std::function<void*()> proto_logger_constructor_;

  // Proto logger configuration options.
  ProtoLoggerOption proto_logger_option_;
};

}  // namespace dag_frame
