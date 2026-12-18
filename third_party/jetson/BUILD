# Cross toolchain for NVIDIA Jetson Orin (Orin NX / AGX, Cortex-A78AE) on
# JetPack 6 (Ubuntu 22.04): aarch64-linux-gnu-gcc 11, glibc 2.35. Models run
# on the CPU (XNNPACK, fp32); there is no NPU delegate.
#
# Usage (own output root; the TDA4VM build uses /mnt/disk2/bazel_tda4vm):
#   bazel --output_user_root=/mnt/disk2/bazel_jetson build -c opt --config=jetson \
#     --strip=always //mediapipe/tasks/c/dms:libmediapipe_dms.so

load(
    "@bazel_tools//tools/cpp:unix_cc_toolchain_config.bzl",
    "cc_toolchain_config",
)
load(
    ":sdk_paths.bzl",
    "JETSON_GCC_VERSION",
    "JETSON_TOOLCHAIN",
    "JETSON_TOOL_PREFIX",
)

package(default_visibility = ["//visibility:public"])

licenses(["notice"])

platform(
    name = "jetson",
    constraint_values = [
        "@platforms//os:linux",
        "@platforms//cpu:aarch64",
    ],
)

# --define=jetson=1 (set by --config=jetson): selects the Jetson OpenCV.
config_setting(
    name = "is_jetson",
    define_values = {"jetson": "1"},
)

exports_files(["opencv_jetson.BUILD"])

filegroup(name = "empty")

cc_toolchain_suite(
    name = "toolchain",
    toolchains = {
        "aarch64": ":cc_toolchain_jetson",
        "aarch64|gcc": ":cc_toolchain_jetson",
    },
)

cc_toolchain(
    name = "cc_toolchain_jetson",
    all_files = ":empty",
    ar_files = ":empty",
    as_files = ":empty",
    compiler_files = ":empty",
    dwp_files = ":empty",
    linker_files = ":empty",
    objcopy_files = ":empty",
    strip_files = ":empty",
    supports_param_files = 1,
    toolchain_config = ":cc_toolchain_jetson_config",
    toolchain_identifier = "jetson-aarch64-linux-gnu-gcc",
)

toolchain(
    name = "cc_toolchain_jetson_toolchain",
    exec_compatible_with = [
        "@platforms//os:linux",
        "@platforms//cpu:x86_64",
    ],
    target_compatible_with = [
        "@platforms//os:linux",
        "@platforms//cpu:aarch64",
    ],
    toolchain = ":cc_toolchain_jetson",
    toolchain_type = "@bazel_tools//tools/cpp:toolchain_type",
)

cc_toolchain_config(
    name = "cc_toolchain_jetson_config",
    abi_libc_version = "glibc_2.35",
    abi_version = "gcc",
    archive_flags = [],
    builtin_sysroot = JETSON_TOOLCHAIN,
    compile_flags = [
        # -mtune, not -mcpu: XNNPACK selects its fp16 / dotprod kernels at
        # run time, and builds them with their own -march flags.
        "-mtune=cortex-a78",
        "-mbranch-protection=standard",
        "-fstack-protector",
        "-Wall",
        "-fno-omit-frame-pointer",
        "-U_FORTIFY_SOURCE",
    ],
    compiler = "gcc",
    coverage_compile_flags = ["--coverage"],
    coverage_link_flags = ["--coverage"],
    cpu = "aarch64",
    cxx_builtin_include_directories = [
        JETSON_TOOLCHAIN + "/usr/aarch64-linux-gnu/include",
        JETSON_TOOLCHAIN + "/usr/aarch64-linux-gnu/include/c++/" + JETSON_GCC_VERSION,
        JETSON_TOOLCHAIN + "/usr/aarch64-linux-gnu/include/c++/" + JETSON_GCC_VERSION + "/aarch64-linux-gnu",
        JETSON_TOOLCHAIN + "/usr/aarch64-linux-gnu/include/c++/" + JETSON_GCC_VERSION + "/backward",
        JETSON_TOOLCHAIN + "/usr/lib/gcc-cross/aarch64-linux-gnu/" + JETSON_GCC_VERSION + "/include",
        JETSON_TOOLCHAIN + "/usr/lib/gcc-cross/aarch64-linux-gnu/" + JETSON_GCC_VERSION + "/include-fixed",
    ],
    cxx_flags = ["-std=c++17"],
    dbg_compile_flags = ["-g"],
    host_system_name = "x86_64-unknown-linux-gnu",
    link_flags = [
        "-Wl,-z,relro,-z,now",
        "-Wl,--hash-style=gnu",
        "-pass-exit-codes",
    ],
    link_libs = [
        "-Wl,--push-state,-as-needed",
        "-lstdc++",
        "-lm",
        "-Wl,--pop-state",
    ],
    opt_compile_flags = [
        "-g0",
        "-O2",
        "-D_FORTIFY_SOURCE=1",
        "-DNDEBUG",
        "-ffunction-sections",
        "-fdata-sections",
    ],
    opt_link_flags = ["-Wl,--gc-sections"],
    supports_start_end_lib = False,
    target_libc = "glibc_2.35",
    target_system_name = "aarch64-linux-gnu",
    toolchain_identifier = "jetson-aarch64-linux-gnu-gcc",
    tool_paths = {
        "ar": JETSON_TOOL_PREFIX + "ar",
        "cpp": JETSON_TOOL_PREFIX + "cpp-11",
        "dwp": JETSON_TOOL_PREFIX + "dwp",
        "gcc": JETSON_TOOL_PREFIX + "gcc-11",
        "gcov": JETSON_TOOL_PREFIX + "gcov-11",
        "ld": JETSON_TOOL_PREFIX + "ld",
        "llvm-cov": "/bin/false",
        "nm": JETSON_TOOL_PREFIX + "nm",
        "objcopy": JETSON_TOOL_PREFIX + "objcopy",
        "objdump": JETSON_TOOL_PREFIX + "objdump",
        "strip": JETSON_TOOL_PREFIX + "strip",
    },
    unfiltered_compile_flags = [
        "-fno-canonical-system-headers",
        "-Wno-builtin-macro-redefined",
        "-D__DATE__=\"redacted\"",
        "-D__TIMESTAMP__=\"redacted\"",
        "-D__TIME__=\"redacted\"",
    ],
)
