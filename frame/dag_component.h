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

#include "component/exp_flags.h"
#include "component/exp_vars.h"
#include "component/logger.h"
#include "component/proto_logger.h"
#include "component/tracker.h"

namespace dag_frame {

// Component type enumeration for DAG components.
enum class ComponentType {
  kExpFlags = 1,  // Experiment flags component.
  kLogger = 2,    // Logger component.
};

// DAG component manager for graph execution components.
// This class manages optional components like experiment flags, variables,
// tracker, logger, and proto logger that can be attached to a graph.
class DagComponent {
 public:
  DagComponent() = default;

  // Destructor that cleans up all allocated components.
  ~DagComponent() {
    if (exp_flags_)
      delete exp_flags_;
    if (exp_vars_)
      delete exp_vars_;
    if (tracker_)
      delete tracker_;
    if (logger_)
      delete logger_;
    if (proto_logger_)
      delete proto_logger_;
  }

  // Clears all components for reuse.
  // Calls Clear() on each allocated component.
  void Clear() {
    if (exp_flags_)
      exp_flags_->Clear();
    if (exp_vars_)
      exp_vars_->Clear();
    if (tracker_)
      tracker_->Clear();
    if (logger_)
      logger_->Clear();
    if (proto_logger_)
      proto_logger_->Clear();
  }

  // Installs components with variadic arguments.
  //
  // Template Parameters:
  //   Targs: Argument types to forward to component installation.
  //
  // Args:
  //   component: The component type to install.
  //   args: Arguments to forward to the installation.
  //
  // Returns:
  //   True if installation succeeded, false otherwise.
  template <typename... Targs>
  bool Install(const ComponentType& component, Targs&&... args) {
    if (!Install(component))
      return false;
    return Install(std::forward<Targs>(args)...);
  }

  // Installs a component by type.
  //
  // Args:
  //   component: The component type to install.
  //
  // Returns:
  //   True (always succeeds).
  bool Install(const ComponentType& component) {
    LOG(ERROR) << "Install " << static_cast<int>(component);
    return true;
  }

  // Installs experiment flags component.
  //
  // Args:
  //   constructor: Function to construct the experiment flags instance.
  void InstallExpFlags(const std::function<void*()>& constructor) {
    if (!exp_flags_)
      exp_flags_ = static_cast<ExpFlagsBase*>(constructor());
  }

  // Returns the experiment flags as the specified type.
  //
  // Template Parameters:
  //   T: The experiment flags type.
  //
  // Returns:
  //   Pointer to the experiment flags.
  template <typename T>
  T* GetExpFlags() {
    return static_cast<T*>(exp_flags_);
  }

  // Installs experiment variables component.
  //
  // Args:
  //   constructor: Function to construct the experiment variables instance.
  void InstallExpVars(const std::function<void*()>& constructor) {
    if (!exp_vars_)
      exp_vars_ = static_cast<ExpVarsBase*>(constructor());
  }

  // Returns the experiment variables as the specified type.
  //
  // Template Parameters:
  //   T: The experiment variables type.
  //
  // Returns:
  //   Pointer to the experiment variables.
  template <typename T>
  T* GetExpVars() {
    return static_cast<T*>(exp_vars_);
  }

  // Installs tracker component.
  //
  // Args:
  //   constructor: Function to construct the tracker instance.
  void InstallTracker(const std::function<void*()>& constructor) {
    if (!tracker_)
      tracker_ = static_cast<TrackerBase*>(constructor());
  }

  // Returns the tracker as the specified type.
  //
  // Template Parameters:
  //   T: The tracker type.
  //
  // Returns:
  //   Pointer to the tracker.
  template <typename T>
  T* GetTracker() {
    return static_cast<T*>(tracker_);
  }

  // Returns the base tracker pointer.
  //
  // Returns:
  //   Pointer to the base tracker.
  TrackerBase* GetBaseTracker() { return tracker_; }

  // Installs logger component.
  void InstallLogger() { logger_ = new Logger(); }

  // Returns the logger pointer.
  //
  // Returns:
  //   Pointer to the logger.
  Logger* GetLogger() { return logger_; }

  // Installs proto logger component with the given constructor and options.
  //
  // Args:
  //   constructor: Function to construct the proto logger instance.
  //   option: The proto logger configuration options.
  void InstallProtoLogger(const std::function<void*()>& constructor,
                          const ProtoLoggerOption& option) {
    if (!proto_logger_)
      proto_logger_ = new ProtoLogger(constructor, option);
  }

  // Returns the proto logger pointer.
  //
  // Returns:
  //   Pointer to the proto logger.
  ProtoLogger* GetProtoLogger() { return proto_logger_; }

 private:
  // Experiment flags component.
  ExpFlagsBase* exp_flags_ = nullptr;

  // Experiment variables component.
  ExpVarsBase* exp_vars_ = nullptr;

  // Tracker component for execution metrics.
  TrackerBase* tracker_ = nullptr;

  // Logger component for node execution logging.
  Logger* logger_ = nullptr;

  // Proto logger component for structured logging.
  ProtoLogger* proto_logger_ = nullptr;
};

// Macro to get DAG component from a context.
#define GET_DAG_COMPONENT(c) ((c)->GetGraphData<dag_frame::DagComponent>())

// Macro to dereference DAG component from a context.
#define DAG_COMPONENT(c) (*(c)->GetGraphData<dag_frame::DagComponent>())

// Import class for accessing DAG component from external code.
// This class provides a convenient interface for accessing graph data.
class DagComponentImport {
 public:
  DagComponentImport() = default;

  // Constructs with the given graph data pointer.
  //
  // Args:
  //   p: Pointer to the graph data.
  explicit DagComponentImport(void* p) : graph_data_(p) {}

  // Returns the graph data as the specified type.
  //
  // Template Parameters:
  //   TGraphData: The graph data type.
  //
  // Returns:
  //   Pointer to the graph data.
  template <typename TGraphData>
  TGraphData* GetGraphData() const {
    return static_cast<TGraphData*>(graph_data_);
  }

  // Sets the graph component pointer.
  //
  // Args:
  //   p: Pointer to the graph component.
  void SetGraphComponent(void* p) { graph_data_ = p; }

 private:
  // Pointer to the graph data.
  mutable void* graph_data_ = nullptr;
};

}  // namespace dag_frame
