"""Optional native Tk layout checks; enable Q3RALLY_TEST_GUI=1 on a desktop."""
import os
import subprocess
import sys
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from launcher import __version__
from launcher.app import Window, release_note_parts
from launcher.core import Manager
from launcher.core import native_targets, version_key
from launcher.server_browser import ServerBrowser, load_favorites
from launcher.servers import Server


class ReleaseNotesTests(unittest.TestCase):
    def test_release_notes_render_markdown_and_plain_https_links(self):
        parts = list(release_note_parts(
            "## Q3Rally v0.9\n- **Driving School**\n"
            "[Official downloads](https://www.q3rally.com/downloads/) · "
            "[Wiki](https://example.com/Guide_(game)#controls)\n"
            "More at https://www.q3rally.com/.\n"
        ))
        self.assertEqual("".join(content for content, _, _ in parts),
                         "Q3Rally v0.9\n- Driving School\nOfficial downloads · Wiki\n"
                         "More at https://www.q3rally.com/.\n")
        self.assertIn(("Q3Rally v0.9", "heading", None), parts)
        self.assertIn(("Driving School", "bold", None), parts)
        self.assertEqual([url for _, _, url in parts if url], [
            "https://www.q3rally.com/downloads/",
            "https://example.com/Guide_(game)#controls",
            "https://www.q3rally.com/",
        ])

    def test_unusable_or_non_https_destinations_stay_plain(self):
        for text in ("[Local](file:///tmp/file)", "[Script](javascript:alert(1))",
                     "[Insecure](http://example.com)", "[Credentials](https://user@host.example/)",
                     "[Missing host](https:///path)", "[Invalid port](https://example.com:nope/)",
                     "[Backslash](https://example.com\\name)", "[Control](https://example.com/\x00)"):
            with self.subTest(text=text):
                self.assertEqual(list(release_note_parts(text)), [(text, None, None)])


