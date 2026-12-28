# Q3Rally v0.9 documentation

Use the [game manual](q3rally_manual.html) for playing, hosting and mapping.
The [Ladder service reference](q3rally_ladder_service.html) documents the
v0.9 client, the public Ladder and the bundled backends. The
[developer notes](q3rally_dev_notes.html) link to the current source
references and retain the earlier investigations.

The release anchors are the [v0.9 game tag](https://github.com/Q3Rally-Team/q3rally/releases/tag/v0.9),
[Launcher v0.5.2 in the official downloads](https://www.q3rally.com/downloads/)
and [Dedicated Server Hotfix 1](https://github.com/Q3Rally-Team/q3rally/releases/tag/v0.9-dedicated-hotfix.1).
See the [release record](releasing-v0.9.md) for what each package contains.

## From Markdown to the HTML guides

| Markdown source | HTML section | What to read in the source |
| --- | --- | --- |
| [Launcher](launcher.md) and [incremental updates](incremental-updates.md) | [Install or upgrade](q3rally_manual.html#installation) | Data paths, signing and packaging |
| [Drag Race](drag-race.md) and [launch RPM calibration](drag-launch-rpm-calibration.md) | [Playing Drag Race](q3rally_manual.html#drag-race) | Full heat, tournament, physics and tuning rules |
| [HUD](hud-v09.md) and [race feedback](race-feedback.md) | [HUD and scoreboard](q3rally_manual.html#hud) | Mode layouts, options, feedback and validation |
| [Demo player](demo-player.md) | [Demos and graphics benchmark](q3rally_manual.html#demos) and [developer reference](q3rally_dev_notes.html#native-interface) | Playback commands, implementation and error handling |
| [End-screen replay](end-replay.md) | — | The decisive moment behind the end screen: what each mode shows, the recording and the copies |
| [Drag Race maps](drag-race-map.md), [BPD track lengths](bpd-track-lengths.md) and [Radiant map settings](radiant-map-settings.md) | [Mapping reference](q3rally_manual.html#tab-mapping) | Entity keys, geometry, route authoring and rebuild steps |
| [Ladder payload notes](ladder_payload_semantics.md) and [mode test matrix](e2e_mode_test_matrix.md) | [Ladder setup and API](q3rally_ladder_service.html) | Serializer fields, historical policy and test cases |
| [Native layout](native-webstyle.md), [UI navigation](ui-navigation.md) and [Windows libcurl](windows-libcurl.md) | [v0.9 developer reference](q3rally_dev_notes.html#tab-release) | Layout measurements, API conventions and build evidence |

## Working references and historical records

- [Release procedure](releasing.md), [repository workflow](repository-workflow.md)
  and [roadmap](roadmap.md) describe how the project is maintained. The
  [v0.8 packaging guide](releasing-v0.8.md) is a versioned reference.
- [Installation](install-validation.md), [dedicated](dedicated-validation.md),
  [graphics](graphics-preset-validation.md) and [macOS](mac-client-manual-checklist.md)
  validation keep their evidence and test scope in Markdown. The dated racing
  and deathmatch bot investigations are also useful as historical records.
- [Map working files](maps/), [asset inventory](assets/), [weapons](weapons/),
  [sounds](sounds/), [textures](textures/) and [contracts and examples](contracts/)
  belong with the data they describe. The [archive](history/) retains older plans
  and investigations.
