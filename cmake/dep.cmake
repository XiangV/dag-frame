# cmake/dep.cmake
# 第三方库依赖查找和配置
#
# 策略：优先使用 find_package 查找系统中已安装的依赖；
#       当本地找不到时，使用 CMake 内置的 FetchContent 从源码下载并构建，
#       下载内容缓存在本地目录（默认 <源码根>/third_party），可跨构建复用。

include(FetchContent)

# 确保所有静态库以位置无关代码（-fPIC）编译，避免链接进共享库时报
# relocation R_X86_64_32 错误（某个 FetchContent 子项目可能会将
# BUILD_SHARED_LIBS 置为 ON，使父项目的 add_library 默认构建 .so）。
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "" FORCE)

# ========== FetchContent 下载缓存目录 ==========
# 允许通过 -DDAGFRAME_DEPS_DIR=/path 覆盖；默认放到源码树下的 third_party，
# 这样多个构建目录可以共享同一份下载，避免重复拉取。
if(NOT DEFINED DAGFRAME_DEPS_DIR)
    set(DAGFRAME_DEPS_DIR "${CMAKE_SOURCE_DIR}/third_party")
endif()
set(FETCHCONTENT_BASE_DIR "${DAGFRAME_DEPS_DIR}")
message(STATUS "Third-party dependencies dir: ${FETCHCONTENT_BASE_DIR}")

# 允许用户强制全部走源码下载（跳过 find_package），用于验证或离线定版
option(DAGFRAME_FORCE_FETCH_DEPS "Always build third-party deps from source via FetchContent" OFF)

# ========== 依赖版本 ==========
set(DEP_GFLAGS_TAG      "v2.2.2")
set(DEP_GLOG_TAG        "v0.6.0")
set(DEP_GTEST_TAG       "v1.14.0")
set(DEP_TBB_TAG         "v2021.11.0")
set(DEP_PROTOBUF_TAG    "v3.21.12")   # 3.21.x 无需 Abseil，源码自包含，便于 FetchContent

# ========== 本地已有源码则优先复用（否则再下载） ==========
# 若 third_party 下已存在某依赖的源码目录（判据：目录内含 CMakeLists.txt），
# 则通过 CMake 官方变量 FETCHCONTENT_SOURCE_DIR_<NAME> 指向它 —— 之后
# FetchContent_MakeAvailable 会直接使用该本地源码、跳过 GIT 下载。
# 说明：CMake 无法在「编译失败后」自动回退去下载（依赖的编译发生在 build 阶段，
#       而 FetchContent 在 configure 阶段执行，子项目编译失败会直接中止构建）。
#       因此这里的判据是「本地源码目录是否存在且为有效 CMake 工程」；若本地源码
#       损坏/编译不过，请删除对应目录后重新配置，即会自动改为下载。
# 用法：_dagframe_prefer_local_source(<FetchContentName> <candidate_dir> [<candidate_dir> ...])
macro(_dagframe_prefer_local_source _fc_name)
    string(TOUPPER "${_fc_name}" _fc_upper)
    if(NOT FETCHCONTENT_SOURCE_DIR_${_fc_upper})
        foreach(_cand ${ARGN})
            if(EXISTS "${_cand}/CMakeLists.txt")
                message(STATUS "${_fc_name}: 使用已存在的本地源码 ${_cand}（跳过下载）")
                set(FETCHCONTENT_SOURCE_DIR_${_fc_upper} "${_cand}")
                break()
            endif()
        endforeach()
    endif()
endmacro()

# ========== 查找 Threads ==========
# 系统线程库，无需下载，始终 find_package。
find_package(Threads REQUIRED)

# ========== gflags ==========
if(NOT DAGFRAME_FORCE_FETCH_DEPS)
    find_package(gflags QUIET)
endif()
if(gflags_FOUND)
    message(STATUS "gflags found (system)")
