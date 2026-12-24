"""One monitoring run, from finding the target to the report."""

import logging
import os
import selectors
import shlex
import signal
import sys
import time
from datetime import datetime, timezone

import psutil

from monitor import machine, procfs
from monitor.cli import Options
from monitor.live import LiveView
from monitor.output import RunFiles, Sample, write_run_info
from monitor.schedule import Schedule, Wake
from monitor.stats import StatsFile, StatsReader, read_available
from monitor.target import Target, TargetError, find_by_name

log = logging.getLogger("monitor")

MAX_EVENTS = 500
MAX_LOGGED_LINES = 20
STATS_FILE_POLL_NS = 500_000_000
CLOSING_S = 2


def _utc_now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z")


class Signals:
    """Ctrl+C and termination requests, as a file descriptor to wait on."""

    NUMBERS = (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)

    def __init__(self):
        self.received: signal.Signals | None = None
        self.fd, self._write_fd = os.pipe2(os.O_NONBLOCK | os.O_CLOEXEC)
        self._old_fd = signal.set_wakeup_fd(self._write_fd, warn_on_full_buffer=False)
        self._old = {number: signal.signal(number, self._handle) for number in self.NUMBERS}

    def _handle(self, number, _frame):
        self.received = self.received or signal.Signals(number)

    def restore(self) -> None:
        for number, handler in self._old.items():
            signal.signal(number, handler)
        signal.set_wakeup_fd(self._old_fd)
        os.close(self.fd)
        os.close(self._write_fd)


class OwnUse:
    """CPU and memory of the monitor itself, from the first sample to the last."""

    def __init__(self):
        self._wall = time.monotonic()
        self._cpu = time.process_time()
        self.start_kb = self.last_kb = self.peak_kb = procfs.read_memory(os.getpid()).uss_kb

    def note_memory(self) -> None:
        self.last_kb = procfs.read_memory(os.getpid()).uss_kb
        self.peak_kb = max(self.peak_kb, self.last_kb)

    def summary(self) -> dict:
        wall = time.monotonic() - self._wall
        return {
            "cpu_pct": round((time.process_time() - self._cpu) / wall * 100, 3) if wall > 0 else None,
            "uss_start_kb": self.start_kb, "uss_end_kb": self.last_kb, "uss_peak_kb": self.peak_kb,
        }


