# Tasks

## 1. Architecture document

- [x] 1.1 Create `docs/ARCHITECTURE.md` with the target and development platforms, and the component tables for app and monitor; verify every box in the task's reference architecture has a row with input, processing and output
- [x] 1.2 Add the threading model from design D1–D5: thread list, ownership table, hand-off mechanisms with rejected alternatives, and the GUI versus render thread table; verify every component from 1.1 has exactly one stated owner or sharing rule
- [x] 1.3 Add trigger, decimation, rendering, frame-rate, measurement, stats and monitor decisions from design D6–D12, each with its reason; verify the glitch-capture and ±1% frequency limits are stated
- [x] 1.4 Add the memory budget; verify by recalculating each row and both totals (17,708,676 bytes app-owned, 247.7 MB system) and that estimates are labelled
- [x] 1.5 Add data rates and the CPU estimate; verify by recalculating the 10 µs/div and 100 ms/div rows from the stated formulas
- [x] 1.6 Add assumptions, limitations and changes from the reference architecture (D13); verify nothing unmeasured is presented as a measurement

## 2. Diagrams document

- [x] 2.1 Create `docs/DIAGRAMS.md` with the five Mermaid diagrams, each introduced by one sentence; verify all five parse with the Mermaid parser and render in a Markdown preview
- [x] 2.2 Link the two documents to each other and verify that thread names, buffer sizes and states match between them

## 3. Review readiness

- [x] 3.1 Check both documents against the seven drafting items under "Task 1" in `docs/CHECKLIST.pdf` and verify each maps to a named section
- [x] 3.2 Confirm with `git status` that the change added no code or build files
- [x] 3.3 Run `graphify update .` as the project instructions require, and verify it finishes or report why it cannot

## Workflow follow-up

- Ask reviewers for the prep files (`techinal-prep-instructions.md` and `interview-prep-instructions.md`).
- Present the design in Session 1 (30 minutes) and record the feedback.
- Update both documents with agreed changes, then archive this change.
