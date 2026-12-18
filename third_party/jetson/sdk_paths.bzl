"""Host paths for the NVIDIA Jetson Orin (JetPack 6) cross build.

JETSON_TOOLCHAIN is Ubuntu 22.04's aarch64-linux-gnu gcc-11 cross compiler and
its arm64 libc / libstdc++ (the same gcc 11 / glibc 2.35 as JetPack 6),
unpacked from the Ubuntu packages; it is also the sysroot. as / ld come from
any aarch64 binutils (symlinked into usr/bin). See docs in
cdc-ai-dms-core/docs/JETSON.md for how to create it.

JETSON_OPENCV is OpenCV 3.4 cross-built with that toolchain (shared, bundled
zlib/jpeg/png/tiff only), shipped next to libmediapipe_dms.so.
Edit these if they live elsewhere.
"""

JETSON_TOOLCHAIN = "/mnt/disk2/jetson-sdk/toolchain"

JETSON_OPENCV = "/mnt/disk2/jetson-sdk/opencv"

JETSON_GCC_VERSION = "11"

JETSON_TOOL_PREFIX = JETSON_TOOLCHAIN + "/usr/bin/aarch64-linux-gnu-"
