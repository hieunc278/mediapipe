# libmediapipe_dms.so: the MediaPipe Tasks C API subset used by the DMS
# (driver monitoring) application, plus the TensorFlow Lite C API so the
# application can run models that are not MediaPipe tasks (FaceNet) on the
# same TFLite runtime, with XNNPACK or an external delegate, plus
# MpTidlDelegateCreate() (tidl_delegate.h) for TI TIDL on the TDA4VM C7x/MMA.
#
# TI TDA4VM:
#   bazel --output_user_root=/mnt/disk2/bazel_tda4vm build -c opt \
#     --config=tda4vm --strip=always //mediapipe/tasks/c/dms:libmediapipe_dms.so
#
# NVIDIA Jetson Orin, JetPack 6 (CPU / XNNPACK, fp32 models):
#   bazel --output_user_root=/mnt/disk2/bazel_jetson build -c opt \
#     --config=jetson --strip=always //mediapipe/tasks/c/dms:libmediapipe_dms.so

load("@rules_cc//cc:cc_binary.bzl", "cc_binary")

licenses(["notice"])

exports_files(["libmediapipe_dms.lds"])

cc_binary(
    name = "libmediapipe_dms.so",
    srcs = [
        "keep_symbols.cc",
        "tidl_delegate.cc",
        "tidl_delegate.h",
    ],
    linkopts = [
        "-Wl,-soname=libmediapipe_dms.so",
        "-Wl,--version-script=$(location :libmediapipe_dms.lds)",
    ],
    linkshared = True,
    linkstatic = True,
    tags = [
        "manual",
        "nobuilder",
        "notap",
    ],
    deps = [
        ":libmediapipe_dms.lds",
        "//mediapipe/calculators/tensor:tidl_delegate_adapter",
        "//mediapipe/tasks/c/core:common",
        "//mediapipe/tasks/c/vision/core:image_c_lib",
        "//mediapipe/tasks/c/vision/face_landmarker:face_landmarker_c_lib",
        "//mediapipe/tasks/c/vision/gesture_recognizer:gesture_recognizer_c_lib",
        "//mediapipe/tasks/c/vision/hand_landmarker:hand_landmarker_c_lib",
        "//mediapipe/tasks/c/vision/object_detector:object_detector_c_lib",
        "@org_tensorflow//tensorflow/lite/c:c_api",
        "@org_tensorflow//tensorflow/lite/c:c_api_experimental",
        "@org_tensorflow//tensorflow/lite/delegates/external:external_delegate",
        "@org_tensorflow//tensorflow/lite/delegates/xnnpack:xnnpack_delegate",
    ],
)
