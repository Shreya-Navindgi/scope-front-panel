"""The monitored process: attached to, or launched and stopped by the monitor."""

import os
import select
import signal
import subprocess
from pathlib import Path

import psutil

from monitor import procfs

STOP_TIMEOUT_S = 5


class TargetError(Exception):
    """The target cannot be monitored. The text is meant for the user."""


def find_by_name(name: str) -> int:
    matches = [
        process for process in psutil.process_iter(["name", "status"])
        if process.info["name"] == name and process.pid != os.getpid()
        and process.info["status"] != psutil.STATUS_ZOMBIE
    ]
    if not matches:
        raise TargetError(f"No running process is called '{name}'.")
    if len(matches) > 1:
        pids = ", ".join(str(process.pid) for process in matches)
        raise TargetError(f"Several processes are called '{name}' (PIDs {pids}). Choose one with --pid.")
    return matches[0].pid


class Target:
    def __init__(self, pid: int, process: subprocess.Popen | None = None):
        self.pid = pid
        self._process = process
        self.launched = process is not None
        try:
            # Stays bound to this process, even if the PID is used again later.
            self.exit_fd = os.pidfd_open(pid)
        except (ProcessLookupError, ValueError, OverflowError):
            raise TargetError(f"There is no process with PID {pid}.") from None
        except OSError as error:
            # Newer kernels say this for the TID of a thread.
            raise TargetError(f"Cannot follow PID {pid}: {error.strerror}.") from None
        self.stdout_fd = process.stdout.fileno() if process else None
        if self.stdout_fd is not None:
            os.set_blocking(self.stdout_fd, False)
        try:
            stat = procfs.read_stat(pid)
            procfs.count_open_files(pid)
            if stat.state != "Z":
                procfs.read_memory(pid)
        except procfs.ProcessGone:
            if not self.launched:
                raise TargetError(f"PID {pid} has no memory of its own: it is ending or "
                                  "belongs to the kernel.") from None
            stat = None  # ended at once; the run records how
        except PermissionError:
            raise TargetError(f"No permission to read PID {pid}. Run the monitor as the same user.") from None
        self._start_ticks = stat.start_ticks if stat else -1

    @classmethod
    def attach(cls, pid: int) -> "Target":
        return cls(pid)

    @classmethod
    def launch(cls, command: list[str], stderr_path: Path) -> "Target":
        try:
            with open(stderr_path, "wb") as stderr:
                # In its own process group, so Ctrl+C reaches only the monitor.
                process = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                           stderr=stderr, bufsize=0, process_group=0)
        except OSError as error:
            raise TargetError(f"Cannot start '{command[0]}': {error.strerror}.") from None
        return cls(process.pid, process)

    def read_stat(self) -> procfs.Stat:
        stat = procfs.read_stat(self.pid)
        if stat.start_ticks != self._start_ticks or stat.state in "ZX":
            raise procfs.ProcessGone(str(self.pid))
        return stat

    def has_ended(self, timeout_s: float = 0) -> bool:
        return bool(select.select([self.exit_fd], [], [], timeout_s)[0])

    def exit_status(self) -> int | None:
        """Exit code, or minus the signal number. None if attached, as only a parent is told."""
        return self._process.wait() if self._process else None

    def stop(self) -> str:
        """Stops a launched process and says how it went. Leaves an attached one alone."""
        if not self._process:
            return "left running"
        self._signal_group(signal.SIGTERM)
        try:
            self._process.wait(STOP_TIMEOUT_S)
            return "stopped by the monitor"
        except subprocess.TimeoutExpired:
            self._signal_group(signal.SIGKILL)
            self._process.wait()
            return f"killed by the monitor: it did not stop within {STOP_TIMEOUT_S} s"

    def _signal_group(self, number: int) -> None:
        try:
            os.killpg(self.pid, number)
        except ProcessLookupError:
            pass
