"""Desktop server browser and persistent launcher favorites."""
import json
import logging
import queue
import threading

from . import theme
from .core import atomic_json
from .ladder_history import (
    bundled_map_names, humans, load_history, load_map_names, map_title, match_mode, match_result,
    official_name, recent_matches, record_candidate, text_field,
)
from .servers import MAX_SERVERS, discover_servers, format_address, parse_address


def load_favorites(path):
    try:
        saved = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return set()
    favorites = set()
    if isinstance(saved, list):
        for value in saved[:MAX_SERVERS]:
            try:
                favorites.add(format_address(*parse_address(value)))
            except ValueError:
                continue
    return favorites


class LadderHistory:
    def __init__(self, tabs, cancel, map_names):
        import tkinter as tk
        from tkinter import ttk

        self.cancel = cancel
        self.map_names = map_names
        self.tabs = tabs
        self.events = queue.Queue()
        self.poll_id = None
        self.server = None
        self.matches = None
        self.scores = {}
        self.records = None
        self.failed = False

        self.players_only = tk.BooleanVar(tabs)
        self.matches_status = tk.StringVar(tabs)
        self.records_status = tk.StringVar(tabs)
        self.selected_label = tk.StringVar(tabs)
        self.recent_table, matches_tab = self.add_tab(ttk, "Recent matches", (
            ("date", "Started", 142), ("map", "Track", 180), ("mode", "Mode", 130),
            ("result", "Result", 200), ("players", "Players", 88),
        ), self.matches_status)
        ttk.Checkbutton(matches_tab, text="Only with players", variable=self.players_only, command=self.render).grid(
            row=1, column=1, columnspan=2, sticky="e", pady=(5, 0)
        )
        self.record_table, _ = self.add_tab(ttk, "Track records", (
            ("map", "Track", 180), ("mode", "Mode", 130), ("variant", "Conditions", 235),
            ("time", "Best time", 104), ("player", "Player", 124),
        ), self.records_status)
        self.render()

    def add_tab(self, ttk, title, columns, status):
        panel = ttk.Frame(self.tabs, padding=(0, 3, 0, 0))
        self.tabs.add(panel, text=title)
        panel.columnconfigure(0, weight=1)
        panel.rowconfigure(0, weight=1)
        table = ttk.Treeview(panel, columns=[key for key, _, _ in columns], show="headings", height=3,
                             style="Ladder.Treeview", selectmode="none")
        for key, label, width in columns:
            table.heading(key, text=label, anchor="w")
            table.column(key, width=width, minwidth=width, anchor="w")
        table.grid(row=0, column=0, columnspan=2, sticky="nsew")
        scroll = ttk.Scrollbar(panel, command=table.yview)
        scroll.grid(row=0, column=2, sticky="ns")
        table.configure(yscrollcommand=scroll.set)
        ttk.Label(panel, textvariable=status, style="Muted.TLabel").grid(row=1, column=0, sticky="w", pady=(5, 0))
        ttk.Label(panel, textvariable=self.selected_label, style="Muted.TLabel").grid(
            row=2, column=0, columnspan=3, sticky="w", pady=(3, 0)
        )
        return table, panel

    def select(self, server):
        name = official_name(server)
        if self.server == name:
            return
        self.server = name
        self.selected_label.set(name or "")
        if name and self.matches is None and self.poll_id is None:
            self.refresh()
        self.render()

    def refresh(self):
        if not self.server or self.poll_id is not None:
            return
        self.failed = False
        threading.Thread(target=load_history, args=(self.cancel, self.emit), daemon=True).start()
        self.poll_id = self.tabs.after(80, self.poll)
        self.render()

    def emit(self, event, result):
        self.events.put((event, result))

    def poll(self):
        try:
            event, result = self.events.get_nowait()
        except queue.Empty:
            self.poll_id = self.tabs.after(80, self.poll)
            return
        if event == "matches":
            self.matches = result
            self.scores = {}
            self.records = None
        elif event == "scores":
            self.scores = result
        elif event == "records":
            self.records = result
        self.failed = event == "error"
        if event in ("error", "records"):
            self.poll_id = None
        else:
            self.poll_id = self.tabs.after(80, self.poll)
        self.render()

    def render(self):
        self.recent_table.delete(*self.recent_table.get_children())
        self.record_table.delete(*self.record_table.get_children())
        if not self.server:
            message = "Select an official Q3Rally server to see its Ladder history."
        elif self.matches is None:
            message = "Ladder unavailable. Use Refresh to retry." if self.failed else "Loading Ladder history…"
        else:
            self.render_matches()
            self.render_records()
            return
        self.matches_status.set(message)
        self.records_status.set(message)

    def render_matches(self):
        matches = self.matches[self.server]
        players_only = self.players_only.get()
        recent = recent_matches(matches, players_only)
        for match in recent:
            count = len(humans(match))
            title = map_title(self.map_names, text_field(match, "map"))
            self.recent_table.insert("", "end", values=(
                text_field(match, "startTime").replace("T", " ")[:16], title, match_mode(match),
                self.scores.get(match["matchId"]) or match_result(match, None), str(count) if count else "Bots only",
            ))
        if self.failed:
            self.matches_status.set("Ladder unavailable. Showing results from the last successful refresh.")
        elif not recent:
            self.matches_status.set("No matches with human players yet." if players_only else "No reported matches yet.")
        else:
            self.matches_status.set(f"Showing {len(recent)} latest matches")

    def render_records(self):
        matches = self.matches[self.server]
        if matches and all(match.get("mode") == "GT_AUTOBALL" for match in matches):
            message = "Autoball scores are available under Recent matches."
        elif not any(record_candidate(match) for match in matches):
            message = "No human lap or sprint times recorded on this server yet."
        elif self.records is None:
            message = "Loading track records…"
        elif self.records[self.server] is None:
            message = "Some match details are unavailable. Use Refresh to retry."
        else:
            rows = self.records[self.server]
            for (track, mode, direction, weather, length), time, driver in rows:
                minutes, remainder = divmod(time, 60000)
                self.record_table.insert("", "end", values=(
                    map_title(self.map_names, track), mode, f"{direction} · {weather} · {length}",
                    f"{minutes}:{remainder // 1000:02}.{remainder % 1000:03}", driver,
                ))
            message = "Fastest laps and completed sprints" if rows else "No eligible human track records yet."
        if self.failed:
            message = "Ladder unavailable. Showing data from the last successful refresh."
        self.records_status.set(message)

    def destroy(self):
        if self.poll_id is not None:
            self.tabs.after_cancel(self.poll_id)


