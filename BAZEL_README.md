# Bazel 构建指南

本文档说明如何使用 Bazel 构建 DagFrame 项目。

## 前置条件

1. **安装 Bazel** (推荐版本 7.x 或更高，项目使用 WORKSPACE 模式并显式禁用 Bzlmod)

   推荐使用 **Bazelisk**（Bazel 官方版本管理器），自动下载项目所需的 Bazel 版本：

   ```bash
   # 一键安装脚本（Ubuntu/Debian/CentOS/RHEL/Fedora/AliOS）
   ./scripts/install_bazel.sh
   ```

   或手动安装 Bazelisk：

   ```bash
   # x86_64
   curl -LO https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-amd64
   chmod +x bazelisk-linux-amd64
   sudo mv bazelisk-linux-amd64 /usr/local/bin/bazel

   # aarch64
   curl -LO https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-arm64
   chmod +x bazelisk-linux-arm64
   sudo mv bazelisk-linux-arm64 /usr/local/bin/bazel
   ```

   其他安装方式参考官方文档：https://bazel.build/install

2. **系统依赖**
   - C++ 编译器（GCC 9+ 或 Clang 10+）
   - JDK 11+（Bazel 运行时依赖）
   - Python 3（用于 Protobuf 编译）

## 快速开始

### 基本构建

```bash
# 使用默认的 C++17 标准构建
bazel build //...

# 构建特定目标
bazel build //:dag_core
bazel build //:dag_frame
bazel build //:dag_util
```

### 运行测试

```bash
# 运行所有测试
bazel test //...

# 运行特定测试
bazel test //:dag_core_test
bazel test //:dag_frame_test
bazel test //:thread_pool_test
```

### 清理构建缓存

```bash
bazel clean
```

## C++ 标准支持

### 使用 C++17（默认）

```bash
bazel build //...
```

### 使用 C++20

```bash
bazel build --config=c++20 //...
```

或在 `.bazelrc` 中修改默认配置。

## 构建模式

### 调试模式

```bash
bazel build --config=debug //...
```

### 发布模式（优化）

```bash
bazel build --config=release //...
```

## 主要构建目标

| 目标 | 描述 |
|------|------|
| `//:dag_util` | 工具库（线程池、字符串处理等） |
| `//:dag_core` | 核心图引擎库 |
| `//:dag_frame` | 框架库 |
| `//:example_nodes` | 示例节点库 |
| `//:example_ops` | 示例操作库 |
| `//:example_components` | 示例组件库 |
| `//:example_dag_frame` | 完整示例框架 |

## 测试目标

| 目标 | 描述 |
|------|------|
| `//:dag_core_test` | 核心引擎测试（图、节点、上下文等） |
| `//:dag_frame_test` | 框架集成测试（含组件） |
| `//:dag_frame_core_test` | 框架核心测试（DagFrame、DagComponent） |
| `//:example_binary_test` | 示例二进制测试 |
| `//:example_dag_frame_test` | 示例框架测试 |
| `//:thread_pool_test` | 线程池测试 |

## 与 CMake 对比

| 特性 | CMake | Bazel |
|------|-------|-------|
| 配置文件 | `CMakeLists.txt` | `BUILD.bazel`, `WORKSPACE` |
| 依赖管理 | 手动查找 | 自动下载 |
| 增量构建 | 需要配置 | 内置支持 |
| 远程缓存 | 需配置 | 内置支持 |
| 多语言支持 | 有限 | 优秀 |

## 常见问题

### Q: 如何查看构建依赖图？
```bash
bazel query 'deps(//:dag_core)' --output graph | dot -Tpng > deps.png
```

### Q: 如何加速首次构建？
首次构建会从 GitHub 下载所有第三方依赖（protobuf、gtest、glog、TBB 等），可能需要较长时间。后续构建会使用缓存。如果下载缓慢，可以配置代理或提前下载依赖包。

### Q: 如何在 IDE 中使用？
- **VS Code**: 安装 Bazel 插件
- **CLion**: 原生支持 Bazel 项目
- **Visual Studio**: 安装 Bazel 插件

### Q: 如何自定义编译选项？
编辑 `.bazelrc` 文件添加自定义配置。

## 迁移说明

如果你从 CMake 迁移到 Bazel：

1. **依赖项已自动处理** - WORKSPACE 文件会自动下载第三方库
2. **Protobuf 自动生成** - cc_proto_library 会自动生成代码
3. **头文件路径** - 使用 `includes` 属性而非 `-I` 标志
4. **测试发现** - 无需手动注册，cc_test 会自动发现

## 性能提示

1. **启用远程缓存**（团队开发时）
   ```bash
   bazel build --remote_cache=grpc://cache-server //...
   ```

2. **并行构建**
   ```bash
   bazel build --jobs=auto //...
   ```

3. **使用沙盒**（提高可重复性）
   ```bash
   bazel build --sandbox_writable_outputs=all //...
   ```

## 参考资源

- [Bazel 官方文档](https://bazel.build/docs)
- [C++ 规则](https://bazel.build/reference/be/c-cpp)
- [Protobuf 规则](https://github.com/bazelbuild/rules_proto)
