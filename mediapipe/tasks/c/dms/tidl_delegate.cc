#include "mediapipe/tasks/c/dms/tidl_delegate.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "mediapipe/calculators/tensor/tidl_delegate_adapter.h"

namespace {

char* CopyError(const std::string& s) {
  char* p = static_cast<char*>(std::malloc(s.size() + 1));
  if (p != nullptr) std::memcpy(p, s.c_str(), s.size() + 1);
  return p;
}

}  // namespace

extern "C" {

TfLiteDelegate* MpTidlDelegateCreate(const char* library_path,
                                     const char* const* keys,
                                     const char* const* values, size_t count,
                                     char** error_msg) {
  if (library_path == nullptr || (count > 0 && (!keys || !values))) {
    if (error_msg) *error_msg = CopyError("invalid arguments");
    return nullptr;
  }
  std::vector<std::pair<std::string, std::string>> options;
  for (size_t i = 0; i < count; ++i) {
    options.emplace_back(keys[i] ? keys[i] : "", values[i] ? values[i] : "");
  }
  auto delegate = mediapipe::CreateTidlDelegate(library_path, options);
  if (!delegate.ok()) {
    if (error_msg) *error_msg = CopyError(delegate.status().ToString());
    return nullptr;
  }
  // MpTidlDelegateDelete() runs the same deleter.
  return delegate->release();
}

void MpTidlDelegateDelete(TfLiteDelegate* delegate) {
  if (delegate == nullptr) return;
  mediapipe::DeleteTidlDelegate(delegate);
}

void MpModelFingerprint(const void* data, size_t size, char out[17]) {
  const std::string fp = mediapipe::TidlModelFingerprint(data, size);
  std::memcpy(out, fp.c_str(), 17);
}

}  // extern "C"
