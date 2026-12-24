"""Console view: current values and the last 60 seconds. Memory use is constant."""

import os
import select
import shutil
from collections import deque

from monitor.output import Sample

HISTORY_S = 60
REDRAW_S = 0.5
BARS = "▁▂▃▄▅▆▇█"


def trend(points: list[tuple[float, float | None]], now: float, width: int,
          low: float, high: float) -> str:
    """One character per time slot: the mean of its values, or a space if there are none."""
    slots: list[list[float]] = [[] for _ in range(width)]
    for t, value in points:
        position = width - 1 - int((now - t) * width / HISTORY_S)
        if value is not None and 0 <= position < width:
            slots[position].append(value)
    span = high - low or 1
    text = ""
    for values in slots:
        if not values:
            text += " "
            continue
        level = (sum(values) / len(values) - low) / span
        text += BARS[min(len(BARS) - 1, max(0, int(level * len(BARS))))]
    return text


def _clock(seconds: float) -> str:
    return f"{int(seconds) // 60:02d}:{int(seconds) % 60:02d}"


class LiveView:
    def __init__(self, fd: int, duration_s: float, interval_s: float):
        self._fd = fd
        self._duration_s = duration_s
        # Only 60 s are ever kept, however long the run.
        self._history: deque[tuple[float, float | None, float, float | None]] = deque(
            maxlen=int(HISTORY_S / interval_s) + 1)
        self._lines = 0
        self._drawn_s = -REDRAW_S
        self.enabled = os.isatty(fd)

    def update(self, sample: Sample, late: int, missed: int) -> None:
        if not self.enabled:
            return
        self._history.append((sample.t_s, sample.cpu_pct, sample.uss_kb / 1024,
                              sample.app.fps if sample.app else None))
        if sample.t_s - self._drawn_s < REDRAW_S:
            return
        # A paused terminal (Ctrl+S) must not hold up the next sample.
        if not select.select([], [self._fd], [], 0)[1]:
            return
        self._drawn_s = sample.t_s
        columns = shutil.get_terminal_size().columns
        lines = [line[:columns - 1] for line in self.render(sample, late, missed, columns)]
        up = f"\x1b[{self._lines}A" if self._lines else ""
        self._lines = len(lines)
        os.write(self._fd, (up + "".join(f"\r{line}\x1b[K\n" for line in lines)).encode())

    def render(self, sample: Sample, late: int, missed: int, columns: int) -> list[str]:
        now = sample.t_s
        width = max(10, min(HISTORY_S, columns - 44))
        recent = [row for row in self._history if now - row[0] <= HISTORY_S]

        def line(label: str, column: int, value: str, unit: str, from_zero: bool) -> str:
            points = [(row[0], row[column]) for row in recent]
            known = [v for _, v in points if v is not None]
            if not known:
                return f"{label:<8}{'---':>8} {unit}"
            low, high = min(known), max(known)
            # Memory changes little, so its trend shows a range of at least 1 MB.
            bottom, top = (0, high) if from_zero else (low, max(high, low + 1))
            return (f"{label:<8}{value:>8} {unit:<4} {trend(points, now, width, bottom, top)}"
                    f" {low:.1f}–{high:.1f}")

        app = sample.app
        busiest = sorted(sample.thread_cpu, key=lambda thread: -thread.percent)[:4]
        state = f"{app.state}, {app.timebase_s_div:g} s/div" if app else "no current data"
        return [
            f"{sample.name}  {_clock(now)} / {_clock(self._duration_s)}"
            f"  late {late}  missed {missed}",
            line("CPU", 1, "---" if sample.cpu_pct is None else f"{sample.cpu_pct:.1f}", "%", True),
            line("Memory", 2, f"{sample.uss_kb / 1024:.1f}", "MB", False),
            line("Frames", 3, f"{app.fps:.0f}" if app else "---", "fps", True),
            f"Panel   {state}",
            "Threads " + ("  ".join(f"{t.name} {t.percent:.1f}%" for t in busiest) or "---"),
            f"System  CPU {'---' if sample.system_cpu_pct is None else f'{sample.system_cpu_pct:.0f}%'}"
            f" of all cores, {sample.available_mb:.0f} MB available",
        ]
