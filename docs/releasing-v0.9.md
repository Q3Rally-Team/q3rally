# Q3Rally v0.9 release record

[Q3Rally v0.9](https://github.com/Q3Rally-Team/q3rally/releases/tag/v0.9)
was released on 12 December 2026 for Windows and Linux (x86 and x86_64)
and macOS (Intel and Apple Silicon). The game archives ship the source tag
reference and have published SHA-256 checksums. The corresponding launcher
update is **v0.5.2**, available from the
[official downloads](https://www.q3rally.com/downloads/).

[Dedicated Server Hotfix 1](https://github.com/Q3Rally-Team/q3rally/releases/tag/v0.9-dedicated-hotfix.1)
is a separate server update for dropped Drag Race shifts. It keeps the v0.9
game version and works with the released v0.9 client and Launcher v0.5.2.

## Player and server changes

- Native menus, Garage, HUD, scoreboards and results share the redesigned layout
  across Windows, Linux and macOS. The embedded browser prototype was removed.
- The Garage has vehicle bays and a Paintshop with named designs, stickers and
  Solid, Metallic and Pearl finishes. The Paint Gallery can share and install
  designs when the gallery service is available. Publishing needs an activated
  Ladder profile.
- The Driving School includes an interactive tutorial and eight lessons. Drag
  Race has three strips, practice, duels and 4-, 8- or 16-driver tournaments.
- OpenGL 2 adds weather feedback, car dirt and wetness, adjustable reflections
  and a repeatable graphics benchmark. The game also includes revised server
  rotations, new achievements and newly created art and sound replacements.

See the [v0.9 manual](q3rally_manual.html), [changelog](../changelog.txt),
[Drag Race guide](drag-race.md),
[native interface notes](native-webstyle.md), [HUD guide](hud-v09.md) and
[asset inventory](assets/README.md).

## Release checklist reference

These steps record the checks to repeat when rebuilding or preparing another
release. The physical Mac checklist remains a separate validation record.

1. Review the integration PR and its build and Ladder service checks. Confirm
   clean installs and test an upgrade from v0.8.5. Check what happens to local
   profiles, settings, progress, ghosts and replays across the version boundary.
2. Run **Release packages** from the exact candidate commit and retain the
   results for all six targets. Use the default empty `base_version` for full
   packages. Set a base explicitly only after testing that incremental path.
3. Smoke-test offline play, dedicated server and client compatibility, Drag
   results and replay, Garage/Paintshop, registration and ghost uploads. Test
   Paint Gallery and web profile flows against staging before advertising them.
   Check graphics and audio on physical Intel and Apple Silicon Macs, including
   Gatekeeper. See the [Mac checklist](mac-client-manual-checklist.md).
4. Confirm the production Ladder and website contract with the service owners.
   Test backend changes, data preservation and rollback in staging. Set the
   deployment order before releasing clients that depend on the new endpoints.
5. Review the asset inventory and the credits included in the game
   archives. Publish the exact tested source and archives with checksums.
6. Follow the [release procedure](releasing.md) for the tag, signed launcher
   catalog, download checks and version feed. Once the release is available,
   update the website, Wiki release status and ModDB announcement.
