// Copyright 2026 The MediaPipe Authors.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef MEDIAPIPE_CALCULATORS_TENSOR_TIDL_DELEGATE_ADAPTER_H_
#define MEDIAPIPE_CALCULATORS_TENSOR_TIDL_DELEGATE_ADAPTER_H_

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "absl/status/statusor.h"
#include "tensorflow/lite/core/c/common.h"

namespace mediapipe {

// Loads TI's TIDL TFLite delegate (libtidl_tfl_delegate.so, TDA4VM / J721E
// C7x DSP + MMA) and makes it usable with MediaPipe's TFLite runtime.
//
// libtidl_tfl_delegate.so is built against TI's modified TFLite 2.12, whose
// TfLiteRegistration has an extra `get_custom_data` member in front of
// `registration_external` (80 bytes, while this TFLite's struct is 88 bytes
// and has `async_kernel` / `inplace_operator`). The delegate passes that
// struct by value to TfLiteContext::ReplaceNodeSubsetsWithDelegateKernels, so
// calling this runtime directly would read a misplaced and partly
// uninitialised struct. The adapter gives the TIDL delegate a context whose
// ReplaceNodeSubsetsWithDelegateKernels takes TI's layout and rebuilds this
// runtime's TfLiteRegistration from it. All other structs the delegate uses
// (TfLiteDelegate, TfLiteNode, TfLiteTensor, TfLiteIntArray and the
// TfLiteContext prefix) have the same layout in both versions.
//
// `options` are passed to tflite_plugin_create_delegate(), e.g.
// {"artifacts_folder", "/opt/dms/tidl/<model>"}, {"debug_level", "0"}.
using TidlDelegatePtr =
    std::unique_ptr<TfLiteDelegate, void (*)(TfLiteDelegate*)>;
absl::StatusOr<TidlDelegatePtr> CreateTidlDelegate(
    const std::string& library_path,
    const std::vector<std::pair<std::string, std::string>>& options);

// Deleter of the delegates CreateTidlDelegate() returns.
void DeleteTidlDelegate(TfLiteDelegate* delegate);

// FNV-1a 64 of a model file as 16 hex digits: the name of the model's
// artifacts folder under the TIDL artifacts root (see tidl_compile.py).
std::string TidlModelFingerprint(const void* data, size_t size);

}  // namespace mediapipe

#endif  // MEDIAPIPE_CALCULATORS_TENSOR_TIDL_DELEGATE_ADAPTER_H_
