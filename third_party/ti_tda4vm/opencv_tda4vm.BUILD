# OpenCV 4.9 from the TI TDA4VM edge AI root filesystem (sysroot). Headers are
# used at build time; the .so files are resolved through --sysroot and are
# present on the board in /usr/lib.
licenses(["notice"])  # Apache 2.0

cc_library(
    name = "opencv",
    hdrs = glob(["include/opencv4/opencv2/**/*.h*"]),
    includes = ["include/opencv4"],
    linkopts = [
        "-l:libopencv_core.so",
        "-l:libopencv_calib3d.so",
        "-l:libopencv_features2d.so",
        "-l:libopencv_highgui.so",
        "-l:libopencv_imgcodecs.so",
        "-l:libopencv_imgproc.so",
        "-l:libopencv_video.so",
        "-l:libopencv_videoio.so",
    ],
    visibility = ["//visibility:public"],
)
