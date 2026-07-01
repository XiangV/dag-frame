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

#include "core/status.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Tests StatusCode enum values.
TEST(StatusCodeTest, EnumValues) {
  EXPECT_EQ(0, static_cast<int>(StatusCode::kOk));
  EXPECT_EQ(1, static_cast<int>(StatusCode::kNoInput));
  EXPECT_EQ(2, static_cast<int>(StatusCode::kNoAttr));
  EXPECT_EQ(3, static_cast<int>(StatusCode::kNoOutput));
}

// Tests Status default construction.
TEST(StatusTest, DefaultConstruction) {
  Status status;

  EXPECT_EQ(StatusCode::kOk, status.code);
  EXPECT_TRUE(status.reason.empty());
}

// Tests Status with custom values.
TEST(StatusTest, CustomValues) {
  Status status;
  status.code = StatusCode::kNoInput;
  status.reason = "Input not found";

  EXPECT_EQ(StatusCode::kNoInput, status.code);
  EXPECT_EQ("Input not found", status.reason);
}

// Tests Status equality.
TEST(StatusTest, Equality) {
  Status status1;
  Status status2;

  // Default statuses are equal.
  EXPECT_EQ(status1.code, status2.code);
  EXPECT_EQ(status1.reason, status2.reason);

  // Set same values.
  status1.code = StatusCode::kNoAttr;
  status1.reason = "Attribute missing";
  status2.code = StatusCode::kNoAttr;
  status2.reason = "Attribute missing";

  EXPECT_EQ(status1.code, status2.code);
  EXPECT_EQ(status1.reason, status2.reason);
}

// Tests Status with different error codes.
TEST(StatusTest, DifferentErrorCodes) {
  Status status1;
  Status status2;

  status1.code = StatusCode::kOk;
  status2.code = StatusCode::kNoOutput;

  EXPECT_NE(status1.code, status2.code);
}

// Tests Status reason string operations.
TEST(StatusTest, ReasonString) {
  Status status;

  // Empty reason.
  EXPECT_TRUE(status.reason.empty());

  // Set reason.
  status.reason = "Test error message";
  EXPECT_FALSE(status.reason.empty());
  EXPECT_EQ("Test error message", status.reason);

  // Append to reason.
  status.reason += " - additional info";
  EXPECT_EQ("Test error message - additional info", status.reason);
}

}  // namespace dag_frame
