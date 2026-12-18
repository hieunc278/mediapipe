# OpenCV 3.4 cross-built for the Jetson (JETSON_OPENCV in sdk_paths.bzl).
# The .so files are shipped with libmediapipe_dms.so (RUNPATH $ORIGIN).
licenses(["notice"])  # Apache 2.0

cc_library(
    name = "opencv",
    hdrs = glob(["include/opencv2/**/*.h*"]),
    includes = ["include"],
    linkopts = [
        "-L/mnt/disk2/jetson-sdk/opencv/lib",
        "-l:libopencv_calib3d.so",
        "-l:libopencv_features2d.so",
        "-l:libopencv_highgui.so",
        "-l:libopencv_video.so",
        "-l:libopencv_videoio.so",
        "-l:libopencv_imgcodecs.so",
        "-l:libopencv_imgproc.so",
        "-l:libopencv_core.so",
        "-Wl,-rpath,$$ORIGIN",
    ],
    visibility = ["//visibility:public"],
)
