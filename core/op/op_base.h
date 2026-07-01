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

#include <cstdint>
#include <string>
#include <unordered_map>

#include "core/op/dynamic_creater.h"

namespace dag_frame {

class NodeContext;

// Base class for all operators (ops) in the DAG framework.
// Operators are reusable components that perform specific operations on node data.
class OpBase {
  friend class Node;

 public:
  OpBase();
  virtual ~OpBase();

  // Returns the name of this operator.
  //
  // Returns:
  //   Const reference to the operator name.
  const std::string& Name() const { return op_name_; }

  // Sets the name of this operator.
  //
  // Args:
  //   name: The operator name.
  void SetName(const std::string& name) { op_name_ = name; }

  // Initializes the operator. Returns true if initialization succeeds.
  // Only successfully initialized operators will be registered.
  //
  // Args:
  //   context: The node execution context.
  //
  // Returns:
  //   True if initialization succeeds, false otherwise.
  virtual bool Init([[maybe_unused]] NodeContext* context) { return true; }

  // Registration rule for this operator. Returns true if the operator should be registered.
  //
  // Args:
  //   context: The node execution context.
  //
  // Returns:
  //   True if the operator should be registered, false otherwise.
  virtual bool RegistrationRule([[maybe_unused]] NodeContext* context) const { return true; }

  // Performs the operator's main work. Subclasses must implement this method.
  //
  // Args:
  //   context: The node execution context.
  //
  // Returns:
  //   True if execution succeeds, false otherwise.
  virtual bool DoWork(NodeContext* context) = 0;

  // Returns the debug level for logging.
  //
  // Returns:
  //   The debug level.
  int32_t DebugLevel() const { return debug_level_; }

  // Returns the operator type.
  //
  // Returns:
  //   The operator type.
  int32_t OpType() const { return op_type_; }

  // Prints debug information about the operator execution.
  //
  // Args:
  //   context: The node execution context.
  virtual void PrintDebugInfo([[maybe_unused]] NodeContext* context) {}

  // Returns the total execution count.
  //
  // Returns:
  //   The execution count.
  int32_t Counter() const { return counter_; }

  // Returns the total failed execution count.
  //
  // Returns:
  //   The failed execution count.
  int32_t FailedCounter() const { return failed_counter_; }

  // Returns the total execution time in microseconds.
  //
  // Returns:
  //   The execution time in microseconds.
  int64_t TimeCost() const { return cost_; }

 private:
  // Framework entry point for operator execution.
  bool do_work(NodeContext* context);

 protected:
  // Operator name.
  std::string op_name_;
  // Debug level for logging.
  int32_t debug_level_ = 0;
  // Operator type.
  int32_t op_type_ = -1;
  // Total execution count.
  int32_t counter_ = 0;
  // Total failed execution count.
  int32_t failed_counter_ = 0;
  // Total execution time in microseconds.
  int64_t cost_ = 0;
};

}  // namespace dag_frame