class Run:
    def __init__(self, options: Options, target: Target, signals: Signals):
        self._options = options
        self._target = target
        self._signals = signals
        self._stats = StatsReader()
        self._stats_file = StatsFile(options.stats_file, self._stats) if options.stats_file else None
        self._cpu = procfs.CpuMeter()
        self._other_lines = 0
        self.events: list[dict] = []
        self.dropped_events = 0
        self.samples = self.late = self.missed = 0
        self.qt = ""
        self.command_line = ""

        self._selector = selectors.DefaultSelector()
        self._selector.register(target.exit_fd, selectors.EVENT_READ)
        self._selector.register(signals.fd, selectors.EVENT_READ)
        if target.stdout_fd is not None:
            self._selector.register(target.stdout_fd, selectors.EVENT_READ)

    @property
    def renderer(self) -> str:
        return self._stats.renderer

    def _event(self, kind: str, t_ns: int, text: str) -> None:
        if len(self.events) < MAX_EVENTS:
            self.events.append({"t_s": round((t_ns - self._t0) / 1e9, 3), "timestamp": _utc_now(),
                                "kind": kind, "text": text})
        else:
            self.dropped_events += 1

    def _read_stdout(self) -> None:
        data = read_available(self._target.stdout_fd)
        if data is None:
            log.info("the app closed its stdout")
            self._selector.unregister(self._target.stdout_fd)
            return
        for line in self._stats.feed(data, time.monotonic_ns()):
            self._other_lines += 1
            if self._other_lines <= MAX_LOGGED_LINES:
                log.info("other output of the app: %s", line[:500])

    def _wait_until(self, due_ns: int) -> str | None:
        """Handles everything that happens before then. Returns why the run must end, if it must."""
        while True:
            if self._signals.received:
                return "interrupted"
            now = time.monotonic_ns()
            if now >= due_ns and not self._target.has_ended():
                return None
            until = due_ns
            if self._stats_file:
                until = min(until, now + STATS_FILE_POLL_NS)
            ready = {key.fd for key, _ in self._selector.select(max(0, until - now) / 1e9)}
            if self._target.stdout_fd in ready:
                self._read_stdout()
            if self._stats_file:
                self._stats_file.poll(time.monotonic_ns())
            if self._target.exit_fd in ready:
                return "target ended"

    def _take_sample(self, wake: Wake, now_ns: int) -> Sample:
        pid = self._target.pid
        stat = self._target.read_stat()
        threads = procfs.read_threads(pid)
        cpu, thread_cpu = self._cpu.update(now_ns, stat.cpu_ticks, threads)
        memory = procfs.read_memory(pid)
        system_cpu = psutil.cpu_percent()
        return Sample(
            t_s=(now_ns - self._t0) / 1e9, timestamp=_utc_now(), cpu_pct=cpu,
            system_cpu_pct=None if cpu is None else system_cpu,
            rss_kb=memory.rss_kb, uss_kb=memory.uss_kb, pss_kb=memory.pss_kb,
            private_dirty_kb=memory.private_dirty_kb, threads=stat.threads,
            open_files=procfs.count_open_files(pid),
            available_mb=psutil.virtual_memory().available / 2**20,
            late_ms=wake.late_ns / 1e6, name=stat.name, app=self._stats.current(now_ns),
            thread_cpu=thread_cpu)

    def _note_timing(self, wake: Wake, now_ns: int) -> None:
        if wake.missed:
            self.missed += wake.missed
            text = f"{wake.missed} sample(s) missed"
            log.warning("gap: %s before t=%.3f s", text, (now_ns - self._t0) / 1e9)
            self._event("gap", now_ns, text)
        if wake.is_late:
            self.late += 1
            log.warning("late: sample %d by %.1f ms", wake.index, wake.late_ns / 1e6)
            self._event("late", now_ns, f"Sample {wake.index} was {wake.late_ns / 1e6:.1f} ms late")

    def _learn_about_target(self) -> None:
        # Not at the start, when "env" or "taskset" may not have become the app yet.
        if not self.qt:
            self.qt = machine.qt_version(self._target.pid)
        if not self.command_line:
            try:
                self.command_line = shlex.join(psutil.Process(self._target.pid).cmdline())
                log.info("target: PID %d | command: %s | Qt: %s", self._target.pid,
                         self.command_line, self.qt or "not found")
            except psutil.Error:
                pass

    def sample_all(self) -> tuple[str, dict]:
        """Samples until the run is over. Returns the reason and the monitor's own use."""
        options = self._options
        psutil.cpu_percent()  # starts its first measuring period
        self._t0 = time.monotonic_ns()
        own = OwnUse()
        schedule = Schedule(self._t0, options.interval_ns, options.duration_ns)
        files = RunFiles(options.out, options.interval_ns, self._t0)
        live = LiveView(sys.stdout.fileno(), options.duration_ns / 1e9, options.interval_ns / 1e9)
        live.enabled = live.enabled and options.live
        try:
            while True:
                reason = self._wait_until(schedule.next_due_ns())
                if reason:
                    return reason, own.summary()
                now = time.monotonic_ns()
                wake = schedule.wake(now)
                self._note_timing(wake, now)
                if wake.index is None:
                    if now >= schedule.end_ns:
                        return "duration reached", own.summary()
                    continue
                try:
                    sample = self._take_sample(wake, now)
                except procfs.ProcessGone:
                    # Its files vanish shortly before the kernel reports the exit.
                    self._target.has_ended(CLOSING_S)
                    return "target ended", own.summary()
                files.write(sample)
                self.samples += 1
                live.update(sample, self.late, self.missed)
                flush_ms = files.flush_if_due(now)
                if flush_ms is not None:
                    own.note_memory()
                    log.info("flushed in %.1f ms: %d samples, %d late, %d missed", flush_ms,
                             self.samples, self.late, self.missed)
                    self._learn_about_target()
        finally:
            if not self.command_line:
                self._learn_about_target()
            files.close()

    def finish(self, reason: str) -> dict:
        """Stops the target if needed and describes the end of the run."""
        now = time.monotonic_ns()
        end = {"reason": reason, "exit_code": None, "signal": None, "by_itself": False}
        if reason == "target ended":
            end["by_itself"] = True
            if self._target.stdout_fd is not None and self._target.stdout_fd in self._selector.get_map():
                self._read_stdout()
            status = self._target.exit_status()
            if status is None:
                text, kind = "The app ended. Its exit code is known only to the program that started it", "exit"
            elif status < 0:
                end["signal"] = _signal_name(-status)
                text, kind = f"The app crashed: ended by {end['signal']}", "crash"
            else:
                end["exit_code"] = status
                text, kind = f"The app exited with code {status}", "exit"
            log.log(logging.INFO if status == 0 else logging.ERROR, "%s", text)
        else:
            if reason == "interrupted":
                text = f"Run ended early by {self._signals.received.name}"
            else:
                text = "Planned duration reached"
            kind = "end"
            text += f"; app {self._target.stop()}"
            log.info("%s", text)
        # Always listed, even if there were too many events before.
        self.events.append({"t_s": round((now - self._t0) / 1e9, 3), "timestamp": _utc_now(),
                            "kind": kind, "text": text})
        end["text"] = text
        return end


