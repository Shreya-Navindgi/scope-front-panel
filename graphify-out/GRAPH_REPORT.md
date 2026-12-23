# Graph Report - scope-front-panel  (2026-12-23)

## Corpus Check
- 9 files · ~10,244 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 3 file(s) not represented in the graph (top: (none) 3)

## Summary
- 157 nodes · 246 edges · 11 communities (10 shown, 1 thin omitted)
- Extraction: 85% EXTRACTED · 15% INFERRED · 0% AMBIGUOUS · INFERRED: 38 edges (avg confidence: 0.92)
- Token cost: 117,817 input · 0 output

## Graph Freshness
- Built from commit: `95e3fc9c`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Front Panel Waveform Pipeline
- Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor
- CPU and Memory Monitor
- Architecture
- Soak Test and Leak Validation
- Design
- Decisions
- Diagrams
- Proposal
- Tasks
- CLAUDE.md

## God Nodes (most connected - your core abstractions)
1. `Task 2 — Front Panel App` - 12 edges
2. `Sampler (monotonic, drift-free schedule)` - 10 edges
3. `Task 3 — CPU & Memory Monitor` - 9 edges
4. `Target Metrics` - 9 edges
5. `Task 5 — Documentation, Diagrams & Logs` - 9 edges
6. `Decimator (min/max per pixel column)` - 8 edges
7. `Task 1 — Architecture & Design` - 8 edges
8. `PERFORMANCE.md (deliverable)` - 7 edges
9. `Task 4 — 1-Hour Soak Test & Analysis` - 7 edges
10. `Acquisition & Edge Trigger (Normal / Auto)` - 6 edges

## Surprising Connections (you probably didn't know these)
- `Checklist: Task 3 — CPU & Memory Monitor` --references--> `Task 3 — CPU & Memory Monitor`  [INFERRED]
  docs/CHECKLIST.pdf → docs/task.pdf
- `Checklist: Task 3 — CPU & Memory Monitor` --references--> `Monitor Overhead (< 2% of one core)`  [INFERRED]
  docs/CHECKLIST.pdf → docs/task.pdf
- `Checklist: Task 3 — CPU & Memory Monitor` --references--> `Monitor Unit Tests (pytest)`  [INFERRED]
  docs/CHECKLIST.pdf → docs/task.pdf
- `Checklist: Project Setup (Qt, CMake, C++17, repository)` --conceptually_related_to--> `Rules & Constraints`  [INFERRED]
  docs/CHECKLIST.pdf → docs/task.pdf
- `Checklist: 10-Minute Trial Run` --references--> `Phases & Review Sessions`  [INFERRED]
  docs/CHECKLIST.pdf → docs/task.pdf

## Hyperedges (group relationships)
- **Resource Monitor Sampling Pipeline** — docs_task_attach_launch, docs_task_os_counters, docs_task_sampler, docs_task_samples_csv, docs_task_threads_csv, docs_task_live_view, docs_task_report [EXTRACTED 1.00]
- **Samples-to-Pixels Waveform Pipeline** — docs_task_signal_generator, docs_task_ring_buffer, docs_task_acquisition, docs_task_decimator, docs_task_waveform_item [EXTRACTED 1.00]
- **Leak Detection Validation** — docs_task_leak_injector, docs_task_run_1_normal, docs_task_run_2_leak, docs_task_memory_growth_rate, docs_task_trust_your_tools [INFERRED 0.95]

## Communities (11 total, 1 thin omitted)

### Community 0 - "Front Panel Waveform Pipeline"
Cohesion: 0.22
Nodes (16): Checklist: Task 2 — Front Panel App, Checklist: Fastest/Slowest Timebase Screenshots with --glitch, Acquisition & Edge Trigger (Normal / Auto), App Unit Tests (Qt Test / GoogleTest), Decimator (min/max per pixel column), Frame Counter, Task 2 — Front Panel App, Glitch Injection (--glitch) (+8 more)

