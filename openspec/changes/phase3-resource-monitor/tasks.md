# Tasks

## 1. Core

- [x] 1.1 Create the package with pinned dependencies and options; verify a clean virtual environment gives a working `monitor` and `python -m monitor` from the repository folder, and tests cover limits and unclear targets
- [x] 1.2 Implement the schedule; verify with a fake clock: 3600 ± 1 samples in 60 minutes, no added-up lateness, gaps without bursts
- [x] 1.3 Implement the `/proc` readers and CPU calculation; verify with given numbers, odd thread names, new and reused threads, and against psutil on a real process
- [x] 1.4 Implement the stats reader; verify parsing, partial and foreign lines, stale numbers, and an old file

## 2. Run

- [x] 2.1 Implement attach, launch and stop; verify exit code, crash signal, Ctrl+C, end of duration, that an attached process survives, and that a launched one does not
- [x] 2.2 Implement the CSV files, log, `command.txt` and `machine.txt`; verify columns, the 10 s flush rule, and refusal of a used folder
- [x] 2.3 Implement the live view; verify it on a real terminal and that redirected output is plain

## 3. Report

- [x] 3.1 Implement statistics, fit and verdict; verify on synthetic data with warm-up excluded, live seconds only, and too little data
- [x] 3.2 Implement charts and HTML; verify by looking at them, and that the report can be made again from the files

## 4. Integration checks

- [x] 4.1 Run all tests from a clean virtual environment
- [x] 4.2 Run the 10-minute trial with a 50 KB/min leak; verify 600 ± 1 samples, a complete report, and overhead below 2%
  - Result: 600 samples, none late or missed, complete report, 0.36% of one core. Growth was measured as 245 KB/min, not about 50, because the panel's own memory jumped by 1.6 MB. Without that jump it is 53.5 KB/min. A run without a leak shows the same jump, and also gives FAIL.
- [x] 4.3 Write the target note in `docs/DEPLOYMENT.md`, and verify its field numbers against a real process
- [x] 4.4 Update `README.md`, `docs/ARCHITECTURE.md` and the diagram; verify the commands and compare with the code
- [x] 4.5 Run `graphify update .`; verify the graph contains the new files

## Workflow follow-up

- Commit when everything passes.
- Archive this change when the user asks.
