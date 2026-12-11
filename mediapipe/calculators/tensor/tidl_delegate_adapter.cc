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

#include "mediapipe/calculators/tensor/tidl_delegate_adapter.h"

#include <dlfcn.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "absl/log/absl_log.h"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "tensorflow/lite/core/c/common.h"

namespace mediapipe {
namespace {

// TfLiteRegistration as laid out by TI's TFLite 2.12
// (/usr/include/tensorflow/tensorflow/lite/core/c/common.h on the TI rootfs).
struct TiTfLiteRegistration {
  void* (*init)(TfLiteContext* context, const char* buffer, size_t length);
  void (*free)(TfLiteContext* context, void* buffer);
  TfLiteStatus (*prepare)(TfLiteContext* context, TfLiteNode* node);
  TfLiteStatus (*invoke)(TfLiteContext* context, TfLiteNode* node);
  const char* (*profiling_string)(const TfLiteContext* context,
                                  const TfLiteNode* node);
  int32_t builtin_code;
  const char* custom_name;
  int version;
  void* get_custom_data;        // TI addition.
  void* registration_external;  // TfLiteRegistrationExternal*.
};

// The members both layouts share must sit at the same offsets.
#define MP_TIDL_SAME_OFFSET(field)                       \
  static_assert(offsetof(TiTfLiteRegistration, field) == \
                    offsetof(TfLiteRegistration, field), \
                "TfLiteRegistration::" #field " moved")
MP_TIDL_SAME_OFFSET(init);
MP_TIDL_SAME_OFFSET(free);
MP_TIDL_SAME_OFFSET(prepare);
MP_TIDL_SAME_OFFSET(invoke);
MP_TIDL_SAME_OFFSET(profiling_string);
MP_TIDL_SAME_OFFSET(builtin_code);
MP_TIDL_SAME_OFFSET(custom_name);
MP_TIDL_SAME_OFFSET(version);
#undef MP_TIDL_SAME_OFFSET

using PluginCreate = TfLiteDelegate* (*)(char**, char**, size_t,
                                         void (*)(const char*));
using PluginDestroy = void (*)(TfLiteDelegate*);

struct Adapter {
  // `proxy` must stay the first member: the TIDL delegate hands it back to
  // ReplaceNodeSubsets() as a TfLiteContext*.
  TfLiteContext proxy;
  TfLiteContext* real = nullptr;
  TfLiteDelegate outer = TfLiteDelegateCreate();
  TfLiteDelegate* inner = nullptr;
  PluginDestroy destroy = nullptr;
};
static_assert(offsetof(Adapter, proxy) == 0, "proxy must be first");

void ReportError(const char* message) {
  ABSL_LOG(ERROR) << "TIDL delegate: " << message;
}

// Signature as the TIDL delegate calls it: the registration is TI's layout.
TfLiteStatus ReplaceNodeSubsets(TfLiteContext* proxy,
                                TiTfLiteRegistration ti_reg,
                                const TfLiteIntArray* nodes_to_replace,
                                TfLiteDelegate* delegate) {
  Adapter* adapter = reinterpret_cast<Adapter*>(proxy);
  TfLiteRegistration reg = {};
  reg.init = ti_reg.init;
  reg.free = ti_reg.free;
  reg.prepare = ti_reg.prepare;
  reg.invoke = ti_reg.invoke;
  reg.profiling_string = ti_reg.profiling_string;
  reg.builtin_code = ti_reg.builtin_code;
  reg.custom_name = ti_reg.custom_name;
  reg.version = ti_reg.version;
  // registration_external / async_kernel stay null, inplace_operator none.
  TfLiteContext* real = adapter->real;
  const TfLiteStatus status = real->ReplaceNodeSubsetsWithDelegateKernels(
      real, reg, nodes_to_replace, delegate);
  // The call may have grown the tensor array: refresh the proxy.
  auto* hook = adapter->proxy.ReplaceNodeSubsetsWithDelegateKernels;
  adapter->proxy = *real;
  adapter->proxy.ReplaceNodeSubsetsWithDelegateKernels = hook;
  return status;
}

TfLiteStatus Prepare(TfLiteContext* context, TfLiteDelegate* delegate) {
  Adapter* adapter = static_cast<Adapter*>(delegate->data_);
  adapter->real = context;
  adapter->proxy = *context;
  adapter->proxy.ReplaceNodeSubsetsWithDelegateKernels =
      reinterpret_cast<decltype(
          adapter->proxy.ReplaceNodeSubsetsWithDelegateKernels)>(
          &ReplaceNodeSubsets);
  return adapter->inner->Prepare(&adapter->proxy, adapter->inner);
}

TfLiteStatus CopyFromBufferHandle(TfLiteContext* context,
                                  TfLiteDelegate* delegate,
                                  TfLiteBufferHandle handle,
                                  TfLiteTensor* tensor) {
  TfLiteDelegate* inner = static_cast<Adapter*>(delegate->data_)->inner;
  return inner->CopyFromBufferHandle(context, inner, handle, tensor);
}

TfLiteStatus CopyToBufferHandle(TfLiteContext* context,
                                TfLiteDelegate* delegate,
                                TfLiteBufferHandle handle,
                                TfLiteTensor* tensor) {
  TfLiteDelegate* inner = static_cast<Adapter*>(delegate->data_)->inner;
  return inner->CopyToBufferHandle(context, inner, handle, tensor);
}

void FreeBufferHandle(TfLiteContext* context, TfLiteDelegate* delegate,
                      TfLiteBufferHandle* handle) {
  TfLiteDelegate* inner = static_cast<Adapter*>(delegate->data_)->inner;
  inner->FreeBufferHandle(context, inner, handle);
}

}  // namespace

void DeleteTidlDelegate(TfLiteDelegate* delegate) {
  Adapter* adapter = static_cast<Adapter*>(delegate->data_);
  if (adapter->inner != nullptr) adapter->destroy(adapter->inner);
  // The library stays loaded, as in TI's examples: the TIDL runtime keeps
  // process-wide state (OpenVX context, shared memory) alive.
  delete adapter;
}

std::string TidlModelFingerprint(const void* data, size_t size) {
  const auto* p = static_cast<const uint8_t*>(data);
  uint64_t h = 0xcbf29ce484222325ULL;  // FNV-1a 64: offset basis, prime
  for (size_t i = 0; i < size; ++i) h = (h ^ p[i]) * 0x100000001b3ULL;
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(h));
  return buf;
}

absl::StatusOr<TidlDelegatePtr> CreateTidlDelegate(
    const std::string& library_path,
    const std::vector<std::pair<std::string, std::string>>& options) {
  void* lib = dlopen(library_path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (lib == nullptr) {
    return absl::UnavailableError(std::string("dlopen failed: ") + dlerror());
  }
  auto create =
      reinterpret_cast<PluginCreate>(dlsym(lib, "tflite_plugin_create_delegate"));
  auto destroy = reinterpret_cast<PluginDestroy>(
      dlsym(lib, "tflite_plugin_destroy_delegate"));
  if (create == nullptr || destroy == nullptr) {
    return absl::UnavailableError(library_path +
                                  " is not a TFLite external delegate");
  }

  std::vector<char*> keys, values;
  for (const auto& [k, v] : options) {
    keys.push_back(const_cast<char*>(k.c_str()));
    values.push_back(const_cast<char*>(v.c_str()));
  }
  auto adapter = std::make_unique<Adapter>();
  adapter->destroy = destroy;
  adapter->inner = create(keys.data(), values.data(), keys.size(), ReportError);
  if (adapter->inner == nullptr) {
    return absl::UnavailableError("tflite_plugin_create_delegate failed for " +
                                  library_path);
  }
  TfLiteDelegate& outer = adapter->outer;
  outer.data_ = adapter.get();
  outer.Prepare = Prepare;
  outer.flags = adapter->inner->flags;
  if (adapter->inner->CopyFromBufferHandle) {
    outer.CopyFromBufferHandle = CopyFromBufferHandle;
  }
  if (adapter->inner->CopyToBufferHandle) {
    outer.CopyToBufferHandle = CopyToBufferHandle;
  }
  if (adapter->inner->FreeBufferHandle) {
    outer.FreeBufferHandle = FreeBufferHandle;
  }
  return TidlDelegatePtr(&adapter.release()->outer, DeleteTidlDelegate);
}

}  // namespace mediapipe
