// TI TIDL delegate (TDA4VM C7x DSP + MMA) for models run with the TFLite C
// API of libmediapipe_dms.so (e.g. FaceNet in the DMS).
//
// libtidl_tfl_delegate.so is built against TI's TFLite 2.12, whose
// TfLiteRegistration layout differs from this library's TFLite; passing it
// to TfLiteInterpreterOptionsAddDelegate() directly (or through
// TfLiteExternalDelegateCreate) is not safe. These functions load it through
// the same ABI adapter MediaPipe's NPU path uses.
#ifndef MEDIAPIPE_TASKS_C_DMS_TIDL_DELEGATE_H_
#define MEDIAPIPE_TASKS_C_DMS_TIDL_DELEGATE_H_

#include <stddef.h>

#include "tensorflow/lite/core/c/common.h"

#ifdef __cplusplus
extern "C" {
#endif

// Creates the delegate from `library_path` (e.g.
// "/usr/lib/libtidl_tfl_delegate.so") with `count` options, e.g.
// {"artifacts_folder", "/opt/dms/tidl/<fingerprint>"}. Returns NULL and sets
// *error_msg (free with MpErrorFree) on failure. Pass the result to
// TfLiteInterpreterOptionsAddDelegate(); delete it with
// MpTidlDelegateDelete() after the interpreter.
TfLiteDelegate* MpTidlDelegateCreate(const char* library_path,
                                     const char* const* keys,
                                     const char* const* values, size_t count,
                                     char** error_msg);

void MpTidlDelegateDelete(TfLiteDelegate* delegate);

// FNV-1a 64 fingerprint of `size` bytes as 16 hex digits plus NUL into
// out[17]: the name of a model's TIDL artifacts folder (tidl_compile.py,
// MediaPipe's NPU path).
void MpModelFingerprint(const void* data, size_t size, char out[17]);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MEDIAPIPE_TASKS_C_DMS_TIDL_DELEGATE_H_
