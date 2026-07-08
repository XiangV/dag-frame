#!/bin/bash
# Bazel 安装脚本（适用于 Linux）
# 推荐使用 Bazelisk — Bazel 官方版本管理器，自动下载项目所需的 Bazel 版本

set -e

echo "=== DagFrame Bazel 安装脚本 ==="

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

# 判断是否有 sudo 权限
has_sudo() {
    command -v sudo &>/dev/null && sudo -n true 2>/dev/null
}

# 安装 Bazelisk（Bazel 版本管理器）
# 优先安装到 /usr/local/bin（需 sudo），否则回退到 ~/.local/bin
install_bazelisk() {
    if command -v bazel &>/dev/null; then
        echo "Bazel/Bazelisk 已安装: $(bazel --version 2>&1 | head -1)"
        return
    fi

    local url="https://github.com/bazelbuild/bazelisk/releases/download/v1.25.0/bazelisk-linux-${BAZELISK_ARCH}"
    local tmp_file
    tmp_file=$(mktemp)

    echo "正在下载 Bazelisk (${BAZELISK_ARCH})..."

    # 优先 curl，若 SSL 或网络失败则回退到 python3
    if curl -kfSL --max-time 60 --retry 3 --retry-delay 3 -o "$tmp_file" "$url" 2>/dev/null; then
        echo "curl 下载成功"
    elif command -v python3 &>/dev/null; then
        echo "curl 失败，尝试 python3 下载..."
        python3 -c "
import urllib.request, ssl, os
ctx = ssl.create_default_context()
ctx.check_hostname = False
ctx.verify_mode = ssl.CERT_NONE
req = urllib.request.Request('$url')
with urllib.request.urlopen(req, timeout=60, context=ctx) as resp:
    with open('$tmp_file', 'wb') as f:
        f.write(resp.read())
print(f'python3 下载成功: {os.path.getsize(\"$tmp_file\")} bytes')
" || {
            echo "错误: Bazelisk 下载失败（curl 和 python3 均失败）"
            echo "请检查网络连接，或手动下载到 $tmp_file"
            rm -f "$tmp_file"
            return 1
        }
    else
        echo "错误: curl 和 python3 均不可用，无法下载"
        rm -f "$tmp_file"
        return 1
    fi

    chmod +x "$tmp_file"

    if has_sudo; then
        sudo mv "$tmp_file" /usr/local/bin/bazel
        echo "已安装 Bazelisk 到 /usr/local/bin/bazel"
    else
        local install_dir="$HOME/.local/bin"
        mkdir -p "$install_dir"
        mv "$tmp_file" "$install_dir/bazel"
        echo "已安装 Bazelisk 到 $install_dir/bazel（无 sudo 权限，使用用户目录）"

        # 检查 ~/.local/bin 是否在 PATH 中
        case ":$PATH:" in
            *":$install_dir:"*) ;;
            *)
                echo "警告: $install_dir 不在 PATH 中，请添加以下行到 ~/.bashrc："
                echo "  export PATH=\"$install_dir:\$PATH\""
                ;;
        esac
    fi
}

# 检测并配置 JDK 11+（Bazel 运行时需要）
install_jdk() {
    # 先检查当前 java 是否满足要求（JDK 11+）
    if command -v java &>/dev/null; then
        local java_ver
        java_ver=$(java -version 2>&1 | head -1 | grep -oP '\d+' | head -1)
        if [ -n "$java_ver" ] && [ "$java_ver" -ge 11 ] 2>/dev/null; then
            echo "JDK 已安装且满足要求: $(java -version 2>&1 | head -1)"
            return
        fi
        echo "当前 JDK 版本过低（$(java -version 2>&1 | head -1)），需要 JDK 11+"
    fi

    # 在常见路径中搜索已有的 JDK 11+
    local jdk_found=""
    for candidate in \
        /usr/lib/jvm/java-11* \
        /usr/lib/jvm/java-17* \
        /opt/java/jdk-11* \
        /opt/java/jdk-17* \
        "$HOME"/.local/jdk* \
        /home/staragent/plugins/*/jdk_11* \
        /home/staragent/plugins/*/jdk_17*; do
        if [ -x "$candidate/bin/java" ]; then
            local ver
            ver=$("$candidate/bin/java" -version 2>&1 | head -1 | grep -oP '\d+' | head -1)
            if [ -n "$ver" ] && [ "$ver" -ge 11 ] 2>/dev/null; then
                jdk_found="$candidate"
                break
            fi
        fi
    done

    if [ -n "$jdk_found" ]; then
        echo "发现已有 JDK 11+: $jdk_found"
        export JAVA_HOME="$jdk_found"
        export PATH="$JAVA_HOME/bin:$PATH"
        echo "已设置 JAVA_HOME=$JAVA_HOME"
        echo ""
        echo "建议将以下行添加到 ~/.bashrc 以持久化设置："
        echo "  export JAVA_HOME=\"$JAVA_HOME\""
        echo "  export PATH=\"\$JAVA_HOME/bin:\$PATH\""
        echo ""
        return
    fi

    # 未找到 JDK 11+，尝试安装
    if ! has_sudo; then
        echo "警告: 未找到 JDK 11+ 且无 sudo 权限，请手动安装"
        echo "推荐下载: https://adoptium.net/temurin/releases/?version=11"
        return
    fi

    echo "正在安装 JDK 11..."
    case $OS in
        ubuntu|debian)
            sudo apt update && sudo apt install -y openjdk-11-jdk
            ;;
        centos|rhel|alinux|alios)
            sudo yum install -y java-11-openjdk-devel
            ;;
        fedora)
            sudo dnf install -y java-11-openjdk-devel
            ;;
        *)
            echo "警告: 无法自动安装 JDK 11，请手动安装"
            ;;
    esac
}

