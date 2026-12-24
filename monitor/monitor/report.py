"""Charts and HTML report of a run, from the files in its folder.

Also works on its own, for example after the monitor was killed:
python -m monitor.report runs/my-run
"""

import json
import sys
from html import escape
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

from monitor import analysis  # noqa: E402
from monitor.analysis import MIN_FPS, SHORT_FIT_S, Growth, Row, Spread  # noqa: E402

OVERHEAD_TARGET = 2  # % of one core
FPS_TARGET = 99  # % of live seconds
SMOOTH_S = 10
DEFAULT_CONFIG = {"duration_s": None, "interval_s": 1, "warmup_s": 300, "leak_threshold_kb_min": 20}

INK, SOFT_INK, GRID, SHADE = "#191919", "#666666", "#e7e7e7", "#f4f4f4"
SERIES = ["#257de0", "#f47230", "#00b894", "#f2a600"]


def _smooth(points: dict[float, float], times: list[float]) -> tuple[list[float], list[float]]:
    """Mean of each SMOOTH_S period. A thread that did not exist counts as 0."""
    periods: dict[int, list[float]] = {}
    for t in times:
        periods.setdefault(int(t // SMOOTH_S), []).append(points.get(t, 0))
    return ([(k + 0.5) * SMOOTH_S / 60 for k in periods], [sum(v) / len(v) for v in periods.values()])


def _with_breaks(points: list[tuple[float, float]], longest_s: float) -> tuple[list[float], list[float]]:
    """Leaves holes in the line where there is no data."""
    xs, ys, before = [], [], None
    for t, value in points:
        if before is not None and t - before > longest_s:
            xs.append((before + t) / 120)
            ys.append(float("nan"))
        xs.append(t / 60)
        ys.append(value)
        before = t
    return xs, ys


def draw_charts(path: Path, rows: list[Row], threads: dict[str, dict[float, float]],
                growth: Growth, warmup_s: float, interval_s: float) -> None:
    plt.rcParams.update({
        "font.size": 10, "text.color": INK, "axes.labelcolor": SOFT_INK, "xtick.color": SOFT_INK,
        "ytick.color": SOFT_INK, "axes.edgecolor": "#c2c2c2", "axes.titlesize": 11,
    })
    figure, axes = plt.subplots(5, 1, figsize=(11, 14), sharex=True, layout="constrained")
    cpu_axis, thread_axis, memory_axis, growth_axis, fps_axis = axes
    end_min = max(rows[-1].t_s, 1) / 60
    longest = 1.5 * interval_s

    def line(axis, points, color, label=None, width=1.5):
        axis.plot(*_with_breaks(points, longest), color=color, linewidth=width, label=label,
                  marker="." if len(points) < 3 else None)

    line(cpu_axis, [(r.t_s, r.cpu) for r in rows if r.cpu is not None], SERIES[0], width=1.2)
    cpu_axis.set_title("Process CPU (100% = one core)", loc="left")
    cpu_axis.set_ylabel("%")

    times = [r.t_s for r in rows if r.cpu is not None]
    busiest = sorted(threads, key=lambda name: -sum(threads[name].values()))[:len(SERIES)]
    for name, color in zip(busiest, SERIES):
        thread_axis.plot(*_smooth(threads[name], times), color=color, linewidth=2, label=name)
    thread_axis.set_title(f"CPU of the {len(busiest)} busiest threads ({SMOOTH_S} s averages)", loc="left")
    thread_axis.set_ylabel("%")

    for label, color, values in (("RSS", SERIES[1], [r.rss_mb for r in rows]),
                                 ("PSS", SERIES[2], [r.pss_mb for r in rows]),
                                 ("USS", SERIES[0], [r.uss_mb for r in rows])):
        line(memory_axis, list(zip([r.t_s for r in rows], values)), color, label, 2)
    memory_axis.set_title("Memory", loc="left")
    memory_axis.set_ylabel("MB")

    after = [r for r in rows if r.t_s >= warmup_s]
    if after:
        line(growth_axis, [(r.t_s, r.uss_mb) for r in after], SERIES[0], "USS", 2)
    if growth.uss:
        ends = [after[0].t_s, after[-1].t_s]
        growth_axis.plot([t / 60 for t in ends], [growth.uss.intercept + growth.uss.slope * t for t in ends],
                         color=SOFT_INK, linewidth=1.5, linestyle=(0, (6, 4)),
                         label=f"Straight-line fit: {growth.uss.kb_per_minute:+.1f} KB/min")
    growth_axis.set_title("USS after warm-up, enlarged", loc="left")
    growth_axis.set_ylabel("MB")
    growth_axis.ticklabel_format(axis="y", useOffset=False)

    line(fps_axis, analysis.live_fps(rows), SERIES[0], width=1.2)
    fps_axis.axhline(MIN_FPS, color=SOFT_INK, linewidth=1.5, linestyle=(0, (6, 4)),
                     label=f"Target: at least {MIN_FPS} fps")
    fps_axis.set_title("Frame rate in live seconds (running at 2 ms/div or faster)", loc="left")
    fps_axis.set_ylabel("fps")
    fps_axis.set_xlabel("Minutes since the start of monitoring")

    for axis in axes:
        axis.set_axisbelow(True)
        axis.grid(color=GRID, linewidth=0.8)
        axis.spines[["top", "right"]].set_visible(False)
        axis.set_xlim(0, end_min)
        if warmup_s > 0:
            axis.axvspan(0, min(warmup_s / 60, end_min), color=SHADE, zorder=0)
        if axis is not growth_axis:
            axis.set_ylim(bottom=0)
        if axis.get_legend_handles_labels()[0]:
            axis.legend(loc="upper left", bbox_to_anchor=(1, 1), frameon=False, labelcolor=INK)
    if warmup_s > 0:
        growth_axis.text(min(warmup_s / 60, end_min) / 2, 0.5, "Warm-up\n(left out)", color=SOFT_INK,
                         ha="center", va="center", transform=growth_axis.get_xaxis_transform())
    figure.savefig(path, dpi=110)
    plt.close(figure)


def _table(header: list[str], rows: list[list[str]]) -> str:
    head = "".join(f"<th>{escape(cell)}</th>" for cell in header)
    body = "".join("<tr>" + "".join(f"<td>{escape(cell)}</td>" for cell in row) + "</tr>" for row in rows)
    return f"<div class=table><table><thead><tr>{head}</tr></thead><tbody>{body}</tbody></table></div>"


def _spread_row(name: str, values: Spread | None) -> list[str]:
    if values is None:
        return [name, *["no data"] * 4]
    return [name, *(f"{v:.1f}" for v in (values.minimum, values.mean, values.p95, values.maximum))]


def _clock(seconds: float) -> str:
    return f"{int(seconds) // 60}:{int(seconds) % 60:02d}"


STYLE = """
body { font: 16px/1.5 system-ui, sans-serif; color: #191919; background: #fff; max-width: 1000px;
       margin: 2rem auto; padding: 0 1rem; }
h1 { font-size: 1.6rem; } h2 { font-size: 1.2rem; margin-top: 2rem; }
.verdict { border-left: 6px solid; padding: .6rem 1rem; background: #f9f9f9; }
.verdict strong { font-size: 1.3rem; } .pass { border-color: #0aac23; } .fail { border-color: #dc3c3d; }
.none { border-color: #fbb315; }
.table { overflow-x: auto; } table { border-collapse: collapse; }
th, td { text-align: right; padding: .3rem .8rem; border-bottom: 1px solid #e7e7e7;
         font-variant-numeric: tabular-nums; }
th:first-child, td:first-child, .events td, .events th { text-align: left; }
th { color: #666; font-weight: 600; } img { max-width: 100%; height: auto; } .note { color: #666; }
"""


def _verdict_html(growth: Growth, threshold: float) -> str:
    if growth.uss is None:
        return ("<p class='verdict none'><strong>– NO VERDICT</strong><br>There are "
                f"{growth.seconds:.0f} s of data after warm-up. A leak check needs at least "
                f"{analysis.MIN_FIT_S} s.</p>")
    passed = growth.verdict == "PASS"
    text = (f"<p class='verdict {'pass' if passed else 'fail'}'><strong>{'✓' if passed else '✗'} "
            f"{growth.verdict}</strong><br>After warm-up, memory (USS) changed by "
            f"<b>{growth.uss.kb_per_minute:+.1f} KB per minute</b>. The limit is {threshold:g}."
            f"<br>Cross-check with private dirty memory: {growth.dirty.kb_per_minute:+.1f} KB per minute.</p>")
    if growth.is_short:
        text += (f"<p class=note>This is based on only {growth.seconds / 60:.1f} minutes. The panel's own memory "
                 f"also moves in steps, so use at least {SHORT_FIT_S // 60} minutes after warm-up, and much more "
                 "for a small leak.</p>")
    if abs(growth.step_kb) >= analysis.LARGE_STEP_KB:
        text += (f"<p class=note>The largest single step was {growth.step_kb:+.0f} KB at {_clock(growth.step_t_s)}. "
                 f"Without it, the rate would be {growth.without_step.kb_per_minute:+.1f} KB per minute. The verdict "
                 "uses all data.</p>")
    if growth.slopes_differ:
        text += ("<p class=note>The two rates differ. Library pages probably moved in or out of USS because "
                 "another program that uses the same libraries started or ended. Trust private dirty memory "
                 "more.</p>")
    return text


def write_report(folder: Path) -> str:
    """Writes charts.png and report.html. Returns the result in one line."""
    rows = analysis.read_samples(folder / "samples.csv")
    if not rows:
        (folder / "report.html").write_text(
            f"<!DOCTYPE html><html lang=en><meta charset=utf-8><title>Monitor report</title>"
            f"<style>{STYLE}</style><h1>Monitor report</h1><p>No samples were taken. "
            "See monitor.log.</p></html>\n", encoding="utf-8")
        return "No samples were taken."
    threads = analysis.read_threads(folder / "threads.csv")
    try:
        info = json.loads((folder / "run.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        info = {}
    config = DEFAULT_CONFIG | info.get("config", {})
    warmup, threshold = config["warmup_s"], config["leak_threshold_kb_min"]
    growth = analysis.growth(rows, warmup, threshold)
    draw_charts(folder / "charts.png", rows, threads, growth, warmup, config["interval_s"])

    cpu = analysis.spread([row.cpu for row in rows if row.cpu is not None])
    live = [fps for _, fps in analysis.live_fps(rows)]
    fps = analysis.spread(live)
    points = analysis.memory_points(rows, warmup)
    columns = [("Start", points.start), ("After warm-up", points.after_warmup), ("Peak USS", points.peak),
               ("End", points.end)]
    memory_rows = [
        [name, *("–" if row is None else f"{getattr(row, key):.1f}" for _, row in columns)]
        for name, key in (("USS", "uss_mb"), ("Private dirty", "dirty_mb"), ("PSS", "pss_mb"), ("RSS", "rss_mb"))]
    memory_header = ["MB", *(label if row is None else f"{label} ({_clock(row.t_s)})" for label, row in columns)]

    sampled = sum(1 for row in rows if row.cpu is not None)
    thread_rows = []
    for name in sorted(threads, key=lambda name: -sum(threads[name].values())):
        values = list(threads[name].values())
        mean = sum(values) / sampled
        if mean >= 0.05:
            thread_rows.append([name, f"{mean:.1f}", f"{max(values):.1f}"])

    if live:
        good = sum(value >= MIN_FPS for value in live)
        share = good / len(live) * 100
        fps_text = (f"{good} of {len(live)} live seconds ({share:.1f}%) had at least {MIN_FPS} fps. "
                    f"The target is {FPS_TARGET}%: {'met' if share >= FPS_TARGET else 'not met'}.")
    else:
        fps_text = "The app gave no frame rate for live seconds."
    unseen = analysis.stats_lines_missed(rows)
    if unseen:
        fps_text += f" {unseen} stats lines came between samples and are not included."

    own = info.get("own")
    if own and own["cpu_pct"] is not None:
        met = own["cpu_pct"] < OVERHEAD_TARGET
        own_text = (f"The monitor used {own['cpu_pct']:.2f}% of one core while sampling. The target is less than "
                    f"{OVERHEAD_TARGET}% at 1-second sampling: {'met' if met else 'not met'}. Its memory (USS) was "
                    f"{own['uss_start_kb'] / 1024:.1f} MB at the start, {own['uss_end_kb'] / 1024:.1f} MB at the "
                    f"end and {own['uss_peak_kb'] / 1024:.1f} MB at its peak.")
    else:
        own_text = "Unknown: the monitor did not finish this run."

    events = info.get("events")
    if events is None:
        events_html = ("<p>Unknown: the monitor did not finish this run. Late samples and gaps are in "
                       "monitor.log.</p>")
    else:
        late, missed = info["late"], info["missed"]
        timing = "No sample was late or missed." if not late and not missed else (
            f"{late} late and {missed} missed samples.")
        events_html = f"<p>{timing}</p><div class=events>" + _table(
            ["Time", "Clock (UTC)", "Event", "Details"],
            [[_clock(e["t_s"]), e["timestamp"], e["kind"], e["text"]] for e in events]) + "</div>"
        if info["events_not_listed"]:
            events_html += f"<p>{info['events_not_listed']} more events are only in monitor.log.</p>"

    facts = [["Samples", str(len(rows))], ["Interval", f"{config['interval_s']:g} s"],
             ["Length", _clock(rows[-1].t_s)], ["Warm-up", _clock(warmup)]]
    if info.get("target_command"):
        facts.append(["App", info["target_command"]])
    machine = folder / "machine.txt"
    machine_html = (f"<pre>{escape(machine.read_text(encoding='utf-8'))}</pre>" if machine.exists()
                    else "<p>Unknown.</p>")

    (folder / "report.html").write_text(f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Monitor report: {escape(folder.resolve().name)}</title>
<style>{STYLE}</style>
</head>
<body>
<h1>Monitor report: {escape(folder.resolve().name)}</h1>
<h2>Memory growth</h2>
{_verdict_html(growth, threshold)}
<h2>Over time</h2>
<img src="charts.png" alt="CPU, memory and frame rate over time. The tables below give the main values.">
<h2>CPU and frame rate</h2>
{_table(["", "Minimum", "Mean", "95th percentile", "Maximum"],
        [_spread_row("Process CPU, % of one core", cpu), _spread_row("Frame rate in live seconds, fps", fps)])}
<p>{escape(fps_text)}</p>
{_table(["Thread, % of one core", "Mean", "Maximum"], thread_rows)}
<p class="note">Threads with the same name are added up. Those below 0.05% are left out.</p>
<h2>Memory</h2>
{_table(memory_header, memory_rows)}
<p class="note">Times are minutes:seconds since the start of monitoring. If the monitor launched the app, the start
is before the app has loaded.</p>
<h2>Events</h2>
{events_html}
<h2>The monitor itself</h2>
<p>{escape(own_text)}</p>
<h2>Run</h2>
{_table(["Setting", "Value"], facts)}
{machine_html}
<p class="note">Data: <a href="samples.csv">samples.csv</a>, <a href="threads.csv">threads.csv</a>.
1 MB is 1,048,576 bytes.</p>
</body>
</html>
""", encoding="utf-8")
    rate = f", USS {growth.uss.kb_per_minute:+.1f} KB/min (limit {threshold:g})" if growth.uss else ""
    return f"{growth.verdict}{rate}, {len(rows)} samples"


if __name__ == "__main__":
    if len(sys.argv) != 2 or not (Path(sys.argv[1]) / "samples.csv").is_file():
        sys.exit("Usage: python -m monitor.report FOLDER   (a folder with samples.csv)")
    print(write_report(Path(sys.argv[1])))
