load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "tbb",
    srcs = glob([
        "src/tbb/*.cpp",
    ], exclude = [
        "src/tbb/*test*",
    ]),
    hdrs = glob([
        "include/oneapi/**/*.h",
        "include/tbb/**/*.h",
        "src/tbb/**/*.h",
    ]),
    includes = ["include"],
    defines = [
        "__TBB_BUILD",
        "__TBB_NO_IMPLICIT_LINKAGE",
    ],
    copts = select({
        "@bazel_tools//src/conditions:darwin": ["-D_XOPEN_SOURCE"],
        "//conditions:default": [],
    }),
    linkopts = select({
        "@bazel_tools//src/conditions:darwin": ["-lpthread"],
        "//conditions:default": ["-lpthread", "-lrt", "-ldl"],
    }),
    visibility = ["//visibility:public"],
)
