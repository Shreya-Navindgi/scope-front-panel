import random

import pytest

from monitor import analysis
from monitor.analysis import Row


def row(t, uss=165.0, dirty=None, fps=60.0, live=True, seq=None, cpu=20.0):
    return Row(t, cpu, 5.0, 220.0, uss, 190.0, uss - 85 if dirty is None else dirty, fps, live,
               int(t) + 1 if seq is None else seq)


def leaking(kb_per_minute, seconds=3600, warmup=300, warmup_mb=50, noise_kb=0):
    noise = random.Random(1)
    return [row(float(t), 100 + warmup_mb * min(t / warmup, 1) + kb_per_minute * t / 60 / 1024
                + noise.uniform(-noise_kb, noise_kb) / 1024) for t in range(seconds)]


@pytest.mark.parametrize("rate, verdict", [(0, "PASS"), (15, "PASS"), (50, "FAIL")])
def test_growth_leaves_out_the_warmup(rate, verdict):
    growth = analysis.growth(leaking(rate, noise_kb=20), 300, 20)
    assert growth.uss.kb_per_minute == pytest.approx(rate, abs=0.5)
    assert growth.dirty.kb_per_minute == pytest.approx(rate, abs=0.5)
    assert growth.verdict == verdict
    # With the warm-up included, the result would be far off.
    assert analysis.growth(leaking(rate, noise_kb=20), 0, 20).uss.kb_per_minute > rate + 100


def test_shrinking_memory_passes():
    assert analysis.growth(leaking(-30), 300, 20).verdict == "PASS"


def test_uneven_samples_use_their_true_time():
    rows = [r for r in leaking(50) if not 1000 < r.t_s < 1700]
    assert analysis.growth(rows, 300, 20).uss.kb_per_minute == pytest.approx(50, abs=0.1)


def test_too_little_data_gives_no_verdict():
    assert analysis.growth(leaking(50, seconds=400), 300, 20).verdict == "NO VERDICT"
    assert analysis.growth(leaking(50, seconds=200), 300, 20).verdict == "NO VERDICT"
    assert analysis.growth([], 300, 20).verdict == "NO VERDICT"
    short = analysis.growth(leaking(50, seconds=600), 300, 20)
    assert short.verdict == "FAIL" and short.is_short


def test_single_step_is_reported_but_counts():
    rows = [row(r.t_s, r.uss_mb + (1.5 if r.t_s >= 506 else 0)) for r in leaking(50, seconds=600)]
    growth = analysis.growth(rows, 120, 200)
    assert growth.uss.kb_per_minute > 200 and growth.verdict == "FAIL"
    assert growth.step_kb == pytest.approx(1536, abs=2) and growth.step_t_s == 506


def test_the_step_is_taken_out_correctly():
    rows = [row(float(t), 100 + 50 * t / 60 / 1024 + (1.5 if t >= 506 else 0)) for t in range(600)]
    growth = analysis.growth(rows, 120, 20)
    assert growth.without_step.kb_per_minute == pytest.approx(50, abs=0.5)
    assert growth.seconds == pytest.approx(480) and not growth.is_short


def test_library_pages_leaving_uss_are_noticed():
    rows = [row(float(t), 165 - (5 if t > 1500 else 0), 80) for t in range(3600)]
    assert analysis.growth(rows, 300, 20).slopes_differ
    assert not analysis.growth(leaking(50), 300, 20).slopes_differ


def test_spread():
    result = analysis.spread([float(n) for n in range(100, -1, -1)])
    assert (result.minimum, result.mean, result.p95, result.maximum) == (0, 50, 95, 100)
    assert analysis.percentile([1.0, 2.0], 0.95) == pytest.approx(1.95)
    assert analysis.spread([]) is None


def test_fps_only_from_live_seconds_and_each_line_once():
    rows = [row(0, fps=None, live=False, seq=1), row(1, fps=60, seq=2), row(1.5, fps=60, seq=2),
            row(2, fps=0, live=False, seq=3), row(3, fps=25, seq=6)]
    assert analysis.live_fps(rows) == [(1, 60), (3, 25)]
    assert analysis.stats_lines_missed(rows) == 2


def test_memory_points():
    rows = [row(0.0, 2), row(1.0, 90), row(2.0, 80), row(3.0, 85)]
    points = analysis.memory_points(rows, 2)
    assert [r.uss_mb for r in (points.start, points.after_warmup, points.peak, points.end)] == [2, 80, 90, 85]
    assert analysis.memory_points(rows, 10).after_warmup is None
