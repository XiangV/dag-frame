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

#include "frame/dag_component.h"
#include "example/component/exp_flags_example.h"
#include "example/component/exp_vars_example.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Tests DagComponent default construction.
TEST(DagComponentTest, DefaultConstruction) {
  DagComponent component;

  // All components should be null initially.
  EXPECT_EQ(nullptr, component.GetExpFlags<ExpFlagsBase>());
  EXPECT_EQ(nullptr, component.GetExpVars<ExpVarsBase>());
  EXPECT_EQ(nullptr, component.GetBaseTracker());
  EXPECT_EQ(nullptr, component.GetLogger());
  EXPECT_EQ(nullptr, component.GetProtoLogger());
}

// Tests DagComponent Install method.
TEST(DagComponentTest, Install) {
  DagComponent component;

  // Install component by type.
  EXPECT_TRUE(component.Install(ComponentType::kExpFlags));
  EXPECT_TRUE(component.Install(ComponentType::kLogger));
}

// Tests DagComponent InstallExpFlags.
TEST(DagComponentTest, InstallExpFlags) {
  DagComponent component;

  // Initially null.
  EXPECT_EQ(nullptr, component.GetExpFlags<ExpFlagsBase>());

  // Install experiment flags with a concrete implementation.
  component.InstallExpFlags([]() -> void* {
    return new dag_frame::example::DagExpFlags();
  });

  // Should now be non-null.
  EXPECT_NE(nullptr, component.GetExpFlags<ExpFlagsBase>());
}

// Tests DagComponent InstallExpVars.
TEST(DagComponentTest, InstallExpVars) {
  DagComponent component;

  // Initially null.
  EXPECT_EQ(nullptr, component.GetExpVars<ExpVarsBase>());

  // Install experiment variables with a concrete implementation.
  component.InstallExpVars([]() -> void* {
    return new dag_frame::example::DagExpVars();
  });

  // Should now be non-null.
  EXPECT_NE(nullptr, component.GetExpVars<ExpVarsBase>());
}

// Tests DagComponent InstallTracker.
TEST(DagComponentTest, InstallTracker) {
  DagComponent component;

  // Install tracker with a mock implementation.
  component.InstallTracker([]() -> void* {
    return nullptr;  // Mock: return nullptr for testing
  });

  TrackerBase* tracker = component.GetBaseTracker();
  EXPECT_EQ(nullptr, tracker);
}

// Tests DagComponent InstallLogger.
TEST(DagComponentTest, InstallLogger) {
  DagComponent component;

  // Install logger.
  component.InstallLogger();

  Logger* logger = component.GetLogger();
  EXPECT_NE(nullptr, logger);

  // Logger is owned by DagComponent, don't delete.
}

// Note: InstallProtoLogger test skipped due to protobuf namespace issues in proto_logger.h

// Tests DagComponent Clear method.
TEST(DagComponentTest, Clear) {
  DagComponent component;

  // Install logger component.
  component.InstallLogger();

  // Clear components.
  component.Clear();

  // Logger should still exist.
  EXPECT_NE(nullptr, component.GetLogger());
}

// Tests DagComponent destructor.
TEST(DagComponentTest, Destructor) {
  DagComponent* component = new DagComponent();

  // Install logger component.
  component->InstallLogger();

  // Destructor should clean up all components.
  delete component;
}

// Tests DagComponentImport.
TEST(DagComponentImportTest, BasicUsage) {
  DagComponentImport import;

  // Initially null.
  EXPECT_EQ(nullptr, import.GetGraphData<void>());

  // Set graph component.
  void* mock_data = reinterpret_cast<void*>(0x1234);
  import.SetGraphComponent(mock_data);

  EXPECT_EQ(mock_data, import.GetGraphData<void>());
}

// Tests DagComponentImport with constructor.
TEST(DagComponentImportTest, ConstructorWithGraphData) {
  void* mock_data = reinterpret_cast<void*>(0x5678);
  DagComponentImport import(mock_data);

  EXPECT_EQ(mock_data, import.GetGraphData<void>());
}

// Tests DagComponentImport with typed graph data.
TEST(DagComponentImportTest, TypedGraphData) {
  struct MockGraphData {
    int value = 42;
  };

  MockGraphData mock_data;
  DagComponentImport import(&mock_data);

  MockGraphData* retrieved = import.GetGraphData<MockGraphData>();
  EXPECT_EQ(&mock_data, retrieved);
  EXPECT_EQ(42, retrieved->value);
}

}  // namespace dag_frame
