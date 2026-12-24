# Tasks

## 1. Logger and options

- [x] 1.1 Implement the options; verify `tst_options` covers defaults, every flag, the leak rate with and without a value, and invalid values
- [x] 1.2 Implement the logger; verify `tst_logger` checks the line format, thread names, the kept previous log, an unusable path, and a captured QML warning
- [x] 1.3 Implement the settings log; verify a test sees old and new values

## 2. Measuring

- [x] 2.1 Implement the stage timer; verify its two-thread test loses no measurement, in the `tsan` build too
- [x] 2.2 Time the signal path and frames, and write the once-per-second summary and the memory line; verify values are plausible in a real run, and measure the cost of the memory read
- [x] 2.3 Log the configuration, buffer sizes and record table at start-up; verify them against the memory budget

## 3. Stats

- [x] 3.1 Implement the non-blocking writer; verify a full pipe drops the line without waiting, that lines flow again after reading, and that a closed pipe is survived
- [x] 3.2 Implement the stats publisher; verify the line format, live rule, sequence numbers, and that a file reader always sees one complete line

## 4. Soak and leak

- [x] 4.1 Implement the soak driver; verify equal sequences for equal seeds, all intervals within 2 to 5 s, that every step is a real change, and that Run follows Stop
- [x] 4.2 Implement the leak injector; verify the leaked amount against the rate with a simulated clock, and the growth of USS

## 5. Integration checks

- [x] 5.1 Build in `~/build/scope`, run all tests, and the `tsan` build; verify no warnings and no failures
- [x] 5.2 Run `--soak --seed 42 --inject-leak 50 --stats stdout` for 3 minutes with `GALLIUM_DRIVER=d3d12`; verify one line per second, soak changes in the log, and USS growth close to 50 KB/min after the first minute
  - Result: the first two passed. In 3 minutes USS grew by only 30 KB/min, because the app's own memory dropped by 108 KB near the end; the run without a leak dropped by 128 KB at the same point. Over 8 minutes: 52.4 KB/min with the leak, -5.7 KB/min without.
- [x] 5.3 Update `README.md` with flags and examples, and verify the examples; update `docs/ARCHITECTURE.md` and compare it with the code
- [x] 5.4 Run `graphify update .`; verify the graph contains the new C++ files

## Workflow follow-up

- Commit when everything passes.
- Archive this change when the user asks.
