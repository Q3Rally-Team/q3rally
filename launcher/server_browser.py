"""Desktop server browser and persistent launcher favorites."""
import json
import logging
import queue
import threading

from . import theme
from .core import atomic_json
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


class ServerBrowser:
    def __init__(self, parent, favorites_path, versions, selected_version, launch):
        import tkinter as tk
        from tkinter import ttk

        self.favorites_path = favorites_path
        self.favorites = load_favorites(favorites_path)
        self.launch = launch
        self.servers = {}
        self.events = queue.Queue()
        self.cancel = threading.Event()
        self.poll_id = None
        self.dialog = tk.Toplevel(parent)
        self.dialog.title("Q3Rally Server Browser")
        self.dialog.transient(parent)
        self.dialog.configure(background=theme.BACKGROUND)
        self.dialog.geometry("940x550")
        self.dialog.minsize(820, 470)
        self.dialog.protocol("WM_DELETE_WINDOW", self.close)
        self.dialog.bind("<Escape>", lambda event: self.close())
        self.dialog.bind("<Destroy>", self.destroyed)
        self.dialog.columnconfigure(0, weight=1)
        self.dialog.rowconfigure(0, weight=1)

        panel = ttk.Frame(self.dialog, padding=22)
        panel.grid(sticky="nsew")
        panel.columnconfigure(0, weight=1)
        panel.rowconfigure(1, weight=1)

        header = ttk.Frame(panel)
        header.grid(row=0, column=0, sticky="ew", pady=(0, 12))
        header.columnconfigure(0, weight=1)
        ttk.Label(header, text="Servers", style="Title.TLabel").grid(row=0, column=0, sticky="w")
        self.only_favorites = tk.BooleanVar(self.dialog)
        ttk.Checkbutton(header, text="Favorites only", variable=self.only_favorites, command=self.render).grid(
            row=0, column=1, padx=(0, 12)
        )
        self.refresh_button = ttk.Button(header, text="Refresh", command=self.refresh)
        self.refresh_button.grid(row=0, column=2)

        results = ttk.Frame(panel)
        results.grid(row=1, column=0, sticky="nsew")
        results.rowconfigure(0, weight=1)
        results.columnconfigure(0, weight=1)
        columns = (
            ("name", "Server", 236), ("map", "Track", 114), ("mode", "Mode", 104),
            ("humans", "Players", 72), ("bots", "Bots", 47), ("ping", "Ping", 64),
            ("version", "Version", 71),
        )
        style = ttk.Style(self.dialog)
        style.configure("Servers.Treeview", rowheight=34)
        self.table = ttk.Treeview(results, columns=[key for key, _, _ in columns], show="headings",
                                  selectmode="browse", style="Servers.Treeview")
        for key, heading, width in columns:
            alignment = "w" if key in ("name", "map", "mode") else "center"
            self.table.heading(key, text=heading, anchor=alignment)
            self.table.column(key, width=width, minwidth=width, stretch=key in ("name", "map", "mode"),
                              anchor=alignment)
        self.table.grid(row=0, column=0, sticky="nsew")
        scroll = ttk.Scrollbar(results, command=self.table.yview)
        scroll.grid(row=0, column=1, sticky="ns")
        self.table.configure(yscrollcommand=scroll.set)
        self.table.tag_configure("offline", foreground=theme.QUIET)
        self.table.bind("<<TreeviewSelect>>", self.select_server)
        self.table.bind("<Double-1>", self.join_row)
        self.table.bind("<Return>", lambda event: self.join())

        self.status = tk.StringVar(self.dialog)
        ttk.Label(panel, textvariable=self.status, style="Muted.TLabel").grid(row=2, column=0, sticky="w", pady=9)
        actions = ttk.Frame(panel)
        actions.grid(row=3, column=0, sticky="ew")
        actions.columnconfigure(1, weight=1)
        ttk.Label(actions, text="Address").grid(row=0, column=0, sticky="w", padx=(0, 12))
        self.address = tk.StringVar(self.dialog)
        entry = ttk.Entry(actions, textvariable=self.address)
        entry.grid(row=0, column=1, sticky="ew")
        entry.bind("<Return>", lambda event: self.join())
        self.favorite_button = ttk.Button(actions, text="Add favorite", command=self.toggle_favorite)
        self.favorite_button.grid(row=0, column=2, sticky="ew", padx=12)
        self.join_button = ttk.Button(actions, text="Join", style="Primary.TButton", command=self.join)
        self.join_button.grid(row=0, column=3, rowspan=2, sticky="nsew")
        ttk.Label(actions, text="Game version").grid(row=1, column=0, sticky="w", padx=(0, 12), pady=(8, 0))
        self.versions = {
            f"v{version} · {'Installed' if installed else 'Available'} ({target})": (key, version, installed)
            for key, version, target, installed in versions
        }
        self.version = tk.StringVar(self.dialog)
        version_box = ttk.Combobox(actions, values=list(self.versions), textvariable=self.version, state="readonly")
        version_box.grid(row=1, column=1, sticky="ew", pady=(8, 0))
        if self.versions:
            self.version.set(next(
                (label for label, (key, _, _) in self.versions.items() if key == selected_version),
                next((label for label, (_, _, installed) in self.versions.items() if installed), next(iter(self.versions))),
            ))
        else:
            version_box.configure(state="disabled")
        self.hint = tk.StringVar(self.dialog)
        ttk.Label(panel, textvariable=self.hint, style="Muted.TLabel").grid(row=4, column=0, sticky="w", pady=(8, 0))
        self.address.trace_add("write", self.update_actions)
        self.version.trace_add("write", self.update_actions)
        self.render()
        self.update_actions()
        self.dialog.grab_set()
        entry.focus_set()
        self.refresh()

    def refresh(self):
        self.refresh_button.configure(state="disabled")
        self.status.set("Querying Q3Rally servers…")
        favorites = set(self.favorites)

        def find():
            try:
                self.events.put(discover_servers(favorites, self.cancel))
            except Exception:
                logging.exception("Server browser refresh failed")
                self.events.put(None)

        threading.Thread(target=find, daemon=True).start()
        self.poll_id = self.dialog.after(80, self.poll)

    def poll(self):
        self.poll_id = None
        try:
            result = self.events.get_nowait()
        except queue.Empty:
            self.poll_id = self.dialog.after(80, self.poll)
            return
        self.refresh_button.configure(state="normal")
        if result is None:
            self.status.set("Refresh failed. You can still enter a server address.")
            return
        servers, online_masters = result
        self.servers = {server.address: server for server in servers}
        self.render()
        if online_masters:
            self.status.set(f"Online servers found · {len(servers)}" if servers else "No online Q3Rally servers found.")
        else:
            self.status.set("Master servers did not respond. Favorites and direct addresses are still available.")

    def render(self):
        selected = self.address.get()
        self.table.delete(*self.table.get_children())
        addresses = set(self.favorites)
        if not self.only_favorites.get():
            addresses.update(self.servers)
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
                name, server.map, server.mode, f"{humans}/{slots}", bots, f"{server.ping_ms} ms",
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
        if server and server.version:
            version = next((label for label, item in self.versions.items() if item[1] == server.version), None)
            if version:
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
                                   state="normal" if normalized and chosen else "disabled")
        server = self.servers.get(normalized)
        if not chosen:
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
        self.close()
        self.launch(address, key)

    def destroyed(self, event):
        if event.widget is self.dialog:
            self.cancel.set()
            if self.poll_id is not None:
                self.dialog.after_cancel(self.poll_id)

    def close(self):
        self.dialog.destroy()
