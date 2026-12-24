"""Describes the computer and the target for machine.txt."""

import platform
import re

import psutil


def _cpu_model() -> str:
    try:
        with open("/proc/cpuinfo", encoding="utf-8") as file:
            for line in file:
                if line.startswith(("model name", "Model", "Hardware")):
                    return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return "unknown"


def _os_name() -> str:
    try:
        name = platform.freedesktop_os_release().get("PRETTY_NAME", "Linux")
    except OSError:
        name = "Linux"
    return f"{name}, kernel {platform.release()}"


def qt_version(pid: int) -> str:
    """From the file name of the Qt library that the process has loaded."""
    try:
        with open(f"/proc/{pid}/maps", encoding="utf-8", errors="replace") as file:
            match = re.search(r"libQt\d+Core\.so\.(\d+\.\d+\.\d+)", file.read())
    except OSError:
        return ""
    return match[1] if match else ""


def describe(renderer: str, qt: str) -> str:
    return "\n".join([
        f"CPU: {_cpu_model()}",
        f"Cores: {psutil.cpu_count(logical=False) or 'unknown'} physical, {psutil.cpu_count()} logical",
        f"RAM: {psutil.virtual_memory().total / 2**20:.0f} MB",
        f"GPU renderer: {renderer or 'unknown (no stats line from the app)'}",
        f"OS: {_os_name()}",
        f"Qt: {qt or 'unknown (no Qt library found in the app)'}",
        f"Python: {platform.python_version()}, psutil {psutil.__version__}",
    ]) + "\n"
