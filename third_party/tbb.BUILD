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
    ]),
    includes = ["include"],
    defines = [
        "__TBB_BUILD",
        "__TBB_NO_IMPLICIT_LINKAGE",
    ],
    linkopts = select({
        "@bazel_tools//src/conditions:darwin": ["-lpthread"],
        "//conditions:default": ["-lpthread", "-lrt"],
    }),
    visibility = ["//visibility:public"],
)
