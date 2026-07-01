workspace(name = "DagFrame")

load("@bazel_tools//tools/build_defs/repo:http.bzl", "http_archive")

# ========== rules_cc ==========
http_archive(
    name = "rules_cc",
    sha256 = "cb2aa0747f1d77b44285d3743722ecda2a926869f340cc4fce760c2be33f2d90",
    strip_prefix = "rules_cc-0.0.9",
    urls = [
        "https://github.com/bazelbuild/rules_cc/releases/download/0.0.9/rules_cc-0.0.9.tar.gz",
    ],
)

# ========== rules_proto ==========
http_archive(
    name = "rules_proto",
    sha256 = "6fb6767d1bef535310547e03247f7518b03487740c11b6c6adb7952033fe1295",
    strip_prefix = "rules_proto-6.0.2",
    urls = [
        "https://github.com/bazelbuild/rules_proto/releases/download/6.0.2/rules_proto-6.0.2.tar.gz",
    ],
)

# ========== Protobuf 依赖 ==========
http_archive(
    name = "com_google_protobuf",
    sha256 = "9d44307c52e4f45a81de6c277e1a9084f81e86b8e1497fa3adfd67da6fdcdeef",
    strip_prefix = "protobuf-21.12",
    urls = [
        "https://github.com/protocolbuffers/protobuf/releases/download/v21.12/protobuf-21.12.tar.gz",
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

# ========== glog 依赖 ==========
http_archive(
    name = "com_github_google_glog",
    sha256 = "5651ac46447bf61e946e3056aef000fc0ba3ea9ddb6791c2e204fb889d49c7fe",
    strip_prefix = "glog-0.6.0",
    urls = [
        "https://github.com/google/glog/archive/v0.6.0.tar.gz",
    ],
)

# ========== Google Test 依赖 ==========
http_archive(
    name = "com_googlesource_code_googletest",
    sha256 = "ff7a82736e158c077e76188232eac77913a15dac0b22504c3e0ee00f4979aeb2",
    strip_prefix = "googletest-1.12.1",
    urls = [
        "https://github.com/google/googletest/archive/refs/tags/v1.12.1.tar.gz",
    ],
)

# ========== TBB 依赖 ==========
http_archive(
    name = "com_github_intel_tbb",
    sha256 = "8f22342004d29abbf0417c37c73d7a244e3691de2c0a8ca95469111825768cdb",
    strip_prefix = "oneTBB-2021.8.0",
    build_file = "//third_party:tbb.BUILD",
    urls = [
        "https://github.com/oneapi-src/oneTBB/archive/refs/tags/v2021.8.0.tar.gz",
    ],
)
