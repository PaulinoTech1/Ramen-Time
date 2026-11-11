# ASSUMPTIONS.md — Architectural Assumption-Challenge Ledger

**Purpose:** Record engineering assumptions, their origin and evidence, whether that evidence applies to Ramen Time, the alternative considered, the test that would distinguish them, and the conclusion. Rejected hypotheses stay here so they are not repeatedly reintroduced.

**Policy (mandatory):** For substantial architecture, rendering, memory, threading, performance, or optimization decisions: (1) identify the proposed assumption, (2) identify its origin and supporting evidence, (3) determine whether that evidence applies to Ramen Time, (4) consider at least one technically plausible alternative, (5) determine which profiling, tests, or experiments would distinguish the approaches, (6) recommend the approach supported by evidence, (7) record the conclusion and the conditions that would invalidate it. Do not optimize a subsystem solely because Boss suggested a particular implementation technique. Challenge the technique when necessary while preserving the desired outcome. Disagreement is encouraged when supported by evidence. Unsupported contrarianism is not.

## A-001: CPU-first optimization is best for Ramen Time

- **Assumption:** CPU-side optimization (moving work off the GPU, CPU-driven culling/simulation) is the right performance strategy.
- **Origin:** Carried from LARPUS, where GPU memory was heavily committed to LLM inference, so CPU-first made sense there.
- **Evidence for origin:** LARPUS measurements (GPU memory pressure from LLM inference). That evidence is about LARPUS's workload, not Ramen Time's.
- **Applicability to Ramen Time:** WEAK. Ramen Time's GPU is not committed to LLM inference. A tested workload showed optimized GPU execution proved better than the CPU-first assumption.
- **Alternative:** GPU-resident geometry, instancing, batched draw calls, GPU-side culling where profitable.
- **Distinguishing test:** Same scene benchmarked both ways on the target (host render-cost harness + device frame times when available). Compare P50/P95 frame times.
- **Conclusion:** REJECTED as a default. Prefer the approach supported by measurement for each subsystem. Do not carry LARPUS's CPU-first default into Ramen Time without fresh evidence.
- **Invalidation condition:** A measured workload where CPU-first beats GPU execution on the Pixel 10 Pro XL for that specific subsystem.

## A-002: Emulator results equal physical Pixel performance

- **Assumption:** If it runs at X FPS on the emulator, it will run at X FPS on the Pixel 10 Pro XL.
- **Origin:** Convenience; the emulator is the weekday test target.
- **Evidence:** None. The emulator runs on x86_64 (or emulated ARM) with an emulated GPU (SwiftShader/ANGLE), no Tensor G5, no PowerVR GPU, no TPU, no thermals.
- **Applicability:** FALSE. The emulator and the physical Pixel are different hardware.
- **Alternative:** Treat the emulator as a functional-correctness target only (does the code run, does the UI work, do saves work). Reserve all performance claims for the physical Pixel.
- **Distinguishing test:** Same build measured on emulator and on physical Pixel; compare frame times. They will differ.
- **Conclusion:** REJECTED. Never report emulator results as physical Pixel performance, thermals, or TPU. Emulator is for functional testing, installation, rendering correctness, navigation, UI, save/reload, and lifecycle. Performance, thermal, and TPU claims require the physical device.
- **Invalidation condition:** None realistically; the hardware is different by construction.

## A-003: ARM64 emulator image closes the hardware divergence

- **Assumption:** Running an ARM64 emulator image (instead of x86_64 with ARM translation) makes the emulator behave like the real ARM Pixel.
- **Origin:** Boss's question 2026-11-11 ~06:46 EST.
- **Evidence:** None. An ARM64 image on an x86_64 host runs through full QEMU CPU emulation, which is 5-10x slower than x86_64 with ARM translation.
- **Applicability:** FALSE. The CPU is still emulated, the GPU is still emulated, there is still no TPU and no thermals.
- **Alternative:** Use the x86_64 emulator with ARM translation for weekday functional testing (fast enough, correct for logic/UI). Reserve performance validation for the real Pixel on Sundays.
- **Distinguishing test:** Same functional test on x86_64 emulator, ARM64 emulator, and physical Pixel. Functional results should agree; performance results will not.
- **Conclusion:** REJECTED. Do not use an ARM64 emulator image; it is slower without closing the gap.
- **Invalidation condition:** None; the divergence is structural.

## (Add new entries below. Number sequentially: A-004, A-005, ...)
