# Q3Rally roadmap

Q3Rally v0.9 and Launcher v0.5.2 are the stable releases covered here.
See the [v0.9 release record](releasing-v0.9.md) for the published archives,
release checks and the dedicated-server hotfix.

## Stable updates since v0.8.1

- Game v0.8.2 to v0.8.4 improved track selection, bot driving lines and
  vehicle customization. Launcher patches added verified incremental updates.
- Game v0.8.5 added instant offline Ladder registration and fixed Windows
  x86 dedicated server collision setup.
- Launcher v0.5.1 added an integrated server browser, direct join, match
  history and track records.

## Released: v0.8 and v0.8.1

- Standalone English launcher v0.2.1, signed catalog, verified downloads,
  side-by-side installs, repair, offline launch, isolated user data and self-update.
- Game and launcher packages for Windows/Linux x86 and x86_64 and macOS Intel/ARM.
- Embedded demo player with metadata, recording names, seeking and revised controls.
- Menu fonts, dialog hit targets, Back-button placement and car-preview orientation.
- Country01 camera/racing-line fixes, intermission camera/vehicle fixes,
  checkpoint/Sprint feedback and reduced rear-weapon smoke wind coupling.
- Low graphics framebuffer fix, asset repairs, static Windows libcurl and
  dedicated-server/bot/rotation fixes.
- Local profile format v2. Web login, linkage and synchronization remain v0.9 work.
- v0.8.1 restores optional Offline Ladder registration during profile creation
  and accepts both pending and active registration responses. Existing profiles
  without a registration can use the restored prompt.

All six native v0.8.1 package validations passed, including dedicated lap/Sprint
and loopback registration checks. Windows/Linux client checks and user network,
long-match, launcher installation and game-start checks passed. Native macOS CI
does not replace physical Mac graphics, audio or Gatekeeper testing.

Release evidence: [v0.8.1 CI](https://github.com/Q3Rally-Team/q3rally/actions/runs/41556169590).
The earlier item numbers and development notes are preserved in
[the archived v0.8 roadmap](history/v08-roadmap.md).

## Ongoing maintenance

- Start from the official released source and keep Tryout synchronized as an
  experimental repository; see [repository workflow](repository-workflow.md).
- Collect and reproduce the user's remaining small issues before assigning
  them to a patch. No new game version is assigned by repository housekeeping.
- Retain clean-install, settings/profile persistence, native package, Ladder,
  dedicated-server and multiplayer regression checks for affected changes.
- Complete physical Mac graphics/audio/Gatekeeper checks on borrowed hardware;
  Intel results do not cover Apple Silicon. See [checklist](mac-client-manual-checklist.md).
- Continue less-used UI/font and asset appearance checks; record graphics
  performance comparisons when hardware is available. SMAA remains optional
  and uncommitted to a release.

## Released in v0.9

- Native menus, loading screens, HUD, scoreboards and results.
- Driving School with an interactive tutorial and eight lessons.
- Drag Race practice, duels and knockout tournaments on three strips.
- Garage bays, named Paintshop designs and additional OpenGL 2 effects.
- A graphics benchmark and revised dedicated-server rotations.

See the [v0.9 game manual](q3rally_manual.html),
[native layout reference](native-webstyle.md) and [HUD details](hud-v09.md).

## Central web profile design

The [profile design](central-profile-model.md) proposes a website-managed identity.
The complete rollout covers website registration/login,
explicit game-profile linkage, authoritative retrieval, offline-progress sync
after basic validation and device management. Offline play remains equal, with
explicitly limited tamper protection. Preserve native career scoring; keep
Arcade leaderboards separate. See [profile model](central-profile-model.md) and
[v0.8 local format](profile-format-v08.md).

Pre-1.0 progress may be reset. Retain profile identities where possible. From
v1.0, freeze the scoring rules; additional ranks and achievements remain possible.
The retired Dedicated-only prototype must not be deployed.
