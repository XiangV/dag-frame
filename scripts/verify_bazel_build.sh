#!/bin/bash
# Bazel 构建验证脚本

set -e

echo "=== DagFrame Bazel 构建验证 ==="
echo ""

# 检查 Bazel 是否安装
if ! command -v bazel &> /dev/null; then
    echo "错误：未找到 Bazel"
    echo ""
    echo "请先安装 Bazel："
    echo "  1. 运行 ./scripts/install_bazel.sh"
    echo "  2. 或访问 https://bazel.build/install 手动安装"
    exit 1
fi

echo "✓ Bazel 已安装：$(bazel --version)"
echo ""

# 检查 WORKSPACE 文件
if [ ! -f "WORKSPACE" ]; then
    echo "错误：未找到 WORKSPACE 文件"
    exit 1
fi
echo "✓ WORKSPACE 文件存在"

# 检查 BUILD 文件
if [ ! -f "BUILD.bazel" ]; then
    echo "错误：未找到 BUILD.bazel 文件"
    exit 1
fi
echo "✓ BUILD.bazel 文件存在"

# 检查 .bazelrc 文件
if [ ! -f ".bazelrc" ]; then
    echo "警告：未找到 .bazelrc 文件，将使用默认配置"
else
    echo "✓ .bazelrc 文件存在"
fi

echo ""
echo "=== 测试构建配置 ==="
echo ""

# 查询依赖（不实际构建）
echo "正在分析项目结构..."
if bazel query 'deps(//:dag_core)' > /dev/null 2>&1; then
    echo "✓ 项目结构分析成功"
else
    echo "✗ 项目结构分析失败"
    echo "请检查 BUILD.bazel 文件配置"
    exit 1
fi

echo ""
echo "=== 主要构建目标 ==="
echo ""
echo "核心库:"
echo "  bazel build //:dag_core"
echo "  bazel build //:dag_frame"
echo "  bazel build //:dag_util"
echo ""
echo "测试:"
echo "  bazel test //:dag_core_test"
echo "  bazel test //:dag_frame_test"
echo "  bazel test //..."
echo ""
echo "示例:"
echo "  bazel build //:example_dag_frame"
echo "  bazel build //:example_components"
echo ""

echo "=== C++ 标准切换 ==="
echo ""
echo "C++17 (默认):"
echo "  bazel build //..."
echo ""
echo "C++20:"
echo "  bazel build --config=c++20 //..."
echo ""

echo "=== 验证完成 ==="
echo ""
echo "提示："
echo "  - 首次构建会下载依赖，可能需要较长时间"
echo "  - 后续构建会使用缓存，速度更快"
echo "  - 使用 'bazel clean' 清理构建缓存"
echo ""
