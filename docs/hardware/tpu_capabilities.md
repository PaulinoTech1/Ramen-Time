# Tensor TPU investigation

**Unknown pending investigation:** app-accessible TPU runtime initialization,
operator placement, sustained inference throughput and rendering interference.
No TPU inference has run. The diagnostic package bundles no model/runtime and
does not silently fall back to CPU, GPU or a cloud service.

Google currently documents a G5-compatible precompiled model:

`litert-community/Gemma3-1B-IT`

`Gemma3-1B-IT_q8_ekv1280_Google_Tensor_G5.litertlm`

The official compilation table labels Gemma3-1B W8A16. The runtime guide
describes an 8-bit per-channel bundle, context 1280, approximate file size
1704 MB. Those are documentation values, not measured process memory or
proof that all inference operators run on TPU.

Sources checked 2026-11-09:

- [Google precompiled SLMs](https://developers.google.com/edge/tensor-sdk/slm-compilation)
- [Google LiteRT-LM NPU workflow](https://developers.google.com/edge/litert/next/litert_lm_npu)
- [Tensor SDK release compatibility](https://developers.google.com/edge/tensor-sdk/release-notes)
- [Gated model repository and license](https://huggingface.co/litert-community/Gemma3-1B-IT)

The G5 file linked from Google's table returned **401 Unauthorized**.
Hugging Face requires login and acceptance of the Gemma license. No terms
were accepted and no credentials requested or copied into the repository.
This blocks downloading/testing that specific bundle in this session.

Google's v2.1 release table lists G5 with LiteRT 2.3.0 and Android 26Q3.
The connected phone identifies Android 17/CP3A.261005.005; successful runtime
initialization is still required to establish compatibility with its firmware.
Do not infer compatibility solely from an OS major version or SoC string.

The documented native workflow builds `litert_lm_main` and Google's dispatch
library with Bazel for Android ARM64 on a Linux development host, NDK r28b+,
then runs with `--backend=npu`. This workstation has NDK r29; `bazel` was not
found in PATH. A compatible LiteRT-LM runtime and dispatch library were not
built or installed. System-library filenames alone would not prove an app
can load the TPU runtime or execute the selected model.

Google also lists G5 Gemma4 E2B, Mobile Actions and embedding models.
They remain alternatives for later licensing/compatibility evaluation;
none was downloaded or benchmarked. Custom fine-tuned model compilation
in the current SLM guide is described for G6, not a verified G5 workflow.
GGUF and Android AICore/Gemini Nano are not interchangeable deployment paths.

## Admission contract for the future prototype

1. Acquire the exact authorized bundle, record revision, SHA256 and license.
2. Pin compatible LiteRT-LM + dispatch artifacts; record their licenses/hashes.
3. Request NPU explicitly. Treat initialization failure as unavailable;
   disable automatic CPU/GPU neural-operator fallback.
4. Capture backend/partition logs that demonstrate actual operator placement.
   A successful `--backend=npu` flag alone is insufficient evidence.
5. Measure initialization, first token, prefill, decode, peak PSS and cancellation
   for bounded prompts/output. No throughput target is invented before a baseline.
6. Compare renderer only, model resident idle, prefill and decoding under the
   same graphics workload and environment, then admit or reject concurrent use.

Keep generated speech separate from authoritative quest/inventory/combat/save
state. Existing authored characters remain unchanged. Use a new test NPC for
future generative dialogue, bounded context/output, cancellation, timeout and
thermal/memory admission. An unavailable model uses deterministic authored
dialogue; model text never grants game-state authority or file/network access.

Confidence: **High** in what the cited sources currently document and the
observed access failure; **Unknown** for TPU execution on this device.
