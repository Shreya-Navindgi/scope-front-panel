"""Files written while the run is going on."""

import csv
import json
import time
from dataclasses import dataclass, field
from pathlib import Path

from monitor.procfs import ThreadCpu
from monitor.stats import AppStats

FLUSH_NS = 10_000_000_000

SAMPLE_COLUMNS = [
    "t_s", "timestamp", "proc_cpu_pct", "sys_cpu_pct", "rss_mb", "uss_mb", "pss_mb", "threads",
    "open_handles", "sys_avail_mb", "app_fps", "app_state", "timebase_s_div",
    # Not in the task's example, so they come last.
    "private_dirty_mb", "app_live", "app_seq", "app_acq_per_s", "app_dropped_blocks", "late_ms",
]
THREAD_COLUMNS = ["t_s", "tid", "thread_name", "cpu_pct"]


@dataclass(frozen=True)
class Sample:
    t_s: float
    timestamp: str
    cpu_pct: float | None
    system_cpu_pct: float | None
    rss_kb: int
    uss_kb: int
    pss_kb: int
    private_dirty_kb: int
    threads: int
    open_files: int
    available_mb: float
    late_ms: float
    name: str = ""
    app: AppStats | None = None
    thread_cpu: list[ThreadCpu] = field(default_factory=list)


def _number(value: float | None, digits: int) -> str:
    return "" if value is None else f"{value:.{digits}f}"


def sample_row(sample: Sample) -> list:
    app = sample.app
    return [
        f"{sample.t_s:.3f}", sample.timestamp, _number(sample.cpu_pct, 1),
        _number(sample.system_cpu_pct, 1),
        # Three decimals are 1 KB. A slow leak would vanish in fewer.
        *(f"{kb / 1024:.3f}" for kb in (sample.rss_kb, sample.uss_kb, sample.pss_kb)),
        sample.threads, sample.open_files, f"{sample.available_mb:.1f}",
        *((f"{app.fps:g}", app.state, f"{app.timebase_s_div:g}") if app else ("", "", "")),
        f"{sample.private_dirty_kb / 1024:.3f}",
        *(("true" if app.live else "false", app.seq, _number(app.acq_per_s, 1),
           "" if app.dropped_blocks is None else app.dropped_blocks) if app else ("", "", "", "")),
        f"{sample.late_ms:.1f}",
    ]


class RunFiles:
    """The two CSV files. Rows reach the disk at least every 10 seconds."""

    def __init__(self, folder: Path, interval_ns: int, now_ns: int):
        self._samples_file = open(folder / "samples.csv", "x", newline="", encoding="utf-8")
        self._threads_file = open(folder / "threads.csv", "w", newline="", encoding="utf-8")
        self._samples = csv.writer(self._samples_file, lineterminator="\n")
        self._threads = csv.writer(self._threads_file, lineterminator="\n")
        self._samples.writerow(SAMPLE_COLUMNS)
        self._threads.writerow(THREAD_COLUMNS)
        self._interval_ns = interval_ns
        self._flushed_ns = now_ns

    def write(self, sample: Sample) -> None:
        self._samples.writerow(sample_row(sample))
        self._threads.writerows(
            [f"{sample.t_s:.3f}", thread.tid, thread.name, f"{thread.percent:.1f}"]
            for thread in sample.thread_cpu)

    def flush_if_due(self, now_ns: int) -> float | None:
        """Flushes if waiting for the next sample would take too long. Returns the time taken, in ms."""
        if now_ns + self._interval_ns - self._flushed_ns < FLUSH_NS:
            return None
        self._flushed_ns = now_ns
        return self.flush()

    def flush(self) -> float:
        start = time.perf_counter()
        self._samples_file.flush()
        self._threads_file.flush()
        return (time.perf_counter() - start) * 1000

    def close(self) -> None:
        self._samples_file.close()
        self._threads_file.close()


def write_run_info(folder: Path, info: dict) -> None:
    temporary = folder / "run.json.tmp"
    temporary.write_text(json.dumps(info, indent=2) + "\n", encoding="utf-8")
    temporary.replace(folder / "run.json")
