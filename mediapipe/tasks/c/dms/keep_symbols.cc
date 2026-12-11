// Keeps C API entry points in libmediapipe_dms.so that nothing inside the
// library calls. Their object files come from static archives, so the linker
// would otherwise drop them before the version script can export them.
#include "mediapipe/tasks/c/vision/core/image.h"
#include "tensorflow/lite/delegates/external/external_delegate.h"

namespace {

__attribute__((used)) const void* const kKeepSymbols[] = {
    // mediapipe/tasks/c/vision/core/image.h
    reinterpret_cast<const void*>(&MpImageCreateFromUint8Data),
    reinterpret_cast<const void*>(&MpImageCreateFromUint16Data),
    reinterpret_cast<const void*>(&MpImageCreateFromFloatData),
    reinterpret_cast<const void*>(&MpImageCreateFromImageFrame),
    reinterpret_cast<const void*>(&MpImageCreateFromFile),
    reinterpret_cast<const void*>(&MpImageIsContiguous),
    reinterpret_cast<const void*>(&MpImageUsesGpu),
    reinterpret_cast<const void*>(&MpImageIsEmpty),
    reinterpret_cast<const void*>(&MpImageIsAligned),
    reinterpret_cast<const void*>(&MpImageGetWidth),
    reinterpret_cast<const void*>(&MpImageGetHeight),
    reinterpret_cast<const void*>(&MpImageGetChannels),
    reinterpret_cast<const void*>(&MpImageGetByteDepth),
    reinterpret_cast<const void*>(&MpImageGetWidthStep),
    reinterpret_cast<const void*>(&MpImageGetFormat),
    reinterpret_cast<const void*>(&MpImageDataUint8),
    reinterpret_cast<const void*>(&MpImageDataUint16),
    reinterpret_cast<const void*>(&MpImageDataFloat32),
    reinterpret_cast<const void*>(&MpImageGetValueUint8),
    reinterpret_cast<const void*>(&MpImageGetValueUint16),
    reinterpret_cast<const void*>(&MpImageGetValueFloat32),
    reinterpret_cast<const void*>(&MpImageFree),
    // tensorflow/lite/delegates/external/external_delegate.h (TI TIDL etc.)
    reinterpret_cast<const void*>(&TfLiteExternalDelegateOptionsInsert),
    reinterpret_cast<const void*>(&TfLiteExternalDelegateOptionsDefault),
    reinterpret_cast<const void*>(&TfLiteExternalDelegateCreate),
    reinterpret_cast<const void*>(&TfLiteExternalDelegateDelete),
};

}  // namespace