def _signal_name(number: int) -> str:
    try:
        return signal.Signals(number).name
    except ValueError:
        return f"signal {number}"


def _start_logging(options: Options) -> None:
    options.log.parent.mkdir(parents=True, exist_ok=True)
    formatter = logging.Formatter("%(asctime)s.%(msecs)03dZ %(levelname)-7s %(message)s", "%Y-%m-%dT%H:%M:%S")
    formatter.converter = time.gmtime
    handler = logging.FileHandler(options.log, mode="w", encoding="utf-8")
    handler.setFormatter(formatter)
    log.addHandler(handler)
    log.setLevel(logging.INFO)
    log.propagate = False


def run(options: Options) -> int:
    """Returns 0 if the run went as planned, 1 on failure, 3 if the app ended by itself."""
    if (options.out / "samples.csv").exists():
        raise TargetError(f"{options.out} already contains a run. Choose another folder with --out.")
    # Before anything is created, so that a wrong name leaves nothing behind.
    pid = find_by_name(options.name) if options.name else options.pid
    target = Target.attach(pid) if pid is not None else None

    options.out.mkdir(parents=True, exist_ok=True)
    _start_logging(options)
    started_as = shlex.join(sys.orig_argv)
    (options.out / "command.txt").write_text(f"{started_as}\n", encoding="utf-8")
    config = {
        "duration_s": options.duration_ns / 1e9, "interval_s": options.interval_ns / 1e9,
        "warmup_s": options.warmup_ns / 1e9, "leak_threshold_kb_min": options.leak_threshold,
    }
    log.info("command: %s", started_as)
    log.info("configuration: %s", " | ".join(f"{key}: {value:g}" for key, value in config.items()))
    log.info("cost per sample: O(threads + mapped pages) in time; the monitor's memory is O(1) in the run length")
    if options.warmup_ns >= options.duration_ns:
        log.warning("the warm-up is as long as the run, so there will be no leak verdict")

    signals = Signals()
    try:
        if target is None:
            target = Target.launch(options.command, options.out / "app-stderr.log")
        log.info("%s PID %d | stats: %s", "launched" if target.launched else "attached to", target.pid,
                 "stdout" if target.launched else options.stats_file or "none")
        this_run = Run(options, target, signals)
        info = {"config": config, "started": _utc_now(), "pid": target.pid, "end": None}
        write_run_info(options.out, info)
        try:
            reason, own = this_run.sample_all()
        except BaseException:
            log.exception("sampling failed")
            target.stop()
            raise
        end = this_run.finish(reason)
        info |= {
            "end": end, "samples": this_run.samples, "late": this_run.late, "missed": this_run.missed,
            "events": this_run.events, "events_not_listed": this_run.dropped_events, "own": own,
            "target_command": this_run.command_line,
        }
        write_run_info(options.out, info)
        (options.out / "machine.txt").write_text(
            machine.describe(this_run.renderer, this_run.qt), encoding="utf-8")
        log.info("sampling done: %d samples, %d late, %d missed | own CPU %.2f%% of one core, "
                 "own memory %.1f MB, peak %.1f MB", this_run.samples, this_run.late, this_run.missed,
                 own["cpu_pct"] or 0, own["uss_end_kb"] / 1024, own["uss_peak_kb"] / 1024)
    finally:
        signals.restore()

    # Loads matplotlib, so only now, when nothing is measured any more.
    from monitor.report import write_report
    try:
        summary = write_report(options.out)
    except Exception:
        log.exception("the report failed")
        print(f"monitor: the report failed, see {options.log}. The data is complete; "
              f"try again with: python -m monitor.report {shlex.quote(str(options.out))}", file=sys.stderr)
        return 1
    log.info("report written: %s", summary)
    print(f"{end['text']}.\n{summary}\nReport: {options.out / 'report.html'}")
    return 3 if end["by_itself"] else 0
