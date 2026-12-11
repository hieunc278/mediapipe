"""Host paths to the TI PROCESSOR-SDK-LINUX-SK-TDA4VM (Edge AI SDK 11.00.00.08).

Edit these if the SDK is installed elsewhere.

TI_SYSROOT is the extracted edge AI root filesystem
(filesystem/tisdk-edgeai-image-j721e-sk.rootfs.tar.xz), not linux-devkit's
sysroot: only the rootfs ships TIDL (libtidl_tfl_delegate.so), TFLite 2.12,
OpenCV 4.9, etc.
"""

TI_SDK_DIR = "/mnt/disk2/ti-sdk/ti-processor-sdk-linux-edgeai-j721e-evm-11_00_00_08"

TI_SYSROOT = "/mnt/disk2/ti-sdk/targetfs"

TI_GCC_VERSION = "13.3.0"

TI_TOOLCHAIN_HOST = TI_SDK_DIR + "/linux-devkit/sysroots/x86_64-arago-linux"

TI_TOOL_PREFIX = TI_TOOLCHAIN_HOST + "/usr/bin/aarch64-oe-linux/aarch64-oe-linux-"
