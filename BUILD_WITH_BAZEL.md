# Bazel 快速开始指南

## 安装 Bazel

推荐使用 **Bazelisk**（自动管理 Bazel 版本）：

### Linux（一键安装）
```bash
./scripts/install_bazel.sh
```

### Linux（手动安装 Bazelisk）
```bash
curl -LO https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-amd64
chmod +x bazelisk-linux-amd64
sudo mv bazelisk-linux-amd64 /usr/local/bin/bazel
```

### macOS
```bash
brew install bazelisk
```

### 其他方式
访问 https://bazel.build/install 获取安装说明。

## 构建项目

### 首次构建（使用 C++17）
```bash
bazel build //...
```

### 使用 C++20
```bash
bazel build --config=c++20 //...
```

## 运行测试
```bash
bazel test //...
```

## 常用命令

| 命令 | 说明 |
|------|------|
| `bazel build //:dag_core` | 构建核心库 |
| `bazel build //:dag_frame` | 构建框架库 |
| `bazel test //:dag_core_test` | 运行核心测试 |
| `bazel clean` | 清理构建缓存 |
| `bazel query 'deps(//:dag_core)'` | 查看依赖关系 |

## C++ 标准切换

- **C++17** (默认): `bazel build //...`
- **C++20**: `bazel build --config=c++20 //...`

详细说明请参考 [BAZEL_README.md](BAZEL_README.md)
