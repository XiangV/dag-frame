cmake_minimum_required(VERSION 3.14)  # FetchContent_MakeAvailable 需要 3.14+
project(DagFrame VERSION 1.0.0)

# 1. 启用测试功能 (必须放在项目根目录或测试子目录)
enable_testing()

set(CMAKE_VERBOSE_MAKEFILE ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)

# 覆盖率编译选项
option(ENABLE_COVERAGE "Enable coverage reporting (gcov/lcov)" OFF)
if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        message(STATUS "Enabling coverage flags")
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    endif()
endif()

# 设置编译选项
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -fno-omit-frame-pointer")
endif()

# ========== 引入第三方库依赖 ==========
include(cmake/dep.cmake)

# 添加构建目录到包含路径
include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${CMAKE_CURRENT_BINARY_DIR}/core)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 定义头文件目录
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/component
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/frame
    ${CMAKE_CURRENT_SOURCE_DIR}/util
    ${CMAKE_CURRENT_SOURCE_DIR}/test
)

# 核心库源文件（不包含 proto 文件）
set(CORE_SOURCES
    core/dag_schema_dict.cc
    core/graph.cc
    core/node.cc
    core/node_context.cc
    core/op/op_base.cc
    core/rank_list.h
    core/status.h
    core/op/op_manager.h
    core/op/dynamic_creater.h
    core/op/op_base.h
    core/node.h
    core/node_context.h
    core/graph.h
    core/dag_schema_dict.h
)

# 框架库源文件
set(FRAME_SOURCES
    frame/dag_frame.cc
    frame/dag_frame.h
    frame/dag_frame_option.h
    frame/dag_component.h
)

# 工具库源文件
set(UTIL_SOURCES
    util/thread_pool.cc
    util/timer.h
    util/timestamp.cc
    util/job_waiter.cc
    util/random.cc
    util/strings.cc
)

# ========== 创建核心库并生成 protobuf 代码 ==========
# 注意：protobuf_generate() 只在 find_package(Protobuf) 或 protobuf 安装后的 config
# 包中提供；当 protobuf 以源码方式（FetchContent）构建时该函数并不存在。为同时兼容
# 「系统已安装」和「源码下载」两种模式，这里统一改用 protobuf::protoc + add_custom_command
# 手动生成（与本文件中其他 .proto 的处理方式一致）。
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/core)
add_custom_command(
    OUTPUT
        ${CMAKE_CURRENT_BINARY_DIR}/core/dag_schema.pb.cc
        ${CMAKE_CURRENT_BINARY_DIR}/core/dag_schema.pb.h
        ${CMAKE_CURRENT_BINARY_DIR}/core/node_def.pb.cc
        ${CMAKE_CURRENT_BINARY_DIR}/core/node_def.pb.h
    COMMAND protobuf::protoc
    ARGS
        --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
        --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/core/dag_schema.proto
        ${CMAKE_CURRENT_SOURCE_DIR}/core/node_def.proto
    DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/core/dag_schema.proto
        ${CMAKE_CURRENT_SOURCE_DIR}/core/node_def.proto
    COMMENT "Generating C++ code from core proto files"
    VERBATIM
)

add_library(dag_core ${CORE_SOURCES}
    ${CMAKE_CURRENT_BINARY_DIR}/core/dag_schema.pb.cc
    ${CMAKE_CURRENT_BINARY_DIR}/core/node_def.pb.cc
)

# ========== 链接库（添加 gflags、glog 和 TBB）==========
# gflags 仅在实现文件（core/dag_schema_dict.cc 及本项目的 test/benchmark）中使用，不出现在
# 任何对外头文件里；同时 gflags 的安装会产生「命名空间 + 非命名空间」两个导出集，若把它带入
# DagFrame 的导出接口，install(EXPORT) 无法确定其导出名而报错。因此用 $<BUILD_INTERFACE:> 限定：
# 构建树内（本项目的 test/example/benchmark 通过链接 dag_core 透传 gflags 的头文件与链接）可用，
# 但不进入安装后的导出接口 —— 既修复源码下载模式下的导出问题，又保持项目自身可编译。
# glog/TBB/protobuf 出现在公共头文件中，保持 PUBLIC（各自只有单一导出集，下游 find_dependency 可解析）。
target_link_libraries(dag_core
    PUBLIC
        dag_util
        protobuf::libprotobuf
        glog::glog
        TBB::tbb
        Threads::Threads
        $<BUILD_INTERFACE:${GFLAGS_TARGET}>
)

target_include_directories(dag_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include/dagframe>
)

# 创建框架库
add_library(dag_frame ${FRAME_SOURCES})
target_link_libraries(dag_frame dag_core dag_util)

target_include_directories(dag_frame PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include/dagframe>
)

# 创建工具库
add_library(dag_util ${UTIL_SOURCES})
target_link_libraries(dag_util Threads::Threads protobuf::libprotobuf)

target_include_directories(dag_util PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include/dagframe>
)