@unittest.skipUnless(os.environ.get("Q3RALLY_TEST_GUI") == "1", "native desktop check")
class LauncherLayoutTests(unittest.TestCase):
    @unittest.skipUnless(os.name == 'nt', 'Windows maximize state')
    def test_starts_maximized(self):
        # Use a fresh Tcl interpreter/process, as a real launcher start does.
        code = '''
import tempfile
from pathlib import Path
from unittest.mock import patch
from launcher.app import Window
from launcher.core import Manager
with tempfile.TemporaryDirectory() as temporary:
    manager = Manager(Path(temporary), {}, targets=['windows-x86_64'])
    with patch.object(Window, 'refresh'):
        window = Window(manager, {'catalog_url':'https://example.invalid/catalog.json'})
        try:
            window.root.update()
            assert window.root.state() == 'zoomed', window.root.state()
        finally:
            window.root.destroy()
'''
        result = subprocess.run([sys.executable, '-c', code], cwd=Path(__file__).resolve().parents[1],
                                capture_output=True, text=True, timeout=20,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_selection_and_controls_fit_minimum_window(self):
        with tempfile.TemporaryDirectory() as temporary:
            manager = Manager(Path(temporary), {}, targets=["windows-x86_64"])
            # Check minimum-size layout independently of the maximize/restore
            # transitions on the Windows CI virtual desktop.
            with patch.object(Window, "refresh"), patch('launcher.app.maximize_window'):
                window = Window(manager, {"catalog_url": "https://example.invalid/catalog.json"})
                try:
                    window.root.update()
                    window.catalog = {"releases": [
                        {"version": "0.8", "notes": "Latest version", "packages": {"windows-x86_64": {}}},
                        {"version": "0.7d", "notes": "Earlier version", "packages": {"windows-x86_64": {}}}]}
                    window.fresh = True
                    window.fill()
                    minimum = window.root.minsize()
                    window.root.geometry(f"{minimum[0]}x{minimum[1]}")
                    window.root.update()
                    layout = [(str(w), w.winfo_geometry(), w.winfo_reqheight(), w.winfo_ismapped())
                              for w in window.root.winfo_children()]
                    self.assertGreaterEqual(window.list.winfo_width(), 350,
                                            (window.root.winfo_geometry(), layout))
                    self.assertEqual(window.directory_field.cget('state'), 'readonly')
                    self.assertEqual(window.directory_field.get(), str(manager.versions))
                    window.install_directory.set('C:/Games/' + 'a very long folder name/' * 20)
                    window.root.update()
                    self.assertTrue(window.list.winfo_ismapped())
                    self.assertGreaterEqual(window.list.winfo_height(), 45)
                    row_bounds = window.list.bbox(window.list.get_children()[0])
                    self.assertTrue(row_bounds)
                    self.assertLessEqual(row_bounds[1] + row_bounds[3], window.list.winfo_height())
                    window.install_directory.set(str(manager.versions))
                    self.assertEqual(window.list.selection(), ("0.8|windows-x86_64",))
                    window.list.selection_set("0.7d|windows-x86_64")
                    window.root.update()
                    self.assertEqual(window.preferred, "0.7d|windows-x86_64")
                    self.assertIn("Earlier version", window.notes.get("1.0", "end"))
                    self.assertEqual(window.install['label'], "Install only")
                    self.assertEqual(window.repair['state'], "disabled")
                    self.assertEqual(window.import_button['state'], "normal")
                    self.assertEqual(window.remove['state'], "disabled")
                    self.assertFalse(window.pause.winfo_ismapped())
                    self.assertFalse(window.update_button.winfo_ismapped())
                    for control in (window.play, window.manage_button, window.refresh_button, window.logs_button,
                                    window.folder_button, window.tabs):
                        self.assertTrue(control.winfo_ismapped())
                        self.assertGreaterEqual(control.winfo_rootx(), window.root.winfo_rootx())
                        self.assertLessEqual(control.winfo_rootx() + control.winfo_width(),
                                             window.root.winfo_rootx() + window.root.winfo_width())
                    item = window.items['0.7d|windows-x86_64']
                    with patch.object(manager, 'installed', return_value=[item]):
                        window.fill(); window.root.update()
                        self.assertEqual(window.install['label'], "Reinstall")
                        self.assertEqual(window.repair['state'], "normal")
                        self.assertEqual(window.remove['state'], "normal")
                        self.assertEqual(window.play['text'], "PLAY  →")
                    window.busy = True; window.cancellable = True
                    window.selected(); window.root.update()
                    self.assertTrue(window.pause.winfo_ismapped())
                    self.assertTrue(window.manage_button.instate(['disabled']))
                    self.assertTrue(window.folder_button.instate(['disabled']))
                    self.assertLessEqual(window.pause.winfo_rooty() + window.pause.winfo_height(),
                                         window.root.winfo_rooty() + window.root.winfo_height())
                    window.busy = False; window.cancellable = False
                    major, minor, _, _ = version_key(__version__)
                    window.catalog['launchers'] = [
                        {'version': f'{major}.{minor + 1}.0', 'packages': {native_targets()[0]: {}}}
                    ]
                    window.selected(); window.root.update()
                    self.assertFalse(window.pause.winfo_ismapped())
                    self.assertTrue(window.update_button.winfo_ismapped())
                    self.assertLessEqual(window.update_button.winfo_rootx() + window.update_button.winfo_width(),
                                         window.root.winfo_rootx() + window.root.winfo_width())
                    window.busy = False
                    with tempfile.TemporaryDirectory() as games:
                        with patch.object(window.filedialog, 'askdirectory', return_value=games):
                            window.choose_install_directory()
                        self.assertEqual(manager.versions, Path(games).resolve())
                        self.assertEqual(window.install_directory.get(), str(manager.versions))
                finally:
                    window.root.destroy()

    def test_clicking_a_release_note_opens_the_selected_catalog_url(self):
        with (tempfile.TemporaryDirectory() as temporary, patch.object(Window, "refresh"),
              patch("launcher.app.maximize_window"), patch("launcher.app.webbrowser.open") as open_browser):
            manager = Manager(Path(temporary), {}, targets=["windows-x86_64"])
            window = Window(manager, {"catalog_url": "https://example.invalid/catalog.json"})
            try:
                window.catalog = {"releases": [
                    {"version": "0.9", "notes": "[Downloads](https://www.q3rally.com/downloads/)",
                     "packages": {"windows-x86_64": {}}},
                    {"version": "0.8.5", "notes": "https://www.q3rally.com/ladder/",
                     "packages": {"windows-x86_64": {}}},
                ]}
                window.fill()
                for version, url in (("0.9", "https://www.q3rally.com/downloads/"),
                                     ("0.8.5", "https://www.q3rally.com/ladder/")):
                    window.list.selection_set(f"{version}|windows-x86_64")
                    window.root.update()
                    self.assertEqual(list(window.note_links.values()), [url])
                    self.assertEqual(window.notes.cget("state"), "disabled")
                    x, y, width, height = window.notes.bbox("note-link-0.first")
                    window.notes.event_generate("<Motion>", x=x + width // 2, y=y + height // 2)
                    window.notes.event_generate("<Button-1>", x=x + width // 2, y=y + height // 2)
                    open_browser.assert_called_with(url)
                self.assertEqual(open_browser.call_count, 2)
            finally:
                window.root.destroy()

    def test_servers_tab_filters_retains_state_and_joins_matching_release(self):
        with tempfile.TemporaryDirectory() as temporary, patch.object(Window, "refresh"), \
                patch.object(ServerBrowser, "refresh") as refresh, patch("launcher.app.maximize_window"):
            manager = Manager(Path(temporary), {}, targets=["windows-x86_64"])
            window = Window(manager, {"catalog_url": "https://example.invalid/catalog.json"})
            try:
                window.root.geometry("1000x700")
                window.catalog = {"releases": [
                    {"version": version, "packages": {"windows-x86_64": {}}} for version in ("0.8.4", "0.8.5")
                ]}
                window.fresh = True
                window.fill()
                window.root.update()
                browser = window.browser
                self.assertEqual(window.tabs.select(), str(window.play_tab))
                self.assertFalse(browser.table.winfo_ismapped())
                refresh.assert_not_called()
                window.tabs.select(window.server_tab)
                window.root.update()
                self.assertTrue(browser.search_field.winfo_ismapped())
                self.assertGreater(browser.table.winfo_height(), 100)
                self.assertTrue(browser.join_button.winfo_ismapped())
                self.assertLessEqual(browser.join_button.winfo_rootx() + browser.join_button.winfo_width(),
                                     window.root.winfo_rootx() + window.root.winfo_width())
                self.assertIs(browser.table.winfo_toplevel(), window.root)
                refresh.assert_called_once()
                favorites = manager.root / "server-favorites.json"
                key = "0.8.5|windows-x86_64"
                address = "127.0.0.1:27961"
                empty = "127.0.0.1:27960"
                browser.servers[address] = Server(address, "Official", "q3r_rooftop", "Autoball", 4, 8, 1, 21, "0.8.5")
                browser.servers[empty] = Server(empty, "Racing", "q3r_country01", "Racing", 4, 8, 0, 15, "0.8.5")
                browser.render()
                self.assertCountEqual(browser.table.get_children(), (address, empty))
                browser.players_only.set(True)
                browser.render()
                self.assertEqual(browser.table.get_children(), (address,))
                browser.search.set("country")
                self.assertEqual(browser.table.get_children(), ())
                browser.search.set("ROOFTOP")
                self.assertEqual(browser.table.get_children(), (address,))
                self.assertEqual(browser.table.set(address, "map"), "Rooftop Arena")
                browser.search.set("Rooftop Arena")
                self.assertEqual(browser.table.get_children(), (address,))
                browser.search.set("q3r_rooftop")
                self.assertEqual(browser.table.get_children(), (address,))
                browser.search.set("ROOFTOP")
                browser.version.set(browser.match_version("0.8.4"))
                browser.table.selection_set(address)
                window.root.update()
                self.assertEqual(browser.table.set(address, "bots"), "3")
                self.assertEqual(browser.join_button.cget("text"), "Install & Join")
                browser.toggle_favorite()
                self.assertEqual(load_favorites(favorites), {address})
                window.busy = True
                window.selected()
                self.assertTrue(browser.join_button.instate(["disabled"]))
                window.busy = False
                window.selected()
                with patch.object(window, "install_or_play") as join:
                    browser.join_button.invoke()
                    join.assert_called_once_with(True, key=key, connect=address)
                self.assertEqual(window.tabs.select(), str(window.play_tab))
                window.tabs.select(window.server_tab)
                window.root.update()
                self.assertEqual(browser.search.get(), "ROOFTOP")
                self.assertEqual(browser.address.get(), address)
                self.assertTrue(browser.players_only.get())
                self.assertEqual(browser.table.selection(), (address,))
                for index, detail_table in enumerate((browser.history.recent_table, browser.history.record_table), 1):
                    browser.history.tabs.select(index)
                    window.root.update()
                    self.assertTrue(detail_table.winfo_ismapped())
                    self.assertGreater(detail_table.winfo_height(), 100)
                    self.assertFalse(browser.search_field.winfo_ismapped())
                    self.assertTrue(browser.join_button.winfo_ismapped())
                    self.assertEqual(browser.address.get(), address)
                refresh.assert_called_once()
            finally:
                window.root.destroy()


if __name__ == "__main__":
    unittest.main()
