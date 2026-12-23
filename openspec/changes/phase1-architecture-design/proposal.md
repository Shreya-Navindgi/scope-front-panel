# Proposal

## Why

The front panel must stay smooth and leak-free for hours on a single-core Cortex-A8 with 512 MB, and most of what decides that (buffer sizes, thread hand-offs, rendering approach) is expensive to change once code exists. Phase 1 of `docs/task.pdf` (Task 1) requires these choices to be written down, justified with numbers and reviewed in Session 1 before the app and monitor are built.

## What Changes

- Add `docs/ARCHITECTURE.md`, covering:
  - every app and monitor component, with its input, processing and output
  - the threading model: which thread owns each object, how data crosses threads and why, and what runs on the GUI thread versus Qt Quick's render thread
  - a memory budget listing each buffer with its calculation, checked against 512 MB
  - data rates in (samples/s) and out to the GPU (points/s) at the fastest (10 µs/div) and slowest (100 ms/div) timebase
  - assumptions, limitations, and each departure from the reference architecture with its reason
- Add `docs/DIAGRAMS.md` with the five required Mermaid diagrams: components, one displayed frame, threads and ownership, acquisition states, and one monitor sample.

Out of scope: application, monitor or test code; build files; `DEPLOYMENT.md`; any measured performance claim. CPU and Qt memory figures in this phase are estimates, labelled as such.

## Capabilities

### New Capabilities

None. This change delivers design documents and no running behaviour, so `.openspec.yaml` sets `skip_specs: true`. The changes that build the app (Phase 2) and the monitor (Phase 3) will add the behaviour specs, so the main specs never describe software that does not exist.

### Modified Capabilities

None.

## Impact

- **Files**: two new documents in `docs/`. No code, API or dependency changes.
- **Later phases**: Phases 2 and 3 build to this design. Changes after Session 1 feedback are cheap now and costly later.
- **Platforms**: target is Cortex-A8 1 GHz (single core), 512 MB, OpenGL ES 2.0, 800 × 480, EGLFS. Development is on WSL2 Ubuntu 24.04 with Qt 6.8.3.
- **Missing input**: the reviewers provided only `task.pdf` and `CHECKLIST.pdf`. The prep files the task refers to (`techinal-prep-instructions.md` and `interview-prep-instructions.md`) were not supplied, so the design uses the input / processing / output format stated in the task.
