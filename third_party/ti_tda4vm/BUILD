# Cross toolchain for TI TDA4VM (J721E, 2x Cortex-A72) running the TI
# Processor SDK Linux (Edge AI) 11.00 image: aarch64-oe-linux-gcc 13.3.0,
# glibc 2.39.
#
# Usage:
#   bazel --output_user_root=/mnt/disk2/bazel_tda4vm build -c opt --config=tda4vm \
#     //mediapipe/tasks/c/vision:libvision.so

load(
    "@bazel_tools//tools/cpp:unix_cc_toolchain_config.bzl",
    "cc_toolchain_config",
)
load(
    ":sdk_paths.bzl",
    "TI_GCC_VERSION",
    "TI_SYSROOT",
    "TI_TOOLCHAIN_HOST",
    "TI_TOOL_PREFIX",
)

package(default_visibility = ["//visibility:public"])

licenses(["notice"])

platform(
    name = "tda4vm",
    constraint_values = [
        "@platforms//os:linux",
        "@platforms//cpu:aarch64",
    ],
)

# --define=tda4vm=1 (set by --config=tda4vm): selects target-specific deps
# such as the rootfs OpenCV.
config_setting(
    name = "is_tda4vm",
    define_values = {"tda4vm": "1"},
)

exports_files(["opencv_tda4vm.BUILD"])

filegroup(name = "empty")

cc_toolchain_suite(
    name = "toolchain",
    toolchains = {
        "aarch64": ":cc_toolchain_tda4vm",
        "aarch64|gcc": ":cc_toolchain_tda4vm",
    },
)

cc_toolchain(
    name = "cc_toolchain_tda4vm",
    all_files = ":empty",
    ar_files = ":empty",
    as_files = ":empty",
    compiler_files = ":empty",
    dwp_files = ":empty",
    linker_files = ":empty",
    objcopy_files = ":empty",
    strip_files = ":empty",
    supports_param_files = 1,
    toolchain_config = ":cc_toolchain_tda4vm_config",
    toolchain_identifier = "tda4vm-aarch64-oe-linux-gcc",
)

toolchain(
    name = "cc_toolchain_tda4vm_toolchain",
    exec_compatible_with = [
        "@platforms//os:linux",
        "@platforms//cpu:x86_64",
    ],
    target_compatible_with = [
        "@platforms//os:linux",
        "@platforms//cpu:aarch64",
    ],
    toolchain = ":cc_toolchain_tda4vm",
    toolchain_type = "@bazel_tools//tools/cpp:toolchain_type",
)

cc_toolchain_config(
    name = "cc_toolchain_tda4vm_config",
    abi_libc_version = "glibc_2.39",
    abi_version = "gcc",
    archive_flags = [],
    builtin_sysroot = TI_SYSROOT,
    compile_flags = [
        # -mtune, not -mcpu: -mcpu=cortex-a72 limits the assembler to ARMv8.0
        # and breaks XNNPACK's fp16/dotprod kernels (selected at run time
        # only on CPUs that support them).
        "-mtune=cortex-a72",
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
        TI_SYSROOT + "/usr/include",
        TI_SYSROOT + "/usr/include/c++/" + TI_GCC_VERSION,
        TI_SYSROOT + "/usr/include/c++/" + TI_GCC_VERSION + "/aarch64-oe-linux",
        TI_SYSROOT + "/usr/include/c++/" + TI_GCC_VERSION + "/backward",
        TI_TOOLCHAIN_HOST + "/usr/lib/aarch64-oe-linux/gcc/aarch64-oe-linux/" + TI_GCC_VERSION + "/include",
        TI_TOOLCHAIN_HOST + "/usr/lib/aarch64-oe-linux/gcc/aarch64-oe-linux/" + TI_GCC_VERSION + "/include-fixed",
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
    target_libc = "glibc_2.39",
    target_system_name = "aarch64-oe-linux",
    toolchain_identifier = "tda4vm-aarch64-oe-linux-gcc",
    tool_paths = {
        "ar": TI_TOOL_PREFIX + "ar",
        "cpp": TI_TOOL_PREFIX + "cpp",
        "dwp": TI_TOOL_PREFIX + "dwp",
        "gcc": TI_TOOL_PREFIX + "gcc",
        "gcov": TI_TOOL_PREFIX + "gcov",
        "ld": TI_TOOL_PREFIX + "ld",
        "llvm-cov": "/bin/false",
        "nm": TI_TOOL_PREFIX + "nm",
        "objcopy": TI_TOOL_PREFIX + "objcopy",
        "objdump": TI_TOOL_PREFIX + "objdump",
        "strip": TI_TOOL_PREFIX + "strip",
    },
    unfiltered_compile_flags = [
        "-fno-canonical-system-headers",
        "-Wno-builtin-macro-redefined",
        "-D__DATE__=\"redacted\"",
        "-D__TIMESTAMP__=\"redacted\"",
        "-D__TIME__=\"redacted\"",
    ],
)
