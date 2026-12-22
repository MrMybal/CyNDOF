# CyNDOF 0.1.0 · Experimental

First source distribution under the [MIT License](LICENSE). The bilingual manual uses CyDoc 0.2.0. The CPU and optional Vulkan interfaces target CyNNL 0.4.x. Captures use CNF1. Model files use CNDF v1.

## Unreleased

Corrections of the audit of 2026-12-22. The CNF1 captures and the CNDF v1 models do not change, and the supplied weights stay valid.

- **B1, a slow movement no longer blurs a sharp image.** The history was read at the nearest pixel, so a movement of 0.4 px per frame mixed a shifted image with the current one: 16 to 23% of the contrast of a 6-pixel texture was lost, in both modes. It is now interpolated (Catmull-Rom, or bilinear next to another surface) between pixels of the same surface, which leaves 1 to 2%. In Realtime, a layer in focus (radius up to 0.5 px) has no history: the result is the input, and `nearHistory` or `farHistory` is 0 there. **Results change** with history when the movement is not a whole number of pixels, and in focus.
- **B2, a pixel without depth no longer spreads on the GPU.** `Resolve.slang` took depth 0 for an object against the lens, with the largest blur, while the contract says "unavailable". Such a pixel now stays as it is and does not reach its neighbours, as on the CPU. **GPU results change** where the depth is 0. Shaders that include `CyNDOF.slang` can return the new constant `ndNoDepth` from `ndCoc` to get the same behaviour; those that never return it are not affected. Checked on an RTX 3090 by the new test `gpu`. SPIR-V: compile again.

## Known limitations

- The Realtime checkpoint misses the 10% spatial improvement target and increases median temporal error on both reserved scenes.
- With history, the per-sample model reduces log error by 13.93–33.31% against the analytic baseline on the two synthetic sequences. At 1 spp without history the median temporal error increases.
- The training set uses analytic visibility and direct light. Indirect transport, glass and real scenes require further evaluation.
- Vulkan execution, GPU timing and parity are unverified. The first RayXel attempt timed out. The host interfaces remain experimental.

[Getting started](README.md) · [Measurements](results/metrics.csv) · [Français](VERSION.fr.md)
