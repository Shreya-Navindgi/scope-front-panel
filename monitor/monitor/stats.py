"""The panel's own status lines: parsing, and deciding whether they are still current."""

import json
import math
import os
from dataclasses import dataclass

STALE_NS = 2_500_000_000
MAX_LINE = 65536
PREFIX = "@stats "


@dataclass(frozen=True)
class AppStats:
    seq: int
    fps: float
    live: bool
    state: str
    timebase_s_div: float
    acq_per_s: float | None = None
    dropped_blocks: int | None = None
    renderer: str = ""


def _number(value) -> float | None:
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
        return None
    return value


def parse_line(line: str) -> AppStats | None:
    """None if this is not a complete status line."""
    line = line.strip().removeprefix(PREFIX)
    if not line.startswith("{"):
        return None
    try:
        data = json.loads(line)
    except (ValueError, RecursionError):
        return None
    seq, fps = _number(data.get("seq")), _number(data.get("fps"))
    timebase, state = _number(data.get("timebase_s_div")), data.get("state")
    if seq is None or fps is None or timebase is None or not isinstance(state, str):
        return None
    dropped = _number(data.get("dropped_blocks"))
    return AppStats(
        seq=int(seq), fps=fps, live=data.get("live") is True, state=state,
        timebase_s_div=timebase, acq_per_s=_number(data.get("acq_per_s")),
        dropped_blocks=None if dropped is None else int(dropped),
        renderer=str(data.get("renderer") or ""),
    )


class StatsReader:
    """Keeps the newest line and when its number first appeared."""

    def __init__(self):
        self._latest: AppStats | None = None
        self._seen_ns = 0
        self._partial = b""
        self.renderer = ""

    def accept(self, stats: AppStats, now_ns: int) -> None:
        if self._latest is None or stats.seq != self._latest.seq:
            self._latest = stats
            self._seen_ns = now_ns
            self.renderer = stats.renderer or self.renderer

    def feed(self, data: bytes, now_ns: int) -> list[str]:
        """Takes output of the app in pieces of any size. Returns lines that are not stats."""
        *lines, self._partial = (self._partial + data).split(b"\n")
        self._partial = self._partial[-MAX_LINE:]
        others = []
        for raw in lines:
            line = raw.decode("utf-8", errors="replace")
            stats = parse_line(line)
            if stats:
                self.accept(stats, now_ns)
            elif line.strip():
                others.append(line)
        return others

    def current(self, now_ns: int) -> AppStats | None:
        """The newest line, or None if no new one has come for a while."""
        if self._latest is None or now_ns - self._seen_ns > STALE_NS:
            return None
        return self._latest


class StatsFile:
    """The one-line file of an app that was already running.

    It may be left over from an earlier run, so the number found first counts
    only once it has changed.
    """

    def __init__(self, path: str, reader: StatsReader):
        self._path = path
        self._reader = reader
        self._first_seq = self._read_seq()

    def _read(self) -> AppStats | None:
        try:
            with open(self._path, encoding="utf-8", errors="replace") as file:
                return parse_line(file.read(MAX_LINE))
        except OSError:
            return None

    def _read_seq(self) -> int | None:
        stats = self._read()
        return stats.seq if stats else None

    def poll(self, now_ns: int) -> None:
        stats = self._read()
        if stats is None or stats.seq == self._first_seq:
            return
        self._first_seq = None
        self._reader.accept(stats, now_ns)


def read_available(fd: int) -> bytes | None:
    """What a non-blocking pipe holds now. None if the other end is closed."""
    chunks = []
    while True:
        try:
            chunk = os.read(fd, MAX_LINE)
        except BlockingIOError:
            return b"".join(chunks)
        if not chunk:
            return b"".join(chunks) or None
        chunks.append(chunk)
        if len(chunks) >= 16:  # leave the rest for the next round
            return b"".join(chunks)
