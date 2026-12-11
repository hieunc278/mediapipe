# MediaPipe on the TI TDA4VM deep-learning accelerator (TIDL)

This branch runs MediaPipe's TFLite models on the TDA4VM (J721E) C7x DSP + MMA,
the chip's AI accelerator, instead of the Cortex-A72 CPU. It goes through TI's
TFLite delegate `libtidl_tfl_delegate.so`.

## Baseline

| | |
|---|---|
| Branch | `feature/tda4vm-tidl` |
| Based on | `feature/ethos-n78-npu-delegate` (`47b23efe5`), forked from upstream `2995b5a48` |
| TI SDK | PROCESSOR-SDK-LINUX-SK-TDA4VM 11.00.00.08, C7x firmware `11_00_00_00` |
| TIDL tools | edgeai-tidl-tools `11_00_06_00`, SOC `am68pa` |
| Verified | DMS image sanity test with TIDL PC emulation: 33/33 checks pass |

## What is in the change

- **`mediapipe/calculators/tensor/tidl_delegate_adapter.{h,cc}`** loads TI's
  delegate. TI builds it against its own modified TFLite 2.12, whose
  `TfLiteRegistration` has an extra `get_custom_data` member, so it is 80 bytes
  instead of 88. That struct is passed by value to
  `ReplaceNodeSubsetsWithDelegateKernels`. The adapter gives the delegate a
  proxy `TfLiteContext` and converts the struct between the two layouts.
  `static_assert`s check the shared offsets.
- **`InferenceCalculatorCpu`, NPU branch:** it auto-detects TIDL (after QNN and
  ArmNN). Artifacts are looked up in
  `<artifacts_directory>/<FNV-1a 64 of the model file>/`. A model without
  artifacts runs on the CPU with XNNPACK.
- **Options:** `Npu.artifacts_directory` and `Npu.delegate_options`
  (`"key=value;key=value"`) are in the proto and in the C++ and C
  `BaseOptions`. The C enum has `NPU = 3`.
- **`mediapipe/tasks/c/dms`:** `libmediapipe_dms.so` provides
  `MpTidlDelegateCreate`, `MpTidlDelegateDelete` and `MpModelFingerprint`,
  used for FaceNet.
- **Build:** `.bazelrc` `build:tda4vm` sets `--define=npu_delegate=1`.
- **Tests:** `tidl_delegate_adapter_test` uses a fake delegate built with the
  TI ABI. It passes 4/4 on the host.

Model preparation, compilation and the per-model results are in the DMS
repository (`native/dms_core/README.md` and `native/dms_core/tidl/`).

## Current model status

| Model | Runs on |
|---|---|
| face detector, face landmarks, hand detector, hand landmarks, FaceNet | C7x/MMA |
| EfficientDet-Lite0 (phone detection) | CPU: the TIDL importer crashes on it (next step) |
| face blendshapes, gesture embedder / classifier | CPU (small MLPs) |

## Note: porting to the latest upstream master

This baseline has **not** been rebased onto upstream `master`. A trial
cherry-pick onto `origin/master` (854 commits ahead, checked 2026-12-11)
conflicts in 8 files, for these reasons:

1. **Upstream added its own NPU support through LiteRT.** It defines
   `BaseOptions::Delegate::NPU = 4`, `NpuOptions{dispatch_library_directory}`,
   `InferenceCalculatorOptions.Delegate.LiteRt.Npu` and NPU options in the C
   `MpBaseOptions`. Our code uses the same names with a different meaning:
   `NPU = 3`, a TFLite delegate inside `InferenceCalculatorCpu`.
2. **The LiteRT NPU path needs a vendor dispatch library.** These exist for
   Qualcomm, MediaTek and Google Tensor. TI provides none for the TDA4VM, so
   TIDL has to stay on the TFLite delegate path.
3. **The TensorFlow pin changed** (`fad6b3c` → `a481b10`), and LiteRT and
   ML Drift were added.

Proposed port:

- Reuse upstream's `NPU = 4` and `NpuOptions`, and add `artifacts_directory`
  and `delegate_options` to them.
- On the TFLite path, keep the QNN / ArmNN / TIDL auto-detection in
  `InferenceCalculatorCpu`.

Callers that pass `NPU = 3` through the C or C++ API must be updated.

After the port, re-check all of the following:

- the TDA4VM cross build with the TI toolchain
- the adapter's `static_assert`s (the `TfLiteRegistration` layout of the new
  TF pin)
- `tidl_delegate_adapter_test`
- the 33-check DMS sanity test with TIDL
