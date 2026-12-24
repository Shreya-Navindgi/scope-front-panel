"""Real runs of a few seconds against small stand-ins for the panel."""

import csv
import json
import os
import signal
import subprocess
import sys
import time

import psutil
import pytest

APP = """
import json, sys, time
end = time.monotonic() + float(sys.argv[1])
seq = 0
print("not a stats line", flush=True)
while time.monotonic() < end:
    seq += 1
    text = json.dumps({"seq": seq, "fps": 60, "live": True, "state": "running", "timebase_s_div": 0.001,
                       "renderer": "Test GPU"})
    if len(sys.argv) > 3:
        open(sys.argv[3], "w").write(text)
    else:
        print(text, flush=True)
    time.sleep(0.1)
exec(sys.argv[2])
"""


def app(seconds, last="pass", *more):
    return [sys.executable, "-c", APP, str(seconds), last, *more]


def monitor(out, *arguments, **options):
    return subprocess.Popen([sys.executable, "-m", "monitor", "--interval", "100ms", "--out", str(out), *arguments],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, **options)


def finish(process):
    output, errors = process.communicate(timeout=60)
    return process.returncode, output, errors


def info(out):
    return json.loads((out / "run.json").read_text())


def samples(out):
    return list(csv.DictReader((out / "samples.csv").open()))


def wait_for(path):
    for _ in range(200):
        if path.exists():
            return
        time.sleep(0.05)
    raise AssertionError(f"{path} did not appear")


def test_planned_end(tmp_path):
    out = tmp_path / "run"
    code, output, errors = finish(monitor(out, "--duration", "2s", "--", *app(60)))
    assert (code, errors) == (0, "")
    assert "\x1b" not in output and "NO VERDICT" in output
    rows = samples(out)
    assert abs(len(rows) - 20) <= 1
    assert rows[0]["proc_cpu_pct"] == "" and rows[-1]["proc_cpu_pct"] != ""
    assert rows[-1]["app_state"] == "running" and rows[-1]["app_fps"] == "60"
    assert info(out)["end"]["text"] == "Planned duration reached; app stopped by the monitor"
    assert info(out)["samples"] == len(rows)
    assert {"samples.csv", "threads.csv", "run.json", "report.html", "charts.png", "monitor.log", "command.txt",
            "machine.txt"} <= {path.name for path in out.iterdir()}
    assert "Test GPU" in (out / "machine.txt").read_text()
    assert "-m monitor --interval 100ms" in (out / "command.txt").read_text()
    log = (out / "monitor.log").read_text()
    assert "interval_s: 0.1" in log and "other output of the app: not a stats line" in log
    assert not [p for p in psutil.process_iter(["cmdline"]) if APP in (p.info["cmdline"] or [])]

    # The same folder again
    code, _, errors = finish(monitor(out, "--duration", "2s", "--", *app(60)))
    assert code == 1 and "already contains a run" in errors
    assert len(samples(out)) == len(rows)

    # The report can be made again, also without the files that a killed monitor leaves out
    for name in ("report.html", "run.json", "machine.txt"):
        (out / name).unlink()
    subprocess.run([sys.executable, "-m", "monitor.report", str(out)], check=True, capture_output=True)
    assert "the monitor did not finish this run" in (out / "report.html").read_text()


@pytest.mark.parametrize("last, kind, text", [
    ("sys.exit(7)", "exit", "exited with code 7"),
    ("import os, signal; os.kill(os.getpid(), signal.SIGSEGV)", "crash", "crashed: ended by SIGSEGV"),
])
def test_app_ends_by_itself(tmp_path, last, kind, text):
    out = tmp_path / "run"
    started = time.monotonic()
    code, output, _ = finish(monitor(out, "--duration", "60s", "--", *app(1, last)))
    assert code == 3 and time.monotonic() - started < 30
    assert text in output
    event = info(out)["events"][-1]
    assert event["kind"] == kind and text in event["text"]
    assert text in (out / "report.html").read_text() and text in (out / "monitor.log").read_text()


@pytest.mark.parametrize("number", [signal.SIGINT, signal.SIGTERM])
def test_interrupted(tmp_path, number):
    out = tmp_path / "run"
    process = monitor(out, "--duration", "60s", "--", *app(60))
    wait_for(out / "samples.csv")
    time.sleep(1)
    app_pid = info(out)["pid"]
    process.send_signal(number)
    code, output, _ = finish(process)
    assert code == 0 and number.name in output
    assert info(out)["end"]["by_itself"] is False
    assert samples(out) and (out / "report.html").exists()
    assert not psutil.pid_exists(app_pid)


def test_attach_with_stats_file(tmp_path):
    out, stats = tmp_path / "run", tmp_path / "stats.json"
    target = subprocess.Popen(app(60, "pass", str(stats)), stdout=subprocess.DEVNULL)
    try:
        wait_for(stats)
        code, _, errors = finish(monitor(out, "--duration", "2s", "--pid", str(target.pid),
                                         "--stats-file", str(stats)))
        assert (code, errors) == (0, "")
        assert target.poll() is None  # still running
        assert samples(out)[-1]["app_state"] == "running"
        assert "app left running" in info(out)["end"]["text"]
    finally:
        target.kill()
        target.wait()


def test_attached_app_exits(tmp_path):
    out = tmp_path / "run"
    target = subprocess.Popen(app(3), stdout=subprocess.DEVNULL)
    process = monitor(out, "--duration", "60s", "--pid", str(target.pid))
    target.wait()
    code, output, _ = finish(process)
    assert code == 3 and "The app ended" in output
    assert samples(out)[0]["app_fps"] == ""


def test_targets_that_do_not_work(tmp_path):
    out = tmp_path / "run"
    code, _, errors = finish(monitor(out, "--pid", "4194000"))
    assert code == 1 and "no process with PID" in errors
    code, _, errors = finish(monitor(out, "--name", "no-such-app"))
    assert code == 1 and "No running process" in errors
    assert not out.exists()
    code, _, errors = finish(monitor(out, "--", "/no/such/app"))
    assert code == 1 and "Cannot start" in errors
    twins = [subprocess.Popen(["sleep", "61.5"]) for _ in range(2)]
    try:
        code, _, errors = finish(monitor(out, "--name", "sleep"))
        assert code == 1 and all(str(twin.pid) in errors for twin in twins)
    finally:
        for twin in twins:
            twin.kill()
            twin.wait()


def test_stalled_monitor_records_a_gap(tmp_path):
    out = tmp_path / "run"
    process = monitor(out, "--duration", "4s", "--", *app(60))
    wait_for(out / "samples.csv")
    time.sleep(1)
    process.send_signal(signal.SIGSTOP)
    time.sleep(1)
    process.send_signal(signal.SIGCONT)
    assert finish(process)[0] == 0
    run = info(out)
    assert 8 <= run["missed"] <= 11
    assert run["samples"] + run["missed"] == 40
    assert "gap" in [event["kind"] for event in run["events"]]
    assert os.path.getsize(out / "charts.png") > 10_000
