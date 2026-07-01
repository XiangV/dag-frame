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

#include <cstdint>
#include "base/callback.h"
#include "frame/dag_component.h"
#include "frame/dag_frame.h"
#include "glog/logging.h"
#include "gtest/gtest.h"
#include "test/component/example_log.pb.h"
#include "test/component/exp_flags_example.h"
#include "test/component/exp_vars_example.h"
#include "test/component/tracker_example.h"
#include "test/test_graph.h"

namespace dag_frame {

// Simple test nodes for dag_frame_test executable.
class DagTestNodeA : public dag_frame::Node {
 public:
  explicit DagTestNodeA(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class DagTestNodeB : public dag_frame::Node {
 public:
  explicit DagTestNodeB(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class DagTestNodeC : public dag_frame::AsyncNode {
 public:
  explicit DagTestNodeC(const dag_frame::NodeConstruction& option) : dag_frame::AsyncNode(option) {}
  void AsyncDoWork(dag_frame::NodeContext* context, ::Callback done) const override { done(); }
};

class DagTestNodeD : public dag_frame::AsyncNode {
 public:
  explicit DagTestNodeD(const dag_frame::NodeConstruction& option) : dag_frame::AsyncNode(option) {}
  void AsyncDoWork(dag_frame::NodeContext* context, ::Callback done) const override { done(); }
};

class DagTestNodeF : public dag_frame::Node {
 public:
  explicit DagTestNodeF(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

class DagTestNodeG : public dag_frame::Node {
 public:
  explicit DagTestNodeG(const dag_frame::NodeConstruction& option) : dag_frame::Node(option) {}
  void DoWork(dag_frame::NodeContext* context) const override {}
};

// Register test nodes matching TestGraph topology.
REGISTER_NODE(DagTestNodeA, a).Output("b", "int");
REGISTER_NODE(DagTestNodeB, b).Input("a", "int", false);
REGISTER_NODE(DagTestNodeC, c).Input("a", "int", false).Output("b", "int");
REGISTER_NODE(DagTestNodeD, d).Input("a", "int", false).Output("b", "int");
REGISTER_NODE(DagTestNodeF, f).Input("a", "int", true).Input("b", "int", true);
REGISTER_NODE(DagTestNodeG, g).Input("a", "int", false);

// Test fixture for DagFrame testing with all components installed.
class DagFrameFullTest : public testing::Test {
 protected:
  void SetUp() override {
    option_.InstallGraphConstructor<TestGraph>();
    option_.InstallExpFlags<dag_frame::test::DagExpFlags>();
    option_.InstallExpVars<dag_frame::test::DagExpVars>();
    option_.InstallTracker<dag_frame::test::DagTracker>();
    option_.InstallLogger();
    dag_frame::ProtoLoggerOption proto_logger_option;
    option_.InstallProtoLogger<::dag::ExampleLog>(proto_logger_option);
    option_.graph_num_ = 4;
    option_.thread_num_ = 10;
  }

  DagFrameOption option_;
};

// Tests DagFrame Build and Destroy lifecycle with all components.
TEST_F(DagFrameFullTest, BuildAndDestroy) {
  DagFrame frame;
  ASSERT_NO_THROW(frame.Build(option_));
  ASSERT_NO_THROW(frame.Destroy());
}

// Tests DagFrame Execute with all components installed.
TEST_F(DagFrameFullTest, ExecuteWithComponents) {
  DagFrame frame;
  frame.Build(option_);

  int32_t ret = frame.Execute(0);
  EXPECT_EQ(static_cast<int32_t>(ExecuteCode::kSuccess), ret);

  frame.Destroy();
}

// Tests that multiple sequential executions work correctly with components.
TEST_F(DagFrameFullTest, MultipleExecutions) {
  DagFrame frame;
  frame.Build(option_);

  for (int i = 0; i < 3; ++i) {
    int32_t ret = frame.Execute(0);
    EXPECT_EQ(static_cast<int32_t>(ExecuteCode::kSuccess), ret);
  }

  frame.Destroy();
}

}  // namespace dag_frame
