"""Command line of the monitor."""

import argparse
import re
import sys
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path

from monitor.target import TargetError

MS, SECOND, MINUTE = 1_000_000, 1_000_000_000, 60_000_000_000
UNITS = {"ms": MS, "s": SECOND, "m": MINUTE, "h": 60 * MINUTE}
MAX_DURATION = 60 * MINUTE
MIN_INTERVAL, MAX_INTERVAL = 100 * MS, 10 * SECOND


@dataclass(frozen=True)
class Options:
    pid: int | None
    name: str | None
    command: list[str]
    stats_file: str | None
    duration_ns: int
    interval_ns: int
    warmup_ns: int
    leak_threshold: float  # KB per minute
    out: Path
    log: Path
    live: bool


def parse_time(text: str) -> int:
    """'10m', '1.5s' or '100ms' in nanoseconds."""
    match = re.fullmatch(r"([0-9]+(?:\.[0-9]+)?)(ms|s|m|h)", text)
    if not match:
        raise argparse.ArgumentTypeError(f"'{text}' is not a time; write for example 500ms, 30s or 10m")
    return round(float(match[1]) * UNITS[match[2]])


def _duration(text: str) -> int:
    value = parse_time(text)
    if value > MAX_DURATION:
        raise argparse.ArgumentTypeError(f"{text} is too long; a run can last at most 60 minutes (60m)")
    if value < SECOND:
        raise argparse.ArgumentTypeError(f"{text} is too short; use at least 1s")
    return value


def _interval(text: str) -> int:
    value = parse_time(text)
    if not MIN_INTERVAL <= value <= MAX_INTERVAL:
        raise argparse.ArgumentTypeError(f"{text} is out of range; use 100ms to 10s")
    return value


def _threshold(text: str) -> float:
    try:
        value = float(text)
    except ValueError:
        value = -1
    if not 0 <= value < float("inf"):
        raise argparse.ArgumentTypeError(f"'{text}' is not a rate; use KB per minute, for example 20")
    return value


def parse_arguments(arguments: list[str]) -> Options:
    # Everything after the first "--" belongs to the command, whatever it looks like.
    command = None
    if "--" in arguments:
        at = arguments.index("--")
        arguments, command = arguments[:at], arguments[at + 1:]

    parser = argparse.ArgumentParser(
        prog="monitor", allow_abbrev=False,
        usage="monitor [options] (--pid PID | --name NAME | -- COMMAND [ARGUMENTS...])",
        description="Records CPU and memory use of the front panel and reports whether it leaks.")
    parser.add_argument("--pid", type=int, help="attach to this process")
    parser.add_argument("--name", help="attach to the process with this name")
    parser.add_argument("--stats-file", metavar="PATH",
                        help="when attached: the file that the app writes with --stats file=PATH")
    parser.add_argument("--duration", type=_duration, default=MAX_DURATION, metavar="TIME",
                        help="length of the run, at most 60m (default: 60m)")
    parser.add_argument("--interval", type=_interval, default=SECOND, metavar="TIME",
                        help="time between samples, 100ms to 10s (default: 1s)")
    parser.add_argument("--warmup", type=parse_time, default=5 * MINUTE, metavar="TIME",
                        help="time left out of the leak check (default: 5m)")
    parser.add_argument("--leak-threshold", type=_threshold, default=20, metavar="KB/MIN",
                        help="memory growth above this is a leak (default: 20)")
    parser.add_argument("--out", type=Path, metavar="DIR",
                        help="folder for the results (default: runs/<date and time>)")
    parser.add_argument("--log", type=Path, metavar="FILE", help="log file (default: monitor.log in --out)")
    parser.add_argument("--no-live", action="store_true", help="do not show the live view")
    options = parser.parse_args(arguments)

    if (options.pid is not None) + (options.name is not None) + (command is not None) != 1:
        parser.error("choose what to monitor: one of --pid, --name or -- COMMAND")
    if command is not None and not command:
        parser.error("the command after -- is missing")
    if command and options.stats_file:
        parser.error("--stats-file is for --pid and --name; a launched app is read from its stdout")
    out = options.out or Path("runs") / datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S")
    return Options(
        pid=options.pid, name=options.name, command=command or [], stats_file=options.stats_file,
        duration_ns=options.duration, interval_ns=options.interval, warmup_ns=options.warmup,
        leak_threshold=options.leak_threshold, out=out, log=options.log or out / "monitor.log",
        live=not options.no_live)


def main() -> int:
    options = parse_arguments(sys.argv[1:])
    from monitor.run import run
    try:
        return run(options)
    except (TargetError, OSError) as error:
        print(f"monitor: {error}", file=sys.stderr)
        return 1