# 将 C++17 作为公共编译特性导出，使下游 find_package(DagFrame) 后无需手动设置标准，
# 头文件（含 protobuf/abseil）也能以正确的标准编译。
target_compile_features(dag_core PUBLIC cxx_std_17)
target_compile_features(dag_frame PUBLIC cxx_std_17)
target_compile_features(dag_util PUBLIC cxx_std_17)

# 确保输出目录存在
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/example/component)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/test/component)

# 手动调用 protoc 生成代码
add_custom_command(
    OUTPUT
        ${CMAKE_CURRENT_BINARY_DIR}/example/component/example_log.pb.cc
        ${CMAKE_CURRENT_BINARY_DIR}/example/component/example_log.pb.h
    COMMAND protobuf::protoc
    ARGS
        --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
        --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/example/component/example_log.proto
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/example/component/example_log.proto
    COMMENT "Generating C++ code from example_log.proto"
    VERBATIM
)

# 为 test/component 生成 protobuf 代码
add_custom_command(
    OUTPUT
        ${CMAKE_CURRENT_BINARY_DIR}/test/component/example_log.pb.cc
        ${CMAKE_CURRENT_BINARY_DIR}/test/component/example_log.pb.h
    COMMAND protobuf::protoc
    ARGS
        --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
        --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/test/component/example_log.proto
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test/component/example_log.proto
    COMMENT "Generating C++ code from test/component/example_log.proto"
    VERBATIM
)

# 创建普通库，包含生成的 .pb.cc 文件
add_library(component_proto
    ${CMAKE_CURRENT_BINARY_DIR}/example/component/example_log.pb.cc
    ${CMAKE_CURRENT_BINARY_DIR}/example/component/example_log.pb.h
)

# 设置包含目录，让依赖此库的目标能找到生成的头文件
target_include_directories(component_proto PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
)

# 链接 protobuf 库
target_link_libraries(component_proto
    protobuf::libprotobuf
)

# 创建 test component 库
add_library(test_component_proto
    ${CMAKE_CURRENT_BINARY_DIR}/test/component/example_log.pb.cc
    ${CMAKE_CURRENT_BINARY_DIR}/test/component/example_log.pb.h
)

target_include_directories(test_component_proto PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(test_component_proto
    protobuf::libprotobuf
)

# ========== 添加：为 example API 生成 protobuf 代码 ==========

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/example/api)
add_custom_command(
    OUTPUT
        ${CMAKE_CURRENT_BINARY_DIR}/example/api/example_service.pb.cc
        ${CMAKE_CURRENT_BINARY_DIR}/example/api/example_service.pb.h
    COMMAND protobuf::protoc
    ARGS
        --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
        --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/example/api/example_service.proto
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/example/api/example_service.proto
    COMMENT "Generating C++ code from example_service.proto"
    VERBATIM
)

add_library(example_proto
    ${CMAKE_CURRENT_BINARY_DIR}/example/api/example_service.pb.cc
    ${CMAKE_CURRENT_BINARY_DIR}/example/api/example_service.pb.h
)
target_include_directories(example_proto PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(example_proto
    protobuf::libprotobuf
)

# 将生成的 protobuf 文件添加到构建目录的包含路径
include_directories(${CMAKE_CURRENT_BINARY_DIR}/example/api)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/test/component)

# 示例节点源文件
set(EXAMPLE_NODE_SOURCES
    example/node/a_node.cc
    example/node/a_node.h
    example/node/end_node.cc
    example/node/end_node.h
    example/node/example_async_node.cc
    example/node/example_async_node.h
    example/node/example_node.cc
    example/node/example_node.h
    example/node/f_node.cc
    example/node/f_node.h
)

# 示例操作源文件
set(EXAMPLE_OP_SOURCES
    example/op/op_example.cc
    example/op/op_example.h
)

# 示例操作源文件
set(EXAMPLE_DAG_FRAME_SOURCES
    example/graph/example_dag_frame.cc
    example/graph/example_dag_frame.h
)

# 示例组件源文件
set(EXAMPLE_COMPONENT_SOURCES
    example/component/exp_flags_example.cc
    example/component/exp_flags_example.h
    example/component/exp_vars_example.cc
    example/component/exp_vars_example.h
    example/component/tracker_example.h
)

# 创建示例组件库
add_library(example_components ${EXAMPLE_COMPONENT_SOURCES})
target_link_libraries(example_components dag_frame component_proto)

# 测试组件源文件（使用绝对路径）
set(TEST_COMPONENT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/component/exp_flags_example.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/test/component/exp_flags_example.h
    ${CMAKE_CURRENT_SOURCE_DIR}/test/component/exp_vars_example.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/test/component/exp_vars_example.h
    ${CMAKE_CURRENT_SOURCE_DIR}/test/component/tracker_example.h
)

# 创建测试组件库
add_library(test_components ${TEST_COMPONENT_SOURCES})
target_link_libraries(test_components dag_frame test_component_proto)

