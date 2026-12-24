"""Reads one process from /proc. The target device can use the same files."""

import os
from dataclasses import dataclass

TICKS_PER_SECOND = os.sysconf("SC_CLK_TCK")


class ProcessGone(Exception):
    pass


@dataclass(frozen=True)
class Stat:
    name: str
    state: str
    cpu_ticks: int  # user + system
    threads: int
    start_ticks: int  # after boot; with the PID, identifies a process


def parse_stat(text: str) -> Stat:
    """/proc/<pid>/stat or /proc/<pid>/task/<tid>/stat.

    The name is in brackets and may itself contain spaces and brackets.
    """
    opening, closing = text.index("("), text.rindex(")")
    rest = text[closing + 1:].split()  # rest[0] is field 3 of the manual page
    return Stat(
        name=text[opening + 1:closing],
        state=rest[0],
        cpu_ticks=int(rest[11]) + int(rest[12]),
        threads=int(rest[17]),
        start_ticks=int(rest[19]),
    )


@dataclass(frozen=True)
class Memory:
    rss_kb: int
    pss_kb: int
    uss_kb: int
    private_dirty_kb: int


def parse_smaps_rollup(text: str) -> Memory:
    values = {}
    for line in text.splitlines()[1:]:
        key, _, value = line.partition(":")
        values[key] = int(value.split()[0])
    dirty = values["Private_Dirty"]
    return Memory(values["Rss"], values["Pss"], values["Private_Clean"] + dirty, dirty)


def _read(path: str) -> str:
    try:
        with open(path, encoding="utf-8", errors="replace") as file:
            return file.read()
    except (FileNotFoundError, ProcessLookupError):
        raise ProcessGone(path) from None


def read_stat(pid: int) -> Stat:
    return parse_stat(_read(f"/proc/{pid}/stat"))


def read_memory(pid: int) -> Memory:
    text = _read(f"/proc/{pid}/smaps_rollup")
    if "Private_Dirty" not in text:
        raise ProcessGone("the process has no memory left")
    return parse_smaps_rollup(text)


def read_threads(pid: int) -> dict[int, Stat]:
    try:
        tids = os.listdir(f"/proc/{pid}/task")
    except (FileNotFoundError, ProcessLookupError):
        raise ProcessGone(str(pid)) from None
    threads = {}
    for tid in tids:
        try:
            threads[int(tid)] = parse_stat(_read(f"/proc/{pid}/task/{tid}/stat"))
        except ProcessGone:
            pass  # this thread ended just now
    return threads


def count_open_files(pid: int) -> int:
    try:
        return len(os.listdir(f"/proc/{pid}/fd"))
    except (FileNotFoundError, ProcessLookupError):
        raise ProcessGone(str(pid)) from None


@dataclass(frozen=True)
class ThreadCpu:
    tid: int
    name: str
    percent: float


class CpuMeter:
    """CPU use since the previous call. 100% means one core."""

    def __init__(self, ticks_per_second: int = TICKS_PER_SECOND):
        self._ticks_per_second = ticks_per_second
        self._previous: tuple[int, int, dict[tuple[int, int], int]] | None = None

    def update(self, now_ns: int, process_ticks: int,
               threads: dict[int, Stat]) -> tuple[float | None, list[ThreadCpu]]:
        # The start time tells a new thread from an old one with the same TID.
        ticks = {(tid, stat.start_ticks): stat.cpu_ticks for tid, stat in threads.items()}
        previous, self._previous = self._previous, (now_ns, process_ticks, ticks)
        if previous is None or now_ns <= previous[0]:
            return None, []
        then_ns, process_before, ticks_before = previous
        scale = 100 / self._ticks_per_second / ((now_ns - then_ns) / 1e9)
        # A thread without a previous value has started since then, from zero.
        per_thread = [
            ThreadCpu(tid, stat.name,
                      (stat.cpu_ticks - ticks_before.get((tid, stat.start_ticks), 0)) * scale)
            for tid, stat in sorted(threads.items())
        ]
        return (process_ticks - process_before) * scale, per_thread
