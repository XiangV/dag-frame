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

#include "test/core/test_node_def.h"

#include "glog/logging.h"
#include "gtest/gtest.h"

namespace dag_frame {

// Registers test nodes for DAG execution.
REGISTER_NODE(ANode, a).Output("b", "int").Attr("type", true);

REGISTER_NODE(EndNode, b).Input("a", "int").Attr("type", 8);

REGISTER_NODE(AsyncProcessNode, c).Input("a", "int").Output("b", "int").Attr("type", 1.2);

REGISTER_NODE(AsyncProcessNode, d).Input("a", "int").Output("b", "int").Attr("type", 1.2);

REGISTER_NODE(FNode, f).Input("a", "int", true).Input("b", "int", true).Attr("type", "hello");

REGISTER_NODE(PartitionTestNode, p)
    .Input("a", "int", false)
    .Output("b", "int")
    .Attr("partition_num", 3);

REGISTER_NODE(EndNode, g).Input("a", "int", false).Attr("type", 8);

}  // namespace dag_frame
