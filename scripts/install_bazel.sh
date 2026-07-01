#!/bin/bash
# Bazel 安装脚本（适用于 Linux）
# 推荐使用 Bazelisk — Bazel 官方版本管理器，自动下载项目所需的 Bazel 版本

set -e

echo "=== DagFrame Bazel 安装脚本 ==="

INSTALL_METHOD="bazelisk"

# 检测操作系统
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
else
    echo "无法检测操作系统类型"
    OS="unknown"
fi

# 检测架构
ARCH=$(uname -m)
case $ARCH in
    x86_64)  BAZELISK_ARCH="amd64" ;;
    aarch64) BAZELISK_ARCH="arm64" ;;
    *)
        echo "不支持的架构: $ARCH"
        exit 1
        ;;
esac

install_bazelisk() {
    echo "正在安装 Bazelisk (${BAZELISK_ARCH})..."
    curl -LO "https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-${BAZELISK_ARCH}"
    chmod +x "bazelisk-linux-${BAZELISK_ARCH}"
    sudo mv "bazelisk-linux-${BAZELISK_ARCH}" /usr/local/bin/bazel
    echo "已安装 Bazelisk 作为 bazel 命令"
}

install_jdk() {
    echo "检查 JDK..."
    if command -v java &>/dev/null; then
        echo "JDK 已安装: $(java -version 2>&1 | head -1)"
        return
    fi

    echo "正在安装 JDK..."
    case $OS in
        ubuntu|debian)
            sudo apt update
            sudo apt install -y default-jdk
            ;;
        centos|rhel|alinux|alios)
            sudo yum install -y java-11-openjdk
            ;;
        fedora)
            sudo dnf install -y java-11-openjdk
            ;;
        *)
            echo "警告: 无法自动安装 JDK，请手动安装"
            ;;
    esac
}

install_build_deps() {
    echo "检查构建依赖 (C++ 编译器、python3)..."
    case $OS in
        ubuntu|debian)
            sudo apt update
            sudo apt install -y build-essential python3 curl
            ;;
        centos|rhel|alinux|alios)
            sudo yum groupinstall -y "Development Tools"
            sudo yum install -y python3 curl
            ;;
        fedora)
            sudo dnf groupinstall -y "Development Tools"
            sudo dnf install -y python3 curl
            ;;
        *)
            echo "警告: 无法自动安装构建依赖，请确保已安装 C++ 编译器和 python3"
            ;;
    esac
}

# 执行安装
install_build_deps
install_jdk
install_bazelisk

# 验证安装
echo ""
echo "验证 Bazel 安装..."
bazel --version

echo ""
echo "=== 安装完成 ==="
echo ""
echo "现在可以运行以下命令构建项目："
echo "  bazel build //..."
echo ""
echo "运行测试："
echo "  bazel test //..."
echo ""
