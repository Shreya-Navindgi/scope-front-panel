from pathlib import Path

import pytest

from monitor.cli import MINUTE, MS, SECOND, parse_arguments


def refused(capsys, *arguments):
    with pytest.raises(SystemExit) as error:
        parse_arguments(list(arguments))
    assert error.value.code == 2
    return capsys.readouterr().err


def test_defaults():
    options = parse_arguments(["--name", "scope-panel"])
    assert (options.duration_ns, options.interval_ns) == (60 * MINUTE, SECOND)
    assert (options.warmup_ns, options.leak_threshold) == (5 * MINUTE, 20)
    assert options.log == options.out / "monitor.log"


@pytest.mark.parametrize("text", ["61m", "60.1m", "3601s", "2h"])
def test_more_than_an_hour_is_refused(capsys, text):
    assert "at most 60 minutes" in refused(capsys, "--duration", text, "--pid", "1")


@pytest.mark.parametrize("text", ["60m", "1h", "3600s"])
def test_exactly_an_hour_is_allowed(text):
    assert parse_arguments(["--duration", text, "--pid", "1"]).duration_ns == 60 * MINUTE


@pytest.mark.parametrize("text", ["99ms", "10.1s", "0s", "1m"])
def test_interval_limits(capsys, text):
    assert "100ms to 10s" in refused(capsys, "--interval", text, "--pid", "1")


def test_interval_range():
    assert parse_arguments(["--interval", "100ms", "--pid", "1"]).interval_ns == 100 * MS
    assert parse_arguments(["--interval", "10s", "--pid", "1"]).interval_ns == 10 * SECOND


@pytest.mark.parametrize("text", ["10", "ten minutes", "-5m", "1e3s", "nan"])
def test_unclear_times_are_refused(capsys, text):
    assert "--duration" in refused(capsys, f"--duration={text}", "--pid", "1")


@pytest.mark.parametrize("arguments", [
    [], ["--pid", "1", "--name", "x"], ["--pid", "1", "--", "x"], ["--"],
    ["--stats-file", "f", "--", "x"], ["--leak-threshold", "nan", "--pid", "1"],
])
def test_unclear_requests_are_refused(capsys, arguments):
    assert "error:" in refused(capsys, *arguments)


def test_flags_after_the_dashes_belong_to_the_app():
    options = parse_arguments(["--out", "r", "--", "env", "A=b", "app", "--duration", "99h", "--", "x"])
    assert options.command == ["env", "A=b", "app", "--duration", "99h", "--", "x"]
    assert options.out == Path("r")
