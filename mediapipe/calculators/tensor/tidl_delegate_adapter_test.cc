// Checks TidlDelegateAdapter against a delegate built with TI's TFLite 2.12
// headers (testdata/fake_ti_tidl_delegate.c). Pass its path in the
// FAKE_TI_TIDL_DELEGATE environment variable; the test is skipped otherwise:
//
//   bazel test //mediapipe/calculators/tensor:tidl_delegate_adapter_test \
//     --test_env=FAKE_TI_TIDL_DELEGATE=/path/libfake_ti_tidl_delegate.so

#include "mediapipe/calculators/tensor/tidl_delegate_adapter.h"

#include <dlfcn.h>

#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "mediapipe/framework/port/gtest.h"
#include "tensorflow/lite/builtin_ops.h"
#include "tensorflow/lite/core/c/builtin_op_data.h"
#include "tensorflow/lite/interpreter.h"
#include "tensorflow/lite/kernels/register.h"

namespace mediapipe {
namespace {

const char* FakeDelegatePath() { return std::getenv("FAKE_TI_TIDL_DELEGATE"); }

// x + y -> sum, then sum * x -> out: the ADD is delegated, the MUL is not.
std::unique_ptr<tflite::Interpreter> BuildAddMul(
    const tflite::ops::builtin::BuiltinOpResolver& resolver) {
  auto interp = std::make_unique<tflite::Interpreter>();
  EXPECT_EQ(interp->AddTensors(4), kTfLiteOk);
  EXPECT_EQ(interp->SetInputs({0, 1}), kTfLiteOk);
  EXPECT_EQ(interp->SetOutputs({3}), kTfLiteOk);
  TfLiteQuantizationParams q{};
  for (int t = 0; t < 4; ++t) {
    EXPECT_EQ(interp->SetTensorParametersReadWrite(t, kTfLiteFloat32, "", {1, 4},
                                                   q),
              kTfLiteOk);
  }
  auto* add = static_cast<TfLiteAddParams*>(calloc(1, sizeof(TfLiteAddParams)));
  auto* mul = static_cast<TfLiteMulParams*>(calloc(1, sizeof(TfLiteMulParams)));
  EXPECT_EQ(interp->AddNodeWithParameters(
                {0, 1}, {2}, nullptr, 0, add,
                resolver.FindOp(tflite::BuiltinOperator_ADD, 1)),
            kTfLiteOk);
  EXPECT_EQ(interp->AddNodeWithParameters(
                {2, 0}, {3}, nullptr, 0, mul,
                resolver.FindOp(tflite::BuiltinOperator_MUL, 1)),
            kTfLiteOk);
  return interp;
}

TEST(TidlDelegateAdapterTest, RunsTiAbiDelegateKernels) {
  const char* lib = FakeDelegatePath();
  if (lib == nullptr) GTEST_SKIP() << "FAKE_TI_TIDL_DELEGATE not set";

  tflite::ops::builtin::BuiltinOpResolver resolver;
  auto interp = BuildAddMul(resolver);
  auto delegate = CreateTidlDelegate(lib, {{"artifacts_folder", "/tmp/x"}});
  ASSERT_TRUE(delegate.ok()) << delegate.status();
  ASSERT_EQ(interp->ModifyGraphWithDelegate(delegate->get()), kTfLiteOk);
  ASSERT_EQ(interp->AllocateTensors(), kTfLiteOk);

  // The ADD became one delegate kernel node, the MUL stayed on the CPU.
  ASSERT_EQ(interp->execution_plan().size(), 2);
  const auto* first = interp->node_and_registration(interp->execution_plan()[0]);
  EXPECT_EQ(first->second.builtin_code, kTfLiteBuiltinDelegate);
  EXPECT_STREQ(first->second.custom_name, "FakeTIDL");
  // Rebuilt in this runtime's layout: TI's get_custom_data is not mistaken
  // for registration_external, inplace_operator is cleared.
  EXPECT_EQ(first->second.registration_external, nullptr);
  EXPECT_EQ(first->second.async_kernel, nullptr);
  EXPECT_EQ(first->second.inplace_operator, kTfLiteInplaceOpNone);

  float* x = interp->typed_input_tensor<float>(0);
  float* y = interp->typed_input_tensor<float>(1);
  for (int i = 0; i < 4; ++i) {
    x[i] = i + 1;
    y[i] = 10 * (i + 1);
  }
  ASSERT_EQ(interp->Invoke(), kTfLiteOk);
  const float* out = interp->typed_output_tensor<float>(0);
  for (int i = 0; i < 4; ++i) {
    // (x + y + 1000) * x: the +1000 shows the delegate kernel ran.
    EXPECT_FLOAT_EQ(out[i], (x[i] + y[i] + 1000.f) * x[i]) << i;
  }

  void* handle = dlopen(lib, RTLD_NOW | RTLD_NOLOAD);
  ASSERT_NE(handle, nullptr);
  auto invocations =
      reinterpret_cast<int (*)()>(dlsym(handle, "fake_tidl_invocations"));
  ASSERT_NE(invocations, nullptr);
  EXPECT_EQ(invocations(), 1);
  interp.reset();  // the interpreter must go before the delegate
}

TEST(TidlDelegateAdapterTest, ReportsPluginCreateFailure) {
  const char* lib = FakeDelegatePath();
  if (lib == nullptr) GTEST_SKIP() << "FAKE_TI_TIDL_DELEGATE not set";
  // No artifacts_folder: the plugin refuses, like TIDL.
  EXPECT_FALSE(CreateTidlDelegate(lib, {}).ok());
}

TEST(TidlDelegateAdapterTest, ReportsMissingLibrary) {
  EXPECT_FALSE(CreateTidlDelegate("/nonexistent/libtidl_tfl_delegate.so",
                                  {{"artifacts_folder", "/tmp/x"}})
                   .ok());
}

TEST(TidlDelegateAdapterTest, FingerprintIsFnv1a64) {
  // FNV-1a 64 reference values (tidl_compile.py computes the same).
  EXPECT_EQ(TidlModelFingerprint("", 0), "cbf29ce484222325");
  EXPECT_EQ(TidlModelFingerprint("a", 1), "af63dc4c8601ec8c");
}

}  // namespace
}  // namespace mediapipe
