# Graph Report - docs  (2026-12-23)

## Corpus Check
- Corpus is ~0 words - fits in a single context window. You may not need a graph.

## Summary
- 74 nodes · 168 edges · 6 communities
- Extraction: 77% EXTRACTED · 23% INFERRED · 0% AMBIGUOUS · INFERRED: 38 edges (avg confidence: 0.92)
- Token cost: 117,817 input · 0 output

## Community Hubs (Navigation)
- Front Panel Waveform Pipeline
- Project Rules and Setup
- CPU and Memory Monitor
- Documentation and Logging
- Soak Test and Leak Validation
- Architecture and Design

## God Nodes (most connected - your core abstractions)
1. `Task 2 — Front Panel App` - 12 edges
2. `Sampler (monotonic, drift-free schedule)` - 10 edges
3. `Task 3 — CPU & Memory Monitor` - 9 edges
4. `Task 5 — Documentation, Diagrams & Logs` - 9 edges
5. `Target Metrics` - 9 edges
6. `Task 1 — Architecture & Design` - 8 edges
7. `Decimator (min/max per pixel column)` - 8 edges
8. `Task 4 — 1-Hour Soak Test & Analysis` - 7 edges
9. `PERFORMANCE.md (deliverable)` - 7 edges
10. `Ring Buffer (fixed size per channel)` - 6 edges

## Surprising Connections (you probably didn't know these)
- `Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist` --references--> `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor`  [INFERRED]
  CHECKLIST.pdf → task.pdf
- `Checklist: Task 3 — CPU & Memory Monitor` --references--> `Task 3 — CPU & Memory Monitor`  [INFERRED]
  CHECKLIST.pdf → task.pdf
- `Checklist: Every Created Thread Is Named` --conceptually_related_to--> `OS Counters (CPU %, per-thread CPU, RSS / USS / PSS)`  [INFERRED]
  CHECKLIST.pdf → task.pdf
- `Checklist: Task 3 — CPU & Memory Monitor` --references--> `Monitor Overhead (< 2% of one core)`  [INFERRED]
  CHECKLIST.pdf → task.pdf
- `Checklist: Logging` --references--> `Logging Requirements`  [INFERRED]
  CHECKLIST.pdf → task.pdf

## Hyperedges (group relationships)
- **Samples-to-Pixels Waveform Pipeline** — docs_task_signal_generator, docs_task_ring_buffer, docs_task_acquisition, docs_task_decimator, docs_task_waveform_item [EXTRACTED 1.00]
- **Resource Monitor Sampling Pipeline** — docs_task_attach_launch, docs_task_os_counters, docs_task_sampler, docs_task_samples_csv, docs_task_threads_csv, docs_task_live_view, docs_task_report [EXTRACTED 1.00]
- **Leak Detection Validation** — docs_task_leak_injector, docs_task_run_1_normal, docs_task_run_2_leak, docs_task_memory_growth_rate, docs_task_trust_your_tools [INFERRED 0.95]

## Communities (6 total, 0 thin omitted)

### Community 0 - "Front Panel Waveform Pipeline"
Cohesion: 0.22
Nodes (17): Checklist: Task 2 — Front Panel App, Checklist: Fastest/Slowest Timebase Screenshots with --glitch, Acquisition & Edge Trigger (Normal / Auto), App Unit Tests (Qt Test / GoogleTest), Decimator (min/max per pixel column), Frame Counter, Task 2 — Front Panel App, Glitch Injection (--glitch) (+9 more)

### Community 1 - "Project Rules and Setup"
Cohesion: 0.17
Nodes (14): Checklist: Task 3 — CPU & Memory Monitor, Checklist: Before the Final Review, Checklist: Project Setup (Qt, CMake, C++17, repository), Checklist: 10-Minute Trial Run, Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor, CHANGELOG.md (deliverable), Evaluation Focus Areas, Gaze Tracking Sample Project (+6 more)

### Community 2 - "CPU and Memory Monitor"
Cohesion: 0.20
Nodes (15): Checklist: Every Created Thread Is Named, Attach / Launch (--pid, --name, -- command), Task 3 — CPU & Memory Monitor, heaptrack (heap memory profiler), Frame Rate in Live Seconds (≥ 30 fps in 99% of samples), Monitor Live View, Memory Growth Rate after Warm-up (--warmup, --leak-threshold), Monitor Overhead (< 2% of one core) (+7 more)

### Community 3 - "Documentation and Logging"
Cohesion: 0.21
Nodes (12): Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist, Checklist: Task 5 — Documentation, Diagrams & Logs, Checklist: Logging, Checklist: Verification (fresh clone, target metrics), ARCHITECTURE.md (deliverable), DEPLOYMENT.md (deliverable), DIAGRAMS.md (Mermaid diagrams deliverable), Task 5 — Documentation, Diagrams & Logs (+4 more)

### Community 4 - "Soak Test and Leak Validation"
Cohesion: 0.42
Nodes (8): Checklist: Task 4 — 1-Hour Soak Test & Analysis, Leak Injector (--inject-leak), PERFORMANCE.md (deliverable), Run 1 — Normal Soak (expected PASS), Run 2 — Injected Leak Soak (expected FAIL), Run 3 — Single Core Soak (optional, taskset), Task 4 — 1-Hour Soak Test & Analysis, Target Hardware (ARM Cortex-A8 1 GHz, 512 MB RAM, 800×480)

### Community 5 - "Architecture and Design"
Cohesion: 0.70
Nodes (3): Checklist: Task 1 — Architecture & Design, Task 1 — Architecture & Design, Data Rates (samples/s in, points/s to GPU)

## Knowledge Gaps
- **1 isolated node(s):** `Gaze Tracking Sample Project`
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 1 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` connect `Project Rules and Setup` to `Front Panel Waveform Pipeline`, `CPU and Memory Monitor`, `Documentation and Logging`, `Soak Test and Leak Validation`, `Architecture and Design`?**
  _High betweenness centrality (0.347) - this node is a cross-community bridge._
- **What connects `Gaze Tracking Sample Project` to the rest of the system?**
  _1 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Why does `Task 2 — Front Panel App` connect `Front Panel Waveform Pipeline` to `Project Rules and Setup`, `CPU and Memory Monitor`, `Soak Test and Leak Validation`?**
  _High betweenness centrality (0.141) - this node is a cross-community bridge._
- **Why does `Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist` connect `Documentation and Logging` to `Front Panel Waveform Pipeline`, `Project Rules and Setup`, `Soak Test and Leak Validation`, `Architecture and Design`?**
  _High betweenness centrality (0.115) - this node is a cross-community bridge._