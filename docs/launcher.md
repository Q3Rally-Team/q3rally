# Q3Rally Launcher

The launcher published alongside Q3Rally v0.9 is **v0.5.2**. It bundles its
Python/Tk runtime. Extract the complete ZIP before starting it.
See the [installation section of the game manual](q3rally_manual.html#installation)
for player setup.

Launcher v0.5.2 renders release-note links and uses the Q3Rally app icon.
Verified incremental updates and compatible patch-line data copies were
introduced in v0.4.0. See [incremental updates](incremental-updates.md) for
the package and signing workflow.

## Distribution and supported targets

- [Official launcher and game downloads](https://www.q3rally.com/downloads/)
- [Signed production catalog](https://www.q3rally.com/launcher/catalog.json)
- [Signed test catalog](https://www.q3rally.com/launcher/catalog-test.json)
- [Full game archives on GitHub](https://github.com/Q3Rally-Team/q3rally/releases)

Targets: `windows-x86`, `windows-x86_64`, `linux-x86`, `linux-x86_64`,
`macos-x86_64`, `macos-arm64`. Linux x86 launcher builds use Debian 12
(glibc 2.36); game packages require system SDL2/libcurl. Native CI tests cover
all six targets. Physical Mac graphics/audio/Gatekeeper checks remain open;
apps are not Developer-ID signed or notarized.

## Behavior and data

The launcher recommends the newest compatible stable game while allowing older
published versions side by side. Installation verifies signed catalog metadata,
SHA-256 and package manifests. Downloads can pause/resume; staged replacements
roll back on failure. An intact installed game can launch offline. File checks,
repair, running-game protection, diagnostic logs and launcher self-update are
included. Workflows create test artifacts and never publish releases automatically.

The **Servers** tab combines the public Q3Rally lists from dpmaster and the
ioquake3 directory. It shows the map, game mode, human players, bots, ping and
the reported game version when available. Track names come from the game
and Ladder metadata, with map IDs as the fallback. Search by server name,
track name or ID, mode or address, or filter by favorites and servers with
human players online.
Choose a server or enter an address, select a game version and use **Join**.
The reported version is preselected when available. The launcher shows
download and launch progress in **Play** and retains your server filters and
selection when you switch back. Favorites are saved locally and can be used
when the master servers are unavailable.

Select one of the two official servers to see its five most recent Ladder
matches. Use **Only with players** to skip bot-only matches. **Track records**
shows the fastest human laps and completed sprints by track, mode, direction
and weather. Match reports that include a route length get separate entries
for each length. **Refresh** also reloads the Ladder data for the selection.

Writable data is separate from installed files:

- Windows: `%LOCALAPPDATA%/Q3RallyLauncher`
- macOS: `~/Library/Application Support/Q3RallyLauncher`
- Linux: `${XDG_DATA_HOME:-~/.local/share}/q3rally-launcher`

Each game version has `versions/<version>-<target>` and `user-data/<version>`.
From v0.4.0, newly installed patch versions in the same major/minor line copy
the previous installed version's complete user-data directory on first launch,
only when the destination does not exist and the source is not running.
The old directory remains separate. Cross-line upgrades retain explicit import.
Removing a game retains user data. Profile import copies identity/favorites,
not complete settings, progress or remote credentials. A full manual migration
must happen with the game closed and must not overwrite an existing destination.

The installation-folder selector below the version list chooses where new game
versions are installed. The choice and previously used folders are saved in
`game-storage.json` under the launcher data directory. Existing versions remain
visible in their original folders; verify, reinstall and remove continue to use
the correct folder. Profiles, download cache, logs and managed launcher updates
remain in the standard launcher data directory. A disconnected game drive does
not remove its saved folder preference. The selector is disabled during operations.

The launcher starts maximized and the release list has additional horizontal space.

Graphics selection belongs to the actual installed game executable. On Windows,
Settings > System > Display > Graphics > add the game EXE > Options > High
performance. The executable path changes with each separately installed version.

## Development and validation

Use Python 3.13 with Tk:

```text
python -m pip install -r launcher/requirements.txt
python run_launcher.py
python -m unittest discover -s tests -p test_launcher.py -v
python tools/build_launcher.py --output output/launcher-build
```

`--data-dir` isolates test installations. CLI actions include
`--action list|install|play|verify|remove --version 0.9`.
`--development` permits HTTP only on loopback; signatures stay mandatory.
`launcher.yml` builds all six native packages and validates the frozen runtime.
Use `launcher/requirements-publishing.txt` only for signing/publishing tools.

`launcher/config.json` contains the production endpoint and public Ed25519 key.
The private key stays outside Git under
`%LOCALAPPDATA%/Q3RallyRelease/Keys/release-1.pem`. Never include it in a package,
log, source commit or web upload. Catalogs require increasing sequence numbers
and an expiry; refresh them before expiry even if no new game is released.
Mac HTTPS uses the bundled CA file and configured HTTP/1.1 ALPN; retain these
settings and the launcher User-Agent when changing network code.

The catalog lives in `/var/www/q3rally-launcher`, outside the Astro build.
The game uses the separate [plain-text version feed](https://ladder.q3rally.com/version.txt).
See [release procedure](releasing.md). Historical build investigations and CI
evidence are retained in [the development archive](history/launcher-development.md).
