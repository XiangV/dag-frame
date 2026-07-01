# cmake/dep.cmake
# 第三方库依赖查找和配置

# ========== 查找 Threads ==========
find_package(Threads REQUIRED)

# ========== 添加 gflags 依赖 ==========
find_package(gflags REQUIRED)
if(gflags_FOUND)
    message(STATUS "gflags found")
    # gflags different versions provide different imported target names.
    # Determine the correct target name for linking.
    if(TARGET gflags::gflags)
        set(GFLAGS_TARGET "gflags::gflags")
    elseif(TARGET gflags)
        set(GFLAGS_TARGET "gflags")
    else()
        # Fallback to variables
        set(GFLAGS_TARGET "${gflags_LIBRARIES}")
    endif()
    message(STATUS "gflags target: ${GFLAGS_TARGET}")
else()
    message(FATAL_ERROR "gflags not found!")
endif()

# ========== 添加 glog 依赖 ==========
find_package(glog REQUIRED)
if(glog_FOUND)
    message(STATUS "glog found")
else()
    message(FATAL_ERROR "glog not found!")
endif()

# ========== 添加 Google Test 依赖 ==========
find_package(GTest REQUIRED)
if(GTest_FOUND)
    message(STATUS "Google Test found")
else()
    message(FATAL_ERROR "Google Test not found!")
endif()

# ========== 添加 TBB 依赖 ==========
find_package(TBB REQUIRED)
if(TBB_FOUND)
    message(STATUS "TBB found")
else()
    message(FATAL_ERROR "TBB not found!")
endif()

# ========== 添加 Protobuf 依赖 ==========
find_package(Protobuf REQUIRED)
if(Protobuf_FOUND)
    message(STATUS "Protobuf version: ${Protobuf_VERSION}")
else()
    message(FATAL_ERROR "Protobuf not found!")
endif()