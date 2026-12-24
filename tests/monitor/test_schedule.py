from monitor.schedule import Schedule

MS, S = 1_000_000, 1_000_000_000


class FakeClock:
    def __init__(self):
        self.now = 123_456_789

    def sleep_until(self, due, wakes_late=0):
        self.now = max(self.now, due) + wakes_late


def run(schedule, clock, wakes_late=lambda k: 0, work=lambda k: 0):
    wakes = []
    while True:
        clock.sleep_until(schedule.next_due_ns(), wakes_late(len(wakes)))
        wake = schedule.wake(clock.now)
        if wake.index is None:
            if clock.now >= schedule.end_ns:
                return wakes, wake
            continue
        wakes.append((wake, clock.now))
        clock.now += work(len(wakes))


def test_an_hour_has_3600_samples_without_drift():
    clock = FakeClock()
    t0 = clock.now
    # Always 0 to 9 ms late, and every sample takes 30 ms.
    wakes, _ = run(Schedule(t0, S, 3600 * S), clock, lambda k: k % 10 * MS, lambda k: 30 * MS)
    assert abs(len(wakes) - 3600) <= 1
    assert [wake.index for wake, _ in wakes] == list(range(3600))
    assert all(0 <= now - (t0 + wake.index * S) < 10 * MS for wake, now in wakes)
    assert not any(wake.is_late or wake.missed for wake, _ in wakes)
    assert clock.now >= t0 + 3600 * S


def test_shortest_interval_for_an_hour():
    clock = FakeClock()
    wakes, _ = run(Schedule(clock.now, 100 * MS, 3600 * S), clock, lambda k: MS, lambda k: 20 * MS)
    assert len(wakes) == 36000


def test_late_sample_is_marked_and_does_not_delay_the_next():
    clock = FakeClock()
    t0 = clock.now
    wakes, _ = run(Schedule(t0, S, 5 * S), clock, lambda k: 300 * MS if k == 2 else 0)
    assert [wake.is_late for wake, _ in wakes] == [False, False, True, False, False]
    assert wakes[2][0].late_ns == 300 * MS
    assert wakes[3][1] == t0 + 3 * S


def test_stall_gives_one_gap_and_no_burst():
    clock = FakeClock()
    t0 = clock.now
    # Sample 2 takes so long that the next wake-up is 3.5 intervals after slot 3 was due.
    wakes, _ = run(Schedule(t0, S, 10 * S), clock, work=lambda n: 4500 * MS if n == 3 else 0)
    assert [wake.index for wake, _ in wakes] == [0, 1, 2, 6, 7, 8, 9]
    assert [wake.missed for wake, _ in wakes] == [0, 0, 0, 3, 0, 0, 0]
    assert wakes[3][0].is_late and not wakes[4][0].is_late
    assert wakes[4][1] == t0 + 7 * S


def test_stall_beyond_the_end():
    clock = FakeClock()
    wakes, last = run(Schedule(clock.now, S, 5 * S), clock, work=lambda n: 60 * S if n == 2 else 0)
    assert len(wakes) == 2
    assert last.missed == 3


def test_duration_that_is_no_multiple_of_the_interval():
    clock = FakeClock()
    schedule = Schedule(clock.now, 10 * S, 25 * S)
    assert len(run(schedule, clock)[0]) == 2