# 检测构建依赖，仅在缺失且有 sudo 时才安装
install_build_deps() {
    local missing=()

    command -v python3 &>/dev/null || missing+=(python3)
    command -v curl    &>/dev/null || missing+=(curl)

    # 检测 C++ 编译器（gcc/g++ 或 cc/c++）
    if ! command -v g++ &>/dev/null && ! command -v c++ &>/dev/null; then
        missing+=(g++)
    fi

    if [ ${#missing[@]} -eq 0 ]; then
        echo "构建依赖已满足（C++ 编译器、python3、curl）"
        return
    fi

    echo "缺失依赖: ${missing[*]}"

    if ! has_sudo; then
        echo "警告: 无 sudo 权限，无法自动安装，请手动安装: ${missing[*]}"
        return
    fi

    echo "正在安装缺失依赖..."
    case $OS in
        ubuntu|debian)
            sudo apt update
            sudo apt install -y "${missing[@]}"
            ;;
        centos|rhel|alinux|alios)
            sudo yum install -y "${missing[@]}"
            ;;
        fedora)
            sudo dnf install -y "${missing[@]}"
            ;;
        *)
            echo "警告: 无法自动安装，请手动安装: ${missing[*]}"
            ;;
    esac
}

# 检测 C++ 编译器版本，若默认 cc 过旧则提示配置 CC/CXX
check_compiler_version() {
    local cc_path
    cc_path=$(command -v cc 2>/dev/null || command -v gcc 2>/dev/null || true)

    if [ -z "$cc_path" ]; then
        echo "警告: 未找到 C 编译器"
        return
    fi

    local cc_ver
    cc_ver=$("$cc_path" -dumpversion 2>/dev/null || echo "0")
    local cc_major
    cc_major=${cc_ver%%.*}

    if [ "$cc_major" -ge 7 ] 2>/dev/null; then
        echo "C++ 编译器版本满足要求（$cc_path: $cc_ver）"
        return
    fi

    echo "警告: 默认 C 编译器版本过低（$cc_path: $cc_ver），需要 GCC 7+ 以支持 C++17"

    # 尝试在 PATH 中查找更高版本的 g++
    local gxx_path
    gxx_path=$(command -v g++ 2>/dev/null || true)
    if [ -n "$gxx_path" ]; then
        local gxx_ver
        gxx_ver=$("$gxx_path" -dumpversion 2>/dev/null || echo "0")
        local gxx_major
        gxx_major=${gxx_ver%%.*}

        if [ "$gxx_major" -ge 7 ] 2>/dev/null; then
            echo "发现更高版本编译器: $gxx_path ($gxx_ver)"

            # 导出 CC/CXX 环境变量供 Bazel 使用
            local gcc_path
            gcc_path="${gxx_path/g++/gcc}"
            export CC="${gcc_path}"
            export CXX="${gxx_path}"
            echo "已设置 CC=$CC CXX=$CXX"

            # 提示用户持久化设置
            echo ""
            echo "建议将以下行添加到 ~/.bashrc 以确保 Bazel 使用正确编译器："
            echo "  export CC=\"$CC\""
            echo "  export CXX=\"$CXX\""
            echo ""
            return
        fi
    fi

    echo "警告: 未找到 GCC 7+，C++17 编译可能失败，请安装或设置 CC/CXX 环境变量"
}

# ========== 执行安装 ==========
install_build_deps
install_jdk
install_bazelisk
check_compiler_version

# 验证安装
echo ""
echo "验证 Bazel 安装..."
bazel --version

echo ""
echo "=== 安装完成 ==="
echo ""
echo "构建项目："
echo "  bazel build //..."
echo ""
echo "运行测试："
echo "  bazel test //..."
echo ""