else()
    message(STATUS "gflags not found, fetching ${DEP_GFLAGS_TAG} from source ...")
    # gflags 仅作为构建期内部依赖（见 CMakeLists.txt 中 dag_core 的 $<BUILD_INTERFACE:>），
    # 不进入 DagFrame 的安装导出，因此只需构建静态库，无需安装/导出自身。
    set(GFLAGS_BUILD_TESTING     OFF CACHE BOOL "" FORCE)
    set(GFLAGS_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(GFLAGS_BUILD_STATIC_LIBS ON  CACHE BOOL "" FORCE)
    _dagframe_prefer_local_source(gflags
        "${FETCHCONTENT_BASE_DIR}/gflags-src"
        "${FETCHCONTENT_BASE_DIR}/gflags")
    FetchContent_Declare(
        gflags
        GIT_REPOSITORY https://github.com/gflags/gflags.git
        GIT_TAG        ${DEP_GFLAGS_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(gflags)
endif()
# 不同版本的 gflags 提供不同的导入目标名，统一到 GFLAGS_TARGET。
if(TARGET gflags::gflags)
    set(GFLAGS_TARGET "gflags::gflags")
elseif(TARGET gflags)
    set(GFLAGS_TARGET "gflags")
else()
    set(GFLAGS_TARGET "${gflags_LIBRARIES}")
endif()
message(STATUS "gflags target: ${GFLAGS_TARGET}")

# ========== glog ==========
if(NOT DAGFRAME_FORCE_FETCH_DEPS)
    find_package(glog QUIET)
endif()
if(glog_FOUND)
    message(STATUS "glog found (system)")
else()
    message(STATUS "glog not found, fetching ${DEP_GLOG_TAG} from source ...")
    set(WITH_GTEST OFF CACHE BOOL "" FORCE)
    set(WITH_GFLAGS OFF CACHE BOOL "" FORCE)  # 避免与上面的 gflags 目标产生 find_package 冲突
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    _dagframe_prefer_local_source(glog
        "${FETCHCONTENT_BASE_DIR}/glog-src"
        "${FETCHCONTENT_BASE_DIR}/glog")
    FetchContent_Declare(
        glog
        GIT_REPOSITORY https://github.com/google/glog.git
        GIT_TAG        ${DEP_GLOG_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glog)
endif()

# ========== Google Test ==========
if(NOT DAGFRAME_FORCE_FETCH_DEPS)
    find_package(GTest QUIET)
endif()
if(GTest_FOUND)
    message(STATUS "Google Test found (system)")
else()
    message(STATUS "Google Test not found, fetching ${DEP_GTEST_TAG} from source ...")
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    # Windows 上使运行库与主工程一致
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    _dagframe_prefer_local_source(googletest
        "${FETCHCONTENT_BASE_DIR}/googletest-src"
        "${FETCHCONTENT_BASE_DIR}/googletest")
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        ${DEP_GTEST_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()

# ========== TBB ==========
if(NOT DAGFRAME_FORCE_FETCH_DEPS)
    find_package(TBB QUIET)
endif()
if(TBB_FOUND)
    message(STATUS "TBB found (system)")
else()
    message(STATUS "TBB not found, fetching ${DEP_TBB_TAG} from source ...")
    set(TBB_TEST OFF CACHE BOOL "" FORCE)
    set(TBB_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(TBBMALLOC_BUILD OFF CACHE BOOL "" FORCE)
    _dagframe_prefer_local_source(TBB
        "${FETCHCONTENT_BASE_DIR}/tbb-src"
        "${FETCHCONTENT_BASE_DIR}/TBB"
        "${FETCHCONTENT_BASE_DIR}/oneTBB")
    FetchContent_Declare(
        TBB
        GIT_REPOSITORY https://github.com/oneapi-src/oneTBB.git
        GIT_TAG        ${DEP_TBB_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(TBB)
endif()

# ========== Protobuf ==========
if(NOT DAGFRAME_FORCE_FETCH_DEPS)
    find_package(Protobuf QUIET)
endif()
if(Protobuf_FOUND)
    message(STATUS "Protobuf found (system), version: ${Protobuf_VERSION}")
else()
    message(STATUS "Protobuf not found, fetching ${DEP_PROTOBUF_TAG} from source ...")
    set(protobuf_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(protobuf_BUILD_PROTOC_BINARIES ON CACHE BOOL "" FORCE)
    # 必须开启安装：make install 时需要 protobuf 把自身的 config 包与库一并装到
    # 安装前缀，DagFrameConfig 里的 find_dependency(Protobuf) 才能在下游解析到，
    # 同时满足 install(EXPORT) 对 protobuf::libprotobuf 的跨导出集引用。
    set(protobuf_INSTALL ON CACHE BOOL "" FORCE)
    set(protobuf_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    _dagframe_prefer_local_source(protobuf
        "${FETCHCONTENT_BASE_DIR}/protobuf-src"
        "${FETCHCONTENT_BASE_DIR}/protobuf")
    FetchContent_Declare(
        protobuf
        GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
        GIT_TAG        ${DEP_PROTOBUF_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(protobuf)
endif()
