"""Decides when samples are due. Knows no clock, so it can be tested without waiting."""

from dataclasses import dataclass

# A sample is late if it comes more than this share of the interval after it was due.
LATE_SHARE = 0.1


@dataclass(frozen=True)
class Wake:
    index: int | None  # slot to sample now; None if the run is over
    late_ns: int = 0
    missed: int = 0  # slots just before this one that have passed completely
    is_late: bool = False


class Schedule:
    """Slot k is due at t0 + k * interval, whatever happened before.

    Whole nanoseconds are used, so no rounding error can build up.
    """

    def __init__(self, t0_ns: int, interval_ns: int, duration_ns: int):
        self.t0_ns = t0_ns
        self.interval_ns = interval_ns
        self.end_ns = t0_ns + duration_ns
        self.count = max(1, duration_ns // interval_ns)
        self._next = 0

    def next_due_ns(self) -> int:
        """When to wake up next: for a sample or, after the last one, for the end."""
        if self._next >= self.count:
            return self.end_ns
        return self.t0_ns + self._next * self.interval_ns

    def wake(self, now_ns: int) -> Wake:
        """Call once the due time has passed."""
        if self._next >= self.count:
            return Wake(None)
        current = max(self._next, (now_ns - self.t0_ns) // self.interval_ns)
        missed = min(current, self.count) - self._next
        self._next = current + 1
        if current >= self.count:
            return Wake(None, missed=missed)
        late_ns = now_ns - (self.t0_ns + current * self.interval_ns)
        return Wake(current, late_ns, missed, late_ns > LATE_SHARE * self.interval_ns)
