import os
import subprocess
import sys
import time

import psutil
import pytest

from monitor import procfs
from monitor.procfs import CpuMeter, Stat

S = 1_000_000_000


def thread(ticks, name="worker", start=5):
    return Stat(name, "S", ticks, 1, start)


def test_cpu_from_time_deltas():
    meter = CpuMeter(ticks_per_second=100)
    assert meter.update(7 * S, 1000, {1: thread(600, "gui"), 2: thread(400)}) == (None, [])
    # 60 ticks are 0.6 s of CPU time, in 1.5 s.
    process, threads = meter.update(7 * S + S * 3 // 2, 1060, {1: thread(645, "gui"), 2: thread(415)})
    assert process == pytest.approx(40)
    assert [(t.tid, t.name, t.percent) for t in threads] == [
        (1, "gui", pytest.approx(30)), (2, "worker", pytest.approx(10))]


def test_two_full_cores_are_200_percent():
    meter = CpuMeter(ticks_per_second=100)
    meter.update(0, 0, {})
    assert meter.update(S, 200, {})[0] == pytest.approx(200)


def test_new_ended_and_reused_threads():
    meter = CpuMeter(ticks_per_second=100)
    meter.update(0, 0, {1: thread(0), 2: thread(900), 3: thread(50)})
    # 2 ended, 3 is a new thread with an old TID, 4 is new.
    _, threads = meter.update(S, 0, {1: thread(10), 3: thread(20, start=77), 4: thread(30, start=78)})
    assert [(t.tid, t.percent) for t in threads] == [
        (1, pytest.approx(10)), (3, pytest.approx(20)), (4, pytest.approx(30))]


def test_stat_with_an_awkward_name():
    numbers = " ".join(str(n) for n in range(4, 53))
    stat = procfs.parse_stat(f"42 (a) b (c d) S {numbers}\n")
    assert stat == Stat(name="a) b (c d", state="S", cpu_ticks=14 + 15, threads=20, start_ticks=22)


def test_memory():
    text = ("5f-7f ---p 00000000 00:00 0  [rollup]\nRss:  225300 kB\nPss:  194742 kB\n"
            "Private_Clean:  87900 kB\nPrivate_Dirty:  81140 kB\n")
    assert procfs.parse_smaps_rollup(text) == procfs.Memory(225300, 194742, 169040, 81140)


def test_agrees_with_psutil():
    busy = subprocess.Popen([sys.executable, "-c", "while True: pass"])
    try:
        time.sleep(0.3)
        process, meter = psutil.Process(busy.pid), CpuMeter()
        meter.update(time.monotonic_ns(), procfs.read_stat(busy.pid).cpu_ticks, procfs.read_threads(busy.pid))
        process.cpu_percent()
        time.sleep(1)
        ours, threads = meter.update(time.monotonic_ns(), procfs.read_stat(busy.pid).cpu_ticks,
                                     procfs.read_threads(busy.pid))
        assert ours == pytest.approx(process.cpu_percent(), abs=5)
        assert threads[0].percent == pytest.approx(ours, abs=2)
        memory, expected = procfs.read_memory(busy.pid), process.memory_full_info()
        assert memory.uss_kb == pytest.approx(expected.uss / 1024, abs=300)
        assert memory.pss_kb == pytest.approx(expected.pss / 1024, abs=300)
        assert procfs.count_open_files(busy.pid) == process.num_fds()
        assert procfs.read_stat(busy.pid).threads == process.num_threads()
    finally:
        busy.kill()
        busy.wait()
    with pytest.raises(procfs.ProcessGone):
        procfs.read_memory(busy.pid)


def test_own_name_is_found():
    assert procfs.read_stat(os.getpid()).name
