Q3Rally - *It's damn fast, baby*
================================

Q3Rally is a standalone game based on ioquake3. This repository contains the
Q3Rally engine changes, game data, project documentation, tests, and the
optional Ladder service used for match reporting.

## Quick Links

* Engine build instructions: [engine/README.md](engine/README.md)
* Ladder payload contract: [docs/ladder_payload_semantics.md](docs/ladder_payload_semantics.md)
* Ladder E2E mode matrix: [docs/e2e_mode_test_matrix.md](docs/e2e_mode_test_matrix.md)
* Python Ladder service: [ladder_service/README.md](ladder_service/README.md)
* PHP Ladder webservice: [ladder_service/php_webservice/README.md](ladder_service/php_webservice/README.md)
* CTF4 announcer asset notes: [baseq3r/sound/teamplay/README.md](baseq3r/sound/teamplay/README.md)

* Roadmap: [docs/roadmap.md](docs/roadmap.md)
* v0.9 changes and release checks: [docs/releasing-v0.9.md](docs/releasing-v0.9.md)
* Player and server guides: [Q3Rally Wiki](https://github.com/Q3Rally-Team/q3rally/wiki)
* Launcher: [docs/launcher.md](docs/launcher.md)
* Repository workflow: [docs/repository-workflow.md](docs/repository-workflow.md)

## Release packaging

Use `make_release.py` to audit assets and package existing platform builds.
See the [release procedure](docs/releasing.md) and the
[game asset and license inventory](docs/assets/README.md).

## Repository Layout

* `engine/` - Q3Rally's ioquake3-derived engine source and build scripts.
* `baseq3r/` - game data, scripts, bots, sounds, and asset placeholders.
* `docs/` - project documentation and Ladder payload specifications.
* `ladder_service/` - Python and PHP implementations of the match reporting service.
* `tests/` - acceptance notes and test documentation.

## Resources

* [Q3Rally Website](https://www.q3rally.com)
* [Q3Rally on ModDB](https://www.moddb.com/games/q3rally)
* [Q3Rally on Discord](https://discord.gg/rX8Sxmh)

## License

Q3Rally is licensed under the GNU General Public License version 2
([COPYING](COPYING)).

* The source code in `engine/` is licensed under the GPLv2 or later unless
  specified otherwise ([engine/docs/COPYING.txt](engine/docs/COPYING.txt)).
* The launcher (`launcher/`), the Ladder service (`ladder_service/`), the
  tools (`tools/`), the tests and the release scripts are licensed under the
  GPLv2 or later as well.
* The game data in `baseq3r/` is licensed under the GPLv2
  ([baseq3r/documents/license.txt](baseq3r/documents/license.txt)). Some
  third-party parts of it are "version 2 only", so the data stays at version 2.
* Third-party authors and their licenses are listed in
  [baseq3r/documents/credits.txt](baseq3r/documents/credits.txt).
* The license status of every file is tracked in
  [docs/assets/lizenz_einheiten.csv](docs/assets/lizenz_einheiten.csv)
  (see [docs/assets/README.md](docs/assets/README.md)).
