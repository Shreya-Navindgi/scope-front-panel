"""Statistics of a finished run, from its CSV files. No clocks and no charts."""

import csv
import statistics
from dataclasses import dataclass
from pathlib import Path

MIN_FIT_S = 120  # less data after warm-up gives no verdict
SHORT_FIT_S = 480  # steps in the panel's own memory still disturb the result
SLOPE_MISMATCH = 10  # KB per minute
LARGE_STEP_KB = 100  # between two samples
MIN_FPS = 30


@dataclass(frozen=True)
class Spread:
    minimum: float
    mean: float
    p95: float
    maximum: float


def percentile(values: list[float], share: float) -> float:
    """Linear interpolation between the two nearest values."""
    ordered = sorted(values)
    position = share * (len(ordered) - 1)
    below = int(position)
    above = min(below + 1, len(ordered) - 1)
    return ordered[below] + (ordered[above] - ordered[below]) * (position - below)


def spread(values: list[float]) -> Spread | None:
    if not values:
        return None
    return Spread(min(values), statistics.fmean(values), percentile(values, 0.95), max(values))


@dataclass(frozen=True)
class Row:
    t_s: float
    cpu: float | None
    system_cpu: float | None
    rss_mb: float
    uss_mb: float
    pss_mb: float
    dirty_mb: float
    fps: float | None
    live: bool
    seq: int | None


def _optional(text: str) -> float | None:
    return float(text) if text else None


def read_samples(path: Path) -> list[Row]:
    rows = []
    with open(path, newline="", encoding="utf-8") as file:
        for line in csv.DictReader(file):
            # A killed monitor can leave half a row at the end.
            if line["late_ms"] is None:
                break
            seq = _optional(line["app_seq"])
            rows.append(Row(
                float(line["t_s"]), _optional(line["proc_cpu_pct"]), _optional(line["sys_cpu_pct"]),
                float(line["rss_mb"]), float(line["uss_mb"]), float(line["pss_mb"]),
                float(line["private_dirty_mb"]), _optional(line["app_fps"]), line["app_live"] == "true",
                None if seq is None else int(seq)))
    return rows


def read_threads(path: Path) -> dict[str, dict[float, float]]:
    """CPU by thread name and time. Threads with the same name are added up."""
    threads: dict[str, dict[float, float]] = {}
    with open(path, newline="", encoding="utf-8") as file:
        for line in csv.DictReader(file):
            if not line["cpu_pct"]:
                break
            by_time = threads.setdefault(line["thread_name"], {})
            t = float(line["t_s"])
            by_time[t] = by_time.get(t, 0) + float(line["cpu_pct"])
    return threads


def live_fps(rows: list[Row]) -> list[tuple[float, float]]:
    """Time and fps of live seconds, each stats line once however often it was sampled."""
    result = []
    previous = None
    for row in rows:
        if row.seq is not None and row.seq != previous:
            previous = row.seq
            if row.live and row.fps is not None:
                result.append((row.t_s, row.fps))
    return result


def stats_lines_missed(rows: list[Row]) -> int:
    numbers = [row.seq for row in rows if row.seq is not None]
    return sum(max(0, after - before - 1) for before, after in zip(numbers, numbers[1:]))


@dataclass(frozen=True)
class Fit:
    slope: float  # MB per second
    intercept: float

    @property
    def kb_per_minute(self) -> float:
        return self.slope * 1024 * 60


def fit(times: list[float], values: list[float]) -> Fit:
    line = statistics.linear_regression(times, values)
    return Fit(line.slope, line.intercept)


@dataclass(frozen=True)
class Growth:
    verdict: str  # PASS, FAIL or NO VERDICT
    seconds: float  # of data after warm-up
    uss: Fit | None = None
    dirty: Fit | None = None
    step_kb: float = 0  # largest change between two samples
    step_t_s: float = 0
    without_step: Fit | None = None  # USS with that step taken out; for information only

    @property
    def is_short(self) -> bool:
        return self.uss is not None and self.seconds < SHORT_FIT_S

    @property
    def slopes_differ(self) -> bool:
        return (self.uss is not None and self.dirty is not None
                and abs(self.uss.kb_per_minute - self.dirty.kb_per_minute) > SLOPE_MISMATCH)


def growth(rows: list[Row], warmup_s: float, threshold: float) -> Growth:
    after = [row for row in rows if row.t_s >= warmup_s]
    # n samples stand for n intervals, although only n - 1 lie between them.
    seconds = (after[-1].t_s - after[0].t_s) * len(after) / (len(after) - 1) if len(after) > 1 else 0
    if len(after) < 3 or seconds < MIN_FIT_S:
        return Growth("NO VERDICT", seconds)
    times = [row.t_s for row in after]
    uss = fit(times, [row.uss_mb for row in after])
    dirty = fit(times, [row.dirty_mb for row in after])
    values = [row.uss_mb for row in after]
    at = max(range(1, len(values)), key=lambda i: abs(values[i] - values[i - 1]))
    step = values[at] - values[at - 1]
    without_step = fit(times, values[:at] + [value - step for value in values[at:]])
    return Growth("FAIL" if uss.kb_per_minute > threshold else "PASS", seconds, uss, dirty,
                  step * 1024, times[at], without_step)


@dataclass(frozen=True)
class MemoryPoints:
    start: Row
    after_warmup: Row | None
    peak: Row
    end: Row


def memory_points(rows: list[Row], warmup_s: float) -> MemoryPoints:
    return MemoryPoints(rows[0], next((row for row in rows if row.t_s >= warmup_s), None),
                        max(rows, key=lambda row: row.uss_mb), rows[-1])