### Community 1 - "Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor"
Cohesion: 0.11
Nodes (30): Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist, Checklist: Task 1 — Architecture & Design, Checklist: Task 3 — CPU & Memory Monitor, Checklist: Task 5 — Documentation, Diagrams & Logs, Checklist: Before the Final Review, Checklist: Logging, Checklist: Project Setup (Qt, CMake, C++17, repository), Checklist: 10-Minute Trial Run (+22 more)

### Community 2 - "CPU and Memory Monitor"
Cohesion: 0.20
Nodes (15): Checklist: Every Created Thread Is Named, Attach / Launch (--pid, --name, -- command), Task 3 — CPU & Memory Monitor, heaptrack (heap memory profiler), Frame Rate in Live Seconds (≥ 30 fps in 99% of samples), Monitor Live View, Memory Growth Rate after Warm-up (--warmup, --leak-threshold), Monitor Overhead (< 2% of one core) (+7 more)

### Community 3 - "Architecture"
Cohesion: 0.07
Nodes (27): 10. Limitations, 11. Open questions for Session 1, 1. Platforms, 2.1 Front panel app (C++17 / QML), 2.2 Resource monitor (Python + psutil), 2. Components, 3.1 Threads, 3.2 Which thread owns each object (+19 more)

### Community 4 - "Soak Test and Leak Validation"
Cohesion: 0.42
Nodes (8): Checklist: Task 4 — 1-Hour Soak Test & Analysis, Leak Injector (--inject-leak), PERFORMANCE.md (deliverable), Run 1 — Normal Soak (expected PASS), Run 2 — Injected Leak Soak (expected FAIL), Run 3 — Single Core Soak (optional, taskset), Task 4 — 1-Hour Soak Test & Analysis, Target Hardware (ARM Cortex-A8 1 GHz, 512 MB RAM, 800×480)

### Community 5 - "Design"
Cohesion: 0.11
Nodes (17): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Components, Context, Data rates (+9 more)

### Community 6 - "Decisions"
Cohesion: 0.14
Nodes (14): D10. Signals and measurements that can meet ±1%, D11. Stats transport: JSON lines on stdout, or a status file, D12. Monitor: single-threaded Python, D13. Changes from the reference architecture, D1. Two worker threads, plus Qt's GUI and render threads, D2. Lock-free single-producer/single-consumer ring buffer per channel, D3. One "latest value" triple buffer for everything else that crosses threads, D4. GUI thread versus render thread (+6 more)

### Community 7 - "Diagrams"
Cohesion: 0.25
Nodes (6): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Diagrams

### Community 8 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 9 - "Tasks"
Cohesion: 0.33
Nodes (5): 1. Architecture document, 2. Diagrams document, 3. Review readiness, Tasks, Workflow follow-up

## Knowledge Gaps
- **1 isolated node(s):** `Gaze Tracking Sample Project`
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 69 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` connect `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` to `Front Panel Waveform Pipeline`, `CPU and Memory Monitor`, `Soak Test and Leak Validation`?**
  _High betweenness centrality (0.075) - this node is a cross-community bridge._
- **What connects `Gaze Tracking Sample Project` to the rest of the system?**
  _1 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` be split into smaller, more focused modules?**
  _Cohesion score 0.10606060606060606 - nodes in this community are weakly interconnected._
- **Why does `Architecture` connect `Architecture` to `Diagrams`?**
  _High betweenness centrality (0.041) - this node is a cross-community bridge._
- **Should `Architecture` be split into smaller, more focused modules?**
  _Cohesion score 0.07407407407407407 - nodes in this community are weakly interconnected._
- **Why does `Task 2 — Front Panel App` connect `Front Panel Waveform Pipeline` to `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor`, `CPU and Memory Monitor`, `Soak Test and Leak Validation`?**
  _High betweenness centrality (0.031) - this node is a cross-community bridge._
- **Should `Design` be split into smaller, more focused modules?**
  _Cohesion score 0.1111111111111111 - nodes in this community are weakly interconnected._