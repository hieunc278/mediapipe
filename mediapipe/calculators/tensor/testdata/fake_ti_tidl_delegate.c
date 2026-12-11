/* A stand-in for TI's libtidl_tfl_delegate.so, for tidl_delegate_adapter_test.
 *
 * Build it the way TI builds the real one: as a C plugin against TI's TFLite
 * 2.12 headers (TfLiteRegistration with the extra `get_custom_data` member),
 * e.g. from the TI Edge AI rootfs:
 *
 *   gcc -shared -fPIC -O2 -I<targetfs>/usr/include/tensorflow \
 *       fake_ti_tidl_delegate.c -o libfake_ti_tidl_delegate.so
 *
 * It claims every ADD node and replaces it with a kernel computing
 * a + b + 1000, so the test can tell the delegate kernel ran. Its
 * registration carries a non-null `get_custom_data` and a garbage
 * `registration_external` would follow if the runtime read TI's struct with
 * its own layout. The option "artifacts_folder" is required, like TIDL's.
 */
#include <stdlib.h>
#include <string.h>

#include "tensorflow/lite/builtin_ops.h"
#include "tensorflow/lite/core/c/common.h"

static int g_invocations = 0;

int fake_tidl_invocations(void) { return g_invocations; }

static TfLiteStatus KernelInvoke(TfLiteContext* context, TfLiteNode* node) {
  const TfLiteTensor* a = &context->tensors[node->inputs->data[0]];
  const TfLiteTensor* b = &context->tensors[node->inputs->data[1]];
  TfLiteTensor* out = &context->tensors[node->outputs->data[0]];
  const size_t n = out->bytes / sizeof(float);
  for (size_t i = 0; i < n; ++i) {
    out->data.f[i] = a->data.f[i] + b->data.f[i] + 1000.0f;
  }
  ++g_invocations;
  return kTfLiteOk;
}

static TfLiteStatus KernelPrepare(TfLiteContext* context, TfLiteNode* node) {
  (void)context;
  return node->inputs->size == 2 && node->outputs->size == 1 ? kTfLiteOk
                                                             : kTfLiteError;
}

static TfLiteStatus GetCustomData(TfLiteContext* c, TfLiteNode* n,
                                  const char* op, char** name, void** data) {
  (void)c; (void)n; (void)op; (void)name; (void)data;
  return kTfLiteError;
}

static TfLiteStatus DelegatePrepare(TfLiteContext* context,
                                    TfLiteDelegate* delegate) {
  TfLiteIntArray* plan = NULL;
  if (context->GetExecutionPlan(context, &plan) != kTfLiteOk) {
    return kTfLiteError;
  }
  TfLiteIntArray* nodes = TfLiteIntArrayCreate(plan->size);
  nodes->size = 0;
  for (int i = 0; i < plan->size; ++i) {
    TfLiteNode* node = NULL;
    TfLiteRegistration* reg = NULL;
    context->GetNodeAndRegistration(context, plan->data[i], &node, &reg);
    if (reg->builtin_code == kTfLiteBuiltinAdd) {
      nodes->data[nodes->size++] = plan->data[i];
    }
  }
  TfLiteRegistration kernel;
  memset(&kernel, 0, sizeof(kernel));
  kernel.prepare = KernelPrepare;
  kernel.invoke = KernelInvoke;
  kernel.builtin_code = kTfLiteBuiltinDelegate;
  kernel.custom_name = "FakeTIDL";
  kernel.version = 1;
  kernel.get_custom_data = GetCustomData;  /* TI-only member */
  const TfLiteStatus status = context->ReplaceNodeSubsetsWithDelegateKernels(
      context, kernel, nodes, delegate);
  TfLiteIntArrayFree(nodes);
  return status;
}

TfLiteDelegate* tflite_plugin_create_delegate(char** keys, char** values,
                                              size_t count,
                                              void (*report_error)(const char*)) {
  int has_artifacts = 0;
  for (size_t i = 0; i < count; ++i) {
    if (strcmp(keys[i], "artifacts_folder") == 0 && values[i][0] != '\0') {
      has_artifacts = 1;
    }
  }
  if (!has_artifacts) {
    if (report_error) report_error("Please provide artifacts folders path");
    return NULL;
  }
  TfLiteDelegate* d = (TfLiteDelegate*)calloc(1, sizeof(TfLiteDelegate));
  d->Prepare = DelegatePrepare;
  d->flags = kTfLiteDelegateFlagsNone;
  return d;
}

void tflite_plugin_destroy_delegate(TfLiteDelegate* delegate) {
  free(delegate);
}
