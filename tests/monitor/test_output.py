import csv
import os

from monitor.live import HISTORY_S, LiveView, trend
from monitor.output import RunFiles, Sample
from monitor.procfs import ThreadCpu
from monitor.stats import AppStats

S = 1_000_000_000
EXAMPLE_FROM_THE_TASK = ("t_s,timestamp,proc_cpu_pct,sys_cpu_pct,rss_mb,uss_mb,pss_mb,threads,open_handles,"
                         "sys_avail_mb,app_fps,app_state,timebase_s_div")


def sample(t=1.0, app=True, cpu=36.9):
    return Sample(
        t_s=t, timestamp="2026-12-21T10:15:01.000Z", cpu_pct=cpu, system_cpu_pct=11.8, rss_kb=146022,
        uss_kb=121139, pss_kb=123904, private_dirty_kb=81000, threads=14, open_files=37, available_mb=9820.9,
        late_ms=0.4, name="scope-panel",
        app=AppStats(5, 60.0, True, "running", 0.00001, 59.0, 0, "GPU") if app else None,
        thread_cpu=[ThreadCpu(48211, "scope-panel", 9.8), ThreadCpu(48212, "odd, name", 1)])


def test_columns(tmp_path):
    files = RunFiles(tmp_path, S, 0)
    files.write(sample())
    files.write(sample(2, app=False, cpu=None))
    files.close()
    text = (tmp_path / "samples.csv").read_text()
    assert text.startswith(EXAMPLE_FROM_THE_TASK + ",private_dirty_mb,")
    first, second = csv.DictReader(text.splitlines())
    assert (first["t_s"], first["proc_cpu_pct"], first["app_fps"], first["app_state"]) == (
        "1.000", "36.9", "60", "running")
    assert float(first["timebase_s_div"]) == 0.00001
    assert abs(float(first["uss_mb"]) * 1024 - 121139) < 1  # good to 1 KB
    assert (first["app_live"], first["app_seq"], first["app_dropped_blocks"]) == ("true", "5", "0")
    assert {second[key] for key in ("proc_cpu_pct", "app_fps", "app_state", "timebase_s_div", "app_live",
                                    "app_seq")} == {""}
    threads = list(csv.reader((tmp_path / "threads.csv").read_text().splitlines()))
    assert threads[:3] == [["t_s", "tid", "thread_name", "cpu_pct"], ["1.000", "48211", "scope-panel", "9.8"],
                           ["1.000", "48212", "odd, name", "1.0"]]


def test_flushed_at_least_every_10_seconds(tmp_path):
    for interval in (S // 10, S, 3 * S, 10 * S):
        folder = tmp_path / str(interval)
        folder.mkdir()
        files = RunFiles(folder, interval, 0)
        flushed = [now for now in range(0, 100 * S, interval) if files.flush_if_due(now) is not None]
        assert all(after - before <= 10 * S for before, after in zip([0, *flushed], flushed))
        assert len(flushed) <= 13
        files.write(sample())
        files.flush()
        assert (folder / "samples.csv").read_text().count("\n") == 2
        files.close()


def test_trend():
    assert trend([(0, 0), (60, 10)], 60, 10, 0, 10) == "         █"
    assert trend([(59, 0.0), (59.5, None)], 60, 6, 0, 10) == "     ▁"


def test_live_view_keeps_one_minute_only():
    read, write = os.pipe()
    view = LiveView(write, 3600, 0.1)
    assert not view.enabled  # not a terminal
    view.enabled = True
    for n in range(3000):
        view.update(sample(n / 10), 0, 0)
        if n % 5 == 0:
            os.read(read, 65536)
    assert len(view._history) == HISTORY_S * 10 + 1
    text = "\n".join(view.render(sample(299.9), 1, 2, 80))
    assert "scope-panel  04:59 / 60:00  late 1  missed 2" in text
    assert "118.3 MB" in text and "running" in text
    assert all(len(line) < 80 for line in text.splitlines()[:4])
    os.close(read)
    os.close(write)
