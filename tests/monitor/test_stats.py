import json

import pytest

from monitor.stats import STALE_NS, StatsFile, StatsReader, parse_line

S = 1_000_000_000


def line(seq, **changes):
    data = {"acq_per_s": 59, "dropped_blocks": 0, "fps": 60.1, "live": True, "renderer": "D3D12",
            "seq": seq, "state": "running", "timebase_s_div": 0.001}
    return json.dumps(data | changes)


def test_parse():
    stats = parse_line(line(7))
    assert (stats.seq, stats.fps, stats.live, stats.state) == (7, 60.1, True, "running")
    assert (stats.timebase_s_div, stats.acq_per_s, stats.dropped_blocks) == (0.001, 59, 0)
    assert parse_line("@stats " + line(7) + "\r\n") == stats


@pytest.mark.parametrize("text", [
    "", "hello", "{", "[1]", "{}", '{"seq": 1}', line("1"), line(1, fps=None), line(1, fps=float("nan")),
    line(True), line(1, state=3), line(1)[:-1],
])
def test_other_text_is_not_stats(text):
    assert parse_line(text) is None


def test_lines_in_pieces_with_other_output():
    reader = StatsReader()
    data = f"starting\n{line(1)}\n{line(2)}\n{line(3)}".encode()
    others = []
    for at in range(0, len(data), 7):
        others += reader.feed(data[at:at + 7], 0)
    assert others == ["starting"]
    assert reader.current(0).seq == 2  # line 3 is not complete yet
    reader.feed(b"\n", 0)
    assert reader.current(0).seq == 3


def test_endless_line_is_not_kept():
    reader = StatsReader()
    for _ in range(100):
        reader.feed(b"x" * 10_000, 0)
    assert len(reader._partial) <= 65536


def test_stale_by_sequence_number():
    reader = StatsReader()
    assert reader.current(0) is None
    reader.feed(f"{line(1)}\n".encode(), 0)
    assert reader.current(STALE_NS).seq == 1
    # The same number again is not news.
    reader.feed(f"{line(1)}\n".encode(), 2 * S)
    assert reader.current(3 * S) is None
    reader.feed(f"{line(2)}\n".encode(), 4 * S)
    assert reader.current(4 * S).seq == 2


def test_restarted_app_counts_from_one():
    reader = StatsReader()
    reader.feed(f"{line(500)}\n".encode(), 0)
    reader.feed(f"{line(1)}\n".encode(), S)
    assert reader.current(S).seq == 1


def test_file_from_an_earlier_run(tmp_path):
    path = tmp_path / "stats.json"
    path.write_text(line(40))
    reader = StatsReader()
    file = StatsFile(str(path), reader)
    file.poll(0)
    assert reader.current(0) is None
    path.write_text(line(41))
    file.poll(S)
    assert reader.current(S).seq == 41
    path.unlink()
    file.poll(2 * S)
    assert reader.current(2 * S).seq == 41
    assert reader.current(4 * S) is None


def test_file_that_appears_later(tmp_path):
    reader = StatsReader()
    file = StatsFile(str(tmp_path / "stats.json"), reader)
    file.poll(0)
    (tmp_path / "stats.json").write_text(line(1))
    file.poll(S)
    assert reader.current(S).seq == 1
