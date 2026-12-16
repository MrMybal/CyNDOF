# CyNDOF 0.1.0 · Experimental

First source distribution under the [MIT License](LICENSE). The bilingual manual uses CyDoc 0.2.0. The CPU and optional Vulkan interfaces target CyNNL 0.4.x. Captures use CNF1. Model files use CNDF v1.

## Known limitations

- The Realtime checkpoint misses the 10% spatial improvement target and increases median temporal error on both reserved scenes.
- With history, the per-sample model reduces log error by 13.93–33.31% against the analytic baseline on the two synthetic sequences. At 1 spp without history the median temporal error increases.
- The training set uses analytic visibility and direct light. Indirect transport, glass and real scenes require further evaluation.
- Vulkan execution, GPU timing and parity are unverified. The first RayXel attempt timed out. The host interfaces remain experimental.

[Getting started](README.md) · [Measurements](results/metrics.csv) · [Français](VERSION.fr.md)