# 创建示例节点库
add_library(example_nodes ${EXAMPLE_NODE_SOURCES})
target_link_libraries(example_nodes dag_frame example_proto component_proto)

# 创建示例操作库
add_library(example_ops ${EXAMPLE_OP_SOURCES})
target_link_libraries(example_ops dag_frame example_proto component_proto)

# 示例操作库
add_library(example_dag_frame ${EXAMPLE_DAG_FRAME_SOURCES})
target_link_libraries(example_dag_frame dag_frame dag_core dag_util example_nodes example_ops example_components)

## 示例测试可执行文件
add_executable(example_binary_test example/example_binary_test.cc)
target_link_libraries(example_binary_test
            example_proto
            example_dag_frame
            example_components
            dag_frame
            dag_core
            dag_util
            GTest::gtest
            GTest::gtest_main)

add_executable(example_dag_frame_test example/example_dag_frame_test.cc)
target_compile_definitions(example_dag_frame_test PRIVATE
    EXAMPLE_DAG_SCHEMA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/example/graph/example_dag_schema.txt")
target_link_libraries(example_dag_frame_test
                          dag_frame
                          dag_core
                          dag_util
                          example_nodes
                          example_ops
                          example_dag_frame
                          example_components
                          GTest::gtest
                          GTest::gtest_main
                          GTest::gmock)

# 创建测试可执行文件
add_executable(dag_frame_test test/dag_frame_test.cc)
target_link_libraries(dag_frame_test
                          dag_frame
                          dag_core
                          dag_util
                          test_components
                          GTest::gtest
                          GTest::gmock
                          GTest::gtest_main)

add_executable(dag_frame_core_test test/frame/dag_frame_test.cc test/frame/dag_component_test.cc)
target_link_libraries(dag_frame_core_test
                          dag_frame
                          dag_core
                          dag_util
                          example_components
                          component_proto
                          GTest::gtest
                          GTest::gtest_main)

add_executable(dag_core_test
   test/core/graph_test.cc
   test/core/node_test.cc
   test/core/node_context_test.cc
   test/core/partition_node_test.cc
   test/core/rank_list_test.cc
   test/core/graph_node_test.cc
   test/core/common_test.cc
   test/core/test_node_def.cc
   test/core/op_test.cc
   test/core/status_test.cc
   test/core/dag_schema_dict_test.cc
)

target_link_libraries(dag_core_test
                dag_frame
                dag_core
                dag_util
                GTest::gtest
                GTest::gtest_main)

add_executable(thread_pool_test util/thread_pool_test.cc)
target_link_libraries(thread_pool_test dag_util Threads::Threads)

add_executable(lock_free_queue_test util/lock_free_queue_test.cc)
target_link_libraries(lock_free_queue_test Threads::Threads)

# 注册所有测试到 ctest
include(GoogleTest)
gtest_discover_tests(dag_core_test)
gtest_discover_tests(thread_pool_test)
gtest_discover_tests(dag_frame_test)
gtest_discover_tests(dag_frame_core_test)
gtest_discover_tests(example_binary_test)
gtest_discover_tests(example_dag_frame_test)

# ========== Benchmark ==========
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/benchmark)

# benchmark_nodes.cc contains REGISTER_NODE macros that create static variables.
# These must be compiled directly into each executable (not via a static library)
# to avoid the linker dropping unreferenced object files.
add_executable(binary_tree_benchmark
    benchmark/binary_tree_benchmark.cc benchmark/benchmark_nodes.cc)
target_link_libraries(binary_tree_benchmark
    dag_frame dag_core dag_util glog::glog)

add_executable(comprehensive_benchmark
    benchmark/comprehensive_benchmark.cc benchmark/benchmark_nodes.cc)
target_link_libraries(comprehensive_benchmark
    dag_frame dag_core dag_util
    GTest::gtest glog::glog)

# 安装规则
include(CMakePackageConfigHelpers)
install(TARGETS dag_core dag_frame dag_util
    EXPORT DagFrameTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

# 保留 component/ core/ frame/ util/ 子目录层级安装（去掉源目录末尾的 '/'），
# 使源码中 #include "core/graph.h"、"frame/dag_frame.h" 等在安装后仍可解析
# （INSTALL_INTERFACE 根为 include/dagframe）。
install(DIRECTORY base component core frame util
    DESTINATION include/dagframe
    FILES_MATCHING PATTERN "*.h"
)

install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/core/
    DESTINATION include/dagframe/core
    FILES_MATCHING PATTERN "*.pb.h"
)

install(EXPORT DagFrameTargets
    FILE DagFrameTargets.cmake
    NAMESPACE DagFrame::
    DESTINATION lib/cmake/DagFrame
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/DagFrameConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/DagFrameConfig.cmake
    INSTALL_DESTINATION lib/cmake/DagFrame
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/DagFrameConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# 安装 Config 和版本文件
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/DagFrameConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/DagFrameConfigVersion.cmake
    DESTINATION lib/cmake/DagFrame
)

# 输出构建信息
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
