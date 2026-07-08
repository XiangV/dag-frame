workspace(name = "DagFrame")

load("@bazel_tools//tools/build_defs/repo:http.bzl", "http_archive")

# ========== rules_cc ==========
http_archive(
    name = "rules_cc",
    sha256 = "2037875b9a4456dce4a79d112a8ae885bbc4aad968e6587dca6e64f3a0900cdf",
    strip_prefix = "rules_cc-0.0.9",
    urls = [
        "https://github.com/bazelbuild/rules_cc/releases/download/0.0.9/rules_cc-0.0.9.tar.gz",
    ],
)

# ========== rules_proto ==========
http_archive(
    name = "rules_proto",
    sha256 = "dc3fb206a2cb3441b485eb1e423165b231235a1ea9b031b4433cf7bc1fa460dd",
    strip_prefix = "rules_proto-5.3.0-21.7",
    urls = [
        "https://github.com/bazelbuild/rules_proto/archive/refs/tags/5.3.0-21.7.tar.gz",
    ],
)

# ========== Protobuf 依赖 ==========
http_archive(
    name = "com_google_protobuf",
    sha256 = "2c6a36c7b5a55accae063667ef3c55f2642e67476d96d355ff0acb13dbb47f09",
    strip_prefix = "protobuf-21.12",
    urls = [
        "https://github.com/protocolbuffers/protobuf/releases/download/v21.12/protobuf-all-21.12.tar.gz",
    ],
)
# 本地源码复用：若 third_party/protobuf-src/ 已存在，取消注释下行即可跳过下载
# local_repository(name = "com_google_protobuf", path = "third_party/protobuf-src")

# 提前声明 zlib 1.3.1，覆盖 protobuf_deps() 中的 1.2.13（修复 macOS fdopen 宏冲突）
http_archive(
    name = "zlib",
    build_file = "@com_google_protobuf//:third_party/zlib.BUILD",
    sha256 = "38ef96b8dfe510d42707d9c781877914792541133e1870841463bfa73f883e32",
    strip_prefix = "zlib-1.3.1",
    urls = [
        "https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.xz",
    ],
)

load("@com_google_protobuf//:protobuf_deps.bzl", "protobuf_deps")
protobuf_deps()

# ========== gflags 依赖 ==========
http_archive(
    name = "com_github_gflags_gflags",
    sha256 = "34af2f15cf7367513b352bdcd2493ab14ce43692d2dcd9dfc499492966c64dcf",
    strip_prefix = "gflags-2.2.2",
    urls = [
        "https://github.com/gflags/gflags/archive/v2.2.2.tar.gz",
    ],
)
# 本地源码复用：若 third_party/gflags-src/ 已存在，取消注释下行即可跳过下载
# local_repository(name = "com_github_gflags_gflags", path = "third_party/gflags-src")

# ========== glog 依赖 ==========
http_archive(
    name = "com_github_google_glog",
    sha256 = "8a83bf982f37bb70825df71a9709fa90ea9f4447fb3c099e1d720a439d88bad6",
    strip_prefix = "glog-0.6.0",
    urls = [
        "https://github.com/google/glog/archive/v0.6.0.tar.gz",
    ],
)
# 本地源码复用：若 third_party/glog-src/ 已存在，取消注释下行即可跳过下载
# local_repository(name = "com_github_google_glog", path = "third_party/glog-src")

# ========== Google Test 依赖 ==========
http_archive(
    name = "com_googlesource_code_googletest",
    sha256 = "8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7",
    strip_prefix = "googletest-1.14.0",
    urls = [
        "https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz",
    ],
)
# 本地源码复用：若 third_party/googletest-src/ 已存在，取消注释下行即可跳过下载
# local_repository(name = "com_googlesource_code_googletest", path = "third_party/googletest-src")

# ========== TBB 依赖 ==========
http_archive(
    name = "com_github_intel_tbb",
    sha256 = "782ce0cab62df9ea125cdea253a50534862b563f1d85d4cda7ad4e77550ac363",
    strip_prefix = "oneTBB-2021.11.0",
    build_file = "//third_party:tbb.BUILD",
    urls = [
        "https://github.com/oneapi-src/oneTBB/archive/refs/tags/v2021.11.0.tar.gz",
    ],
)
# 本地源码复用：若 third_party/tbb-src/ 已存在，取消注释下行即可跳过下载
# 使用 new_local_repository 以复用项目的自定义 tbb.BUILD，保持与 http_archive 行为一致
# new_local_repository(name = "com_github_intel_tbb", path = "third_party/tbb-src", build_file = "//third_party:tbb.BUILD")
