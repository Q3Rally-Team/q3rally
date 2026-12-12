"""Check the local garage overview and setup editor at typical window sizes."""

import json
import pathlib
import tempfile

from test_native_gfxloading import ROOT, compile_harness, run


def bottom(rect):
    return rect[1] + rect[3]


def inside(rect, parent):
    return (rect[0] >= parent[0] - 0.01 and rect[1] >= parent[1] - 0.01
            and rect[0] + rect[2] <= parent[0] + parent[2] + 0.01
            and bottom(rect) <= bottom(parent) + 0.01)


def test_native_garage_places_use_buttons_only_under_occupied_bays():
    sizes = ((400, 540), (640, 480), (1280, 800), (2560, 1440))
    cases = [(w, h, mask) for w, h in sizes for mask in (0, 5, 15)]
    commands = [f"garage {w} {h} 1 {mask}" for w, h, mask in cases]
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        results = [json.loads(line) for line in run(compile_harness(pathlib.Path(directory)), commands)]

    assert len(results) == len(cases)
    for (width, height, occupied), layout in zip(cases, results):
        assert inside(layout["scene"], layout["bays"])
        assert bottom(layout["bays"]) <= layout["page"]
        assert bool(layout["scrollbar"]) == (layout["page"] > height + 0.5)
        assert layout["save"][2] == 0
        assert len(layout["slots"]) == 4
        for index, slot in enumerate(layout["slots"]):
            assert slot["box"][1] >= bottom(layout["scene"])
            assert inside(slot["box"], layout["bays"])
            assert inside(slot["load"], slot["box"])
            if occupied & (1 << index):
                assert slot["use"][2] > 0
                assert inside(slot["use"], slot["box"])
                assert slot["use"][1] >= bottom(slot["load"])
            else:
                assert slot["use"] == [0, 0, 0, 0]
        if width >= 640 and occupied == 15:
            assert len({slot["use"][1] for slot in layout["slots"]}) == 1
        if width == 400:
            assert layout["slots"][2]["box"][1] > bottom(layout["slots"][0]["box"])


def test_native_garage_editor_places_save_after_last_picker():
    commands = ["garage 400 540 0 0", "garage 1280 800 0 0"]
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        results = [json.loads(line) for line in run(compile_harness(pathlib.Path(directory)), commands)]

    assert len(results) == len(commands)
    for layout in results:
        assert layout["save"][2] > 0
        assert inside(layout["save"], layout["config"])
        assert layout["save"][1] >= bottom(layout["lastPicker"])
        assert layout["statusY"] >= bottom(layout["save"])
        assert bottom(layout["config"]) <= layout["page"]