class ServerBrowser:
    def __init__(self, parent, favorites_path, launch):
        import tkinter as tk
        from tkinter import ttk

        self.favorites_path = favorites_path
        self.favorites = load_favorites(favorites_path)
        self.launch = launch
        self.servers = {}
        self.map_names = bundled_map_names()
        self.loaded_map_metadata = False
        self.events = queue.Queue()
        self.cancel = threading.Event()
        self.poll_id = None
        self.activated = False
        self.busy = False
        self.parent = parent
        self.versions = {}
        self.parent.bind("<Destroy>", self.destroyed)

        panel = ttk.Frame(parent, padding=(32, 16, 32, 0))
        panel.grid(sticky="nsew")
        panel.columnconfigure(0, weight=1)
        panel.rowconfigure(0, weight=1)

        views = ttk.Notebook(panel, style="Ladder.TNotebook")
        views.grid(row=0, column=0, sticky="nsew")
        results = ttk.Frame(views, padding=(0, 3, 0, 0))
        views.add(results, text="Server list")
        results.rowconfigure(1, weight=1)
        results.columnconfigure(0, weight=1)
        header = ttk.Frame(results)
        header.grid(row=0, column=0, columnspan=2, sticky="ew", pady=(3, 8))
        header.columnconfigure(1, weight=1)
        ttk.Label(header, text="Search").grid(row=0, column=0, sticky="w", padx=(0, 12))
        self.search = tk.StringVar(parent)
        self.search_field = ttk.Entry(header, textvariable=self.search, style="Server.TEntry")
        self.search_field.grid(row=0, column=1, sticky="ew", padx=(0, 16))
        self.only_favorites = tk.BooleanVar(parent)
        self.players_only = tk.BooleanVar(parent)
        ttk.Checkbutton(header, text="Favorites only", variable=self.only_favorites, command=self.render).grid(
            row=0, column=2, padx=(0, 12)
        )
        ttk.Checkbutton(header, text="Players online", variable=self.players_only, command=self.render).grid(
            row=0, column=3, padx=(0, 12)
        )
        columns = (
            ("name", "Server", 236), ("map", "Track", 180), ("mode", "Mode", 104),
            ("humans", "Players", 72), ("bots", "Bots", 47), ("ping", "Ping", 64),
            ("version", "Version", 71),
        )
        self.table = ttk.Treeview(results, columns=[key for key, _, _ in columns], show="headings",
                                  selectmode="browse", style="Servers.Treeview")
        for key, heading, width in columns:
            alignment = "w" if key in ("name", "map", "mode") else "center"
            self.table.heading(key, text=heading, anchor=alignment)
            self.table.column(key, width=width, minwidth=width, stretch=key in ("name", "map", "mode"),
                              anchor=alignment)
        self.table.grid(row=1, column=0, sticky="nsew")
        scroll = ttk.Scrollbar(results, command=self.table.yview)
        scroll.grid(row=1, column=1, sticky="ns")
        self.table.configure(yscrollcommand=scroll.set)
        self.table.tag_configure("offline", foreground=theme.QUIET)
        self.table.bind("<<TreeviewSelect>>", self.select_server)
        self.table.bind("<Double-1>", self.join_row)
        self.table.bind("<Return>", lambda event: self.join())

        summary = ttk.Frame(panel)
        summary.grid(row=1, column=0, sticky="ew", pady=(4, 6))
        summary.columnconfigure(0, weight=1)
        self.status = tk.StringVar(parent)
        self.filter_summary = tk.StringVar(parent)
        ttk.Label(summary, textvariable=self.status, style="Muted.TLabel").grid(row=0, column=0, sticky="w")
        ttk.Label(summary, textvariable=self.filter_summary, style="Muted.TLabel").grid(row=0, column=1, sticky="e")
        self.refresh_button = ttk.Button(summary, text="Refresh", style="Quiet.TButton", command=self.refresh)
        self.refresh_button.grid(row=0, column=2, padx=(12, 0))
        self.history = LadderHistory(views, self.cancel, self.map_names)
        actions = ttk.Frame(panel)
        actions.grid(row=2, column=0, sticky="ew")
        actions.columnconfigure(1, weight=1)
        ttk.Label(actions, text="Address").grid(row=0, column=0, sticky="w", padx=(0, 12))
        self.address = tk.StringVar(parent)
        self.address_field = ttk.Entry(actions, textvariable=self.address, style="Server.TEntry")
        self.address_field.grid(row=0, column=1, sticky="ew")
        self.address_field.bind("<Return>", lambda event: self.join())
        self.favorite_button = ttk.Button(actions, text="Add favorite", command=self.toggle_favorite)
        self.favorite_button.grid(row=0, column=2, sticky="ew", padx=12)
        self.join_button = ttk.Button(actions, text="Join", style="Primary.TButton", command=self.join)
        self.join_button.grid(row=0, column=3, rowspan=2, sticky="nsew")
        ttk.Label(actions, text="Game version").grid(row=1, column=0, sticky="w", padx=(0, 12), pady=(8, 0))
        self.version = tk.StringVar(parent)
        self.version_box = ttk.Combobox(actions, textvariable=self.version, state="disabled", style="Server.TCombobox")
        self.version_box.grid(row=1, column=1, sticky="ew", pady=(8, 0))
        self.hint = tk.StringVar(parent)
        ttk.Label(panel, textvariable=self.hint, style="Muted.TLabel").grid(row=3, column=0, sticky="w", pady=(8, 0))
        self.address.trace_add("write", self.update_actions)
        self.version.trace_add("write", self.update_actions)
        self.search.trace_add("write", lambda *_: self.render())
        self.render()
        self.update_actions()

    def set_versions(self, versions, preferred, busy):
        chosen = self.versions.get(self.version.get())
        self.versions = {
            f"v{version} · {'Installed' if installed else 'Available'} ({target})": (key, version, installed)
            for key, version, target, installed in versions
        }
        self.busy = busy
        self.version_box.configure(values=list(self.versions), state="disabled" if busy or not self.versions else "readonly")
        choices = {item[0]: label for label, item in self.versions.items()}
        reported = self.servers.get(self.address.get())
        matched = self.match_version(reported.version) if reported else None
        installed = next((label for label, item in self.versions.items() if item[2]), "")
        label = choices.get(chosen[0]) if chosen else None
        self.version.set(label or matched or choices.get(preferred) or installed or next(iter(self.versions), ""))
        self.update_actions()

    def match_version(self, version):
        return next((label for label, item in self.versions.items() if item[1] == version), None)

    def activate(self):
        if not self.activated:
            self.activated = True
            self.search_field.focus_set()
            self.refresh()

    def refresh(self):
        self.history.refresh()
        if self.poll_id is not None:
            return
        self.refresh_button.configure(state="disabled")
        self.status.set("Querying Q3Rally servers…")
        favorites = set(self.favorites)
        fetch_map_names = not self.loaded_map_metadata

        def find():
            try:
                result = discover_servers(favorites, self.cancel)
            except Exception:
                logging.exception("Server browser refresh failed")
                result = None
            self.events.put(("servers", result))
            if fetch_map_names and not self.cancel.is_set():
                self.events.put(("maps", load_map_names()))

        threading.Thread(target=find, daemon=True).start()
        self.poll_id = self.parent.after(80, self.poll)

    def poll(self):
        self.poll_id = None
        try:
            event, result = self.events.get_nowait()
        except queue.Empty:
            self.poll_id = self.parent.after(80, self.poll)
            return
        if event == "maps":
            self.refresh_button.configure(state="normal")
            if result:
                self.loaded_map_metadata = True
                self.map_names.update(result)
                self.render()
                self.history.render()
            return
        if self.loaded_map_metadata:
            self.refresh_button.configure(state="normal")
        else:
            self.poll_id = self.parent.after(80, self.poll)
        if result is None:
            self.status.set("Refresh failed. You can still enter a server address.")
            return
        servers, online_masters = result
        self.servers = {server.address: server for server in servers}
        self.render()
        self.update_actions()
        if online_masters:
            self.status.set(f"Online servers found · {len(servers)}" if servers else "No online Q3Rally servers found.")
        else:
            self.status.set("Master servers did not respond. Favorites and direct addresses are still available.")

    def render(self):
        selected = self.address.get()
        self.table.delete(*self.table.get_children())
        all_addresses = self.favorites | self.servers.keys()
        favorites_only = self.only_favorites.get()
        players_only = self.players_only.get()
        needle = self.search.get().strip().casefold()
        addresses = set()
        for address in all_addresses:
            if favorites_only and address not in self.favorites:
                continue
            server = self.servers.get(address)
            if players_only and (not server or not server.humans):
                continue
            searchable = (address,)
            if server:
                searchable += (server.name, server.map, map_title(self.map_names, server.map), server.mode)
            if not needle or any(needle in field.casefold() for field in searchable):
                addresses.add(address)
        summary = f"Showing {len(addresses)} of {len(all_addresses)}" if favorites_only or players_only or needle else ""
        self.filter_summary.set(summary)
        online = [self.servers[address] for address in addresses if address in self.servers]
        online.sort(key=lambda server: (
            server.address not in self.favorites, -(server.humans or 0), server.ping_ms, server.name.casefold(),
        ))
        for server in online:
            name = f"★  {server.name}" if server.address in self.favorites else server.name
            humans = str(server.humans) if server.humans is not None else "—"
            slots = str(server.slots) if server.slots is not None else "—"
            bots = max(0, server.clients - server.humans) if None not in (server.clients, server.humans) else "—"
            self.table.insert("", "end", iid=server.address, values=(
                name, map_title(self.map_names, server.map), server.mode, f"{humans}/{slots}", bots, f"{server.ping_ms} ms",
                f"v{server.version}" if server.version else "—",
            ))
        for address in sorted(addresses.difference(self.servers)):
            self.table.insert("", "end", iid=address, tags=("offline",), values=(f"★  {address}", "", "Saved"))
        if selected and self.table.exists(selected):
            self.table.selection_set(selected)

    def select_server(self, _event=None):
        selection = self.table.selection()
        if not selection:
            return
        address = selection[0]
        if self.address.get() == address:
            return
        self.address.set(address)
        server = self.servers.get(address)
        if server and (version := self.match_version(server.version)):
            self.version.set(version)
        self.update_actions()

    def update_actions(self, *_):
        address = self.address.get().strip()
        try:
            normalized = format_address(*parse_address(address))
        except ValueError:
            normalized = None
        chosen = self.versions.get(self.version.get())
        self.favorite_button.configure(text="Remove favorite" if normalized in self.favorites else "Add favorite",
                                       state="normal" if normalized else "disabled")
        self.join_button.configure(text="Join" if not chosen or chosen[2] else "Install & Join",
                                   state="normal" if normalized and chosen and not self.busy else "disabled")
        server = self.servers.get(normalized)
        self.history.select(server)
        if self.busy:
            self.hint.set("A launcher operation is in progress.")
        elif not chosen:
            self.hint.set("Install a game version to join a server.")
        elif server and server.version and chosen[1] != server.version:
            self.hint.set(f"This server reports v{server.version}. Confirm your game version before joining.")
        elif server and not server.version:
            self.hint.set("This server did not report its game version.")
        else:
            self.hint.set("")

    def toggle_favorite(self):
        address = format_address(*parse_address(self.address.get()))
        updated = set(self.favorites)
        if address in updated:
            updated.remove(address)
        elif len(updated) < MAX_SERVERS:
            updated.add(address)
        else:
            self.status.set(f"You can save up to {MAX_SERVERS} favorites.")
            return
        try:
            atomic_json(self.favorites_path, sorted(updated))
        except OSError:
            logging.exception("Could not save server favorites")
            self.status.set("Could not save favorites.")
            return
        self.favorites = updated
        self.render()
        self.update_actions()

    def join_row(self, event):
        if address := self.table.identify_row(event.y):
            self.table.selection_set(address)
            self.select_server()
            self.join()

    def join(self):
        if self.join_button.instate(["disabled"]):
            return
        address = format_address(*parse_address(self.address.get()))
        key, _, _ = self.versions[self.version.get()]
        self.launch(address, key)

    def destroyed(self, event):
        if event.widget is self.parent:
            self.cancel.set()
            self.history.destroy()
            if self.poll_id is not None:
                self.parent.after_cancel(self.poll_id)
