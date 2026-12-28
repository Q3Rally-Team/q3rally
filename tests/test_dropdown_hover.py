"""Every option list of the native web-style menus highlights the hovered row."""
import pathlib, re

UI = pathlib.Path(__file__).resolve().parents[1] / "engine" / "code" / "q3_ui"
POPUPS = ["ui_rally_config.c", "ui_rally_downloads.c", "ui_rally_driver.c",
          "ui_rally_offline.c", "ui_rally_offlinerules.c", "ui_rally_online.c"]


def test_helper_declared_and_defined():
    h = (UI / "ui_rally_webstyle.h").read_text(encoding="latin-1")
    c = (UI / "ui_rally_webstyle.c").read_text(encoding="latin-1")
    assert "const float\t*WS_PopupRow(" in h
    body = c[c.index("const float *WS_PopupRow("):]
    body = body[:body.index("\n}\n")]
    assert "uis.cursorx" in body and "#ifdef CGAME" in body
    assert "wsAccent" in body and "wsButtonText" in body


def test_all_popups_use_the_helper():
    for name in POPUPS:
        src = (UI / name).read_text(encoding="latin-1")
        assert "WS_PopupRow(" in src, name
        # no option list fills its "current" row on its own any more
        assert not re.search(r"if \([^\n]*\) WS_FillRect\([^\n]*PopupLine", src), name
