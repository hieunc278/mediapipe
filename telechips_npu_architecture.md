# Telechips Ethos-N78 NPU Architecture Notes

## 1. Execution Flow: TFLite + ArmNN Delegate

```
TFLite Model (.tflite)
       ↓
TFLite Runtime
       ↓
ArmNN Delegate (libarmnnDelegate.so)
       ↓
ArmNN Runtime (libarmnn.so)
       ↓
Ethos-N Backend (libEthosNSupport.so)
       ↓
Kernel Driver (libEthosNDriver.so / /dev/ethosn0)
       ↓
Ethos-N78 NPU ← actual hardware execution
```

---

## 2. Runtime vs. Compile-Time Op Dispatch

Op assignment to NPU or CPU is a **runtime decision**, not compile-time.

### At compile time (model conversion)
- The `.tflite` file stores the graph with generic op types (e.g. `CONV_2D`, `DEPTHWISE_CONV_2D`)
- No knowledge of Ethos-N78 or any specific hardware is embedded

### At runtime (on device)
```
1. ArmNN Delegate receives the full TFLite graph
2. ArmNN calls EthosNAcc::IsLayerSupported() for each op
3. Graph is partitioned into supported/unsupported subgraphs
4. Supported subgraphs → compiled into Ethos-N command stream (in memory)
5. Unsupported subgraphs → assigned to CpuAcc (NEON) or CpuRef
6. Inference runs: NPU subgraphs on hardware, rest on CPU
```

Steps 2–4 happen **every time the app starts** (or loads the model).

### Ops that run on Ethos-N78 NPU
- Conv2D, DepthwiseConv2D
- FullyConnected
- Pooling (Max, Average)
- ReLU, ReLU6
- Add, Concat, Reshape, Softmax (subset)

### Critical requirement: INT8 quantization
Ethos-N78 **only supports INT8 quantized models**.
A float32 or float16 model → **0 layers on NPU**, everything falls back to CPU.

```python
converter = tf.lite.TFLiteConverter.from_saved_model(saved_model_dir)
converter.optimizations = [tf.lite.Optimize.DEFAULT]
converter.representative_dataset = representative_dataset_gen  # required
converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
converter.inference_input_type = tf.int8
converter.inference_output_type = tf.int8
tflite_model = converter.convert()
```

### Verifying NPU is active
```bash
export ARMNN_LOG_LEVEL=debug
```
Look for: `OptimizeSubgraphViews: Ethos-N backend accepted N layers`  
If `N > 0` → layers are running on NPU.

---

## 3. TVM vs. ArmNN Delegate — Two Separate Paths

These are **competing approaches**, not combined.

### Path A: Standard TFLite + ArmNN Delegate (what we built)
```
model.tflite → TFLite Runtime → ArmNN Delegate → Ethos-N78
(runtime partitioning + compilation on device)
```

### Path B: TVM pre-compiled
```
model → TVM compiler (offline) → lib.so + graph.json + params
                                        ↓
                                TVM Runtime (on device)
                                (no ArmNN, no armnnDelegate)
```

TVM has its **own Ethos-N78 backend** — it talks directly to the NPU driver, bypassing ArmNN entirely.

### Comparison

| Feature | TVM | ArmNN Delegate |
|---|---|---|
| Ethos-N support | Built-in (Ethos-N codegen) | Via EthosNAcc backend |
| Compilation timing | Offline, once | Every app launch |
| Runtime library | `libtvm_runtime.so` (~1MB) | `libarmnn.so` + `libarmnnDelegate.so` (~20MB+) |
| Model format | `.json` + `.params` + `lib.so` | `.tflite` |
| Maturity for Ethos-N | Less mature | Officially supported by Arm |
| Cold start overhead | None | Milliseconds–seconds |

### TVM performance advantage
TVM can be faster because:
- No runtime compilation overhead
- Cross-layer fusion done more aggressively offline
- Smaller runtime footprint

### When to choose which
| Scenario | Recommendation |
|---|---|
| General use, easier integration | TFLite + ArmNN Delegate ✅ |
| Production, latency-critical, well-supported ops | TVM (if ops are supported) |

---

## 4. TVM Does NOT Replace MediaPipe

TVM is only a model compiler/runtime — it has no vision pipeline capabilities.

### Capability comparison

| Capability | TVM | MediaPipe |
|---|---|---|
| Run model inference | ✅ | ✅ |
| Camera input handling | ❌ | ✅ |
| Image pre-processing (resize, normalize, crop) | ❌ manual | ✅ built-in |
| Output post-processing (NMS, keypoint decoding) | ❌ manual | ✅ built-in |
| Object detection pipeline | ❌ | ✅ |
| Face/hand/pose landmark pipeline | ❌ | ✅ |
| Android/iOS camera graph | ❌ | ✅ |
| Multi-model chaining (detector → tracker) | ❌ | ✅ |
| GPU rendering / overlay | ❌ | ✅ |

### TVM only replaces one step in MediaPipe's pipeline

```
Camera → [Pre-process] → [Model Inference] → [Post-process] → [Render]
                               ↑
                        TVM only replaces THIS part
                        MediaPipe handles everything else
```

---

## 5. Recommended Architecture (Best of Both Worlds)

Use MediaPipe for the full vision pipeline with ArmNN Delegate for NPU acceleration:

```
Android Camera
      ↓
MediaPipe Graph
      ↓
[Pre-process Calculator]   ← resize, normalize, crop
      ↓
[Inference Calculator]     ← our custom NPU build
      ↓
TFLite Runtime
      ↓
ArmNN Delegate (libarmnnDelegate.so)
      ↓
Ethos-N Backend (libEthosNSupport.so)
      ↓
Ethos-N78 NPU
      ↓
[Post-process Calculator]  ← NMS, keypoint decode, classification
      ↓
[Render / Output]
```

**Benefits:**
- MediaPipe handles camera, pre/post-processing, rendering
- NPU accelerates the inference step
- ArmNN runtime compilation overhead is once at model load — not per-frame
- Standard `.tflite` model format, no special recompilation needed

---

## 6. Our Build Artifacts

| Artifact | Purpose |
|---|---|
| `tasks_core.aar` | MediaPipe core + JNI with NPU delegate support |
| `tasks_vision.aar` | Vision task APIs (detection, segmentation, etc.) |
| `libarmnn.so.35` | ArmNN runtime |
| `libarmnnDelegate.so.29` | ArmNN TFLite delegate |
| `libEthosNSupport.so` | Ethos-N NPU backend |
| `libEthosNDriver.so` | Ethos-N kernel driver interface |

Published to GitHub Packages:  
`io.github.hieunc278.mediapipe:tasks-core-npu`  
`io.github.hieunc278.mediapipe:tasks-vision-npu`
