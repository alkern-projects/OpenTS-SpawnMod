# OpenTS SpawnMod

[![Release](https://img.shields.io/github/v/release/alkern-projects/OpenTS-SpawnMod?include_prereleases&label=release)](https://github.com/alkern-projects/OpenTS-SpawnMod/releases)
[![Downloads](https://img.shields.io/github/downloads/alkern-projects/OpenTS-SpawnMod/total?label=downloads)](https://github.com/alkern-projects/OpenTS-SpawnMod/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE.md)

OpenTS SpawnMod is a modified version of [OpenTS](https://github.com/OpenTS-Developers/OpenTS),
the open-source rebuild of the Tiberian Sun engine. It adds a spawn panel and
single-player cheats (fast build, money, god mode, reveal map and more), plus modern
RTS controls, attack move, queued orders and frame-rate independent scrolling.
Everything else is upstream OpenTS (0.2.0 development, after rc1).

![Gameplay](screenshots/gameplay.jpg)

## Features

### Controls

| Feature | Description |
| --- | --- |
| **Modern mouse** | Left click selects, right click gives orders, hold the right button and drag to scroll. A quick right click is always an order. Building placement, repair, sell, power, waypoint and superweapon modes keep the classic controls. Turn it on or off in **Options → Game Controls → Modern Mouse**. |
| **Attack move** | Press A, then left click a destination. The units head for it, stop to fight enemies that come within weapon range, then carry on. Right click cancels. Works on the radar too. In multiplayer it falls back to a guard-area order. |
| **Queued orders** | Hold **Shift** (or Q) while giving move orders to queue destinations; the units visit them in turn. Shift also queues attack move destinations. |
| **Double-click select** | Double-click one of your units to select every unit of that type on screen. |
| **Batch production** | Shift-click a unit in the sidebar to queue five at once. The production queue holds up to 99 units instead of 5. |
| **Frame-rate independent scrolling** | Edge and drag scrolling run at the same speed on every computer instead of speeding up with the frame rate, so the Scroll Rate slider works again on fast PCs. |

![Attack move: Mammoth Mk IIs firing on Nod Titans while moving to their destination](screenshots/attack-move.jpg)
<p align="center"><i>Attack move: the Mammoths fire on the Titans in range and keep going.</i></p>

### Cheats (campaign and skirmish only)

Everything is in the **spawn panel (F5)**:

| Control | Description |
| --- | --- |
| **Spawn** | Pick any infantry, vehicle, aircraft or building and click the map to place it for free. Choose the owner, quantity (1, 5 or 10) and veterancy (Rookie, Veteran or Elite), and filter by faction (All, GDI, Nod, Other). |
| **Fast Build** | Everything you build takes one second. Each step is still paid for, and queued units wait for a free factory. |
| **+10000** | Gives you 10000 credits. |
| **Reveal Map** | Removes the shroud from the whole map. |
| **God Mode** | Your units and buildings take no damage. |
| **Power** | Your power always covers your drain. |
| **SW Ready** | Your super weapons are kept fully charged. |
| **Unlock All** | Removes tech level and prerequisite limits, so everything your side owns can be built. |
| **Heal Sel / Elite Sel / Delete Sel** | Heals, promotes to elite or removes the selected objects. |

Switches that are on are lit in the panel. Cheats change the game on your machine
only, so they are disabled in multiplayer.

![Spawn panel with Elite veterancy, spawning for Nod](screenshots/spawn-panel.jpg)
<p align="center"><i>Spawn panel (F5): owner, quantity, veterancy, faction filter and cheat buttons.</i></p>

![Spawn panel filtered to Nod vehicles with Unlock All on](screenshots/spawn-buildings.jpg)
<p align="center"><i>Faction filter set to Nod; with Unlock All on, the sidebar offers the whole tech tree.</i></p>

## Default keys

| Key | Action | `KEYBOARD.INI` entry |
| --- | --- | --- |
| A | Attack move | `AttackMove=65` |
| S | Stop | `StopObject=83` |
| Shift / Q (hold) | Queue orders | built in |
| Double-click unit | Select all of that type on screen | built in |
| Shift + sidebar click | Queue five units | built in |
| F5 | Spawn panel | `SpawnPanel=116` |
| F6 | Fast construction on/off | `FastBuild=117` |
| F7 | +10000 credits | `AddMoney=118` |

The new commands appear in **Options → Keyboard** under *Interface* and *Control*,
where they can be rebound. If your `KEYBOARD.INI` already binds A to
`ToggleAlliance`, set `ToggleAlliance=0` to free it.

## Installation

1. Own Tiberian Sun from **Command & Conquer The Ultimate Collection** (Steam or
   EA App) and run it once.
2. Open the game folder. On Steam: right click the game → **Manage → Browse local files**.
3. Back up `Game.exe` and `Language.dll` (copy them into a folder such as `backup`).
4. Download the latest zip from [Releases](https://github.com/alkern-projects/OpenTS-SpawnMod/releases)
   and extract everything into the game folder (`Game.exe`, `Language.dll` and the `ui`
   folder), replacing the files when asked.
5. Open `KEYBOARD.INI` in the game folder and add the keys under `[Hotkey]`:

   ```ini
   [Hotkey]
   AttackMove=65
   SpawnPanel=116
   FastBuild=117
   AddMoney=118
   ```

   If the file has `ToggleAlliance=65`, change it to `ToggleAlliance=0` so A is free.
6. Start the game from Steam as usual. Tick **Modern Mouse** in
   **Options → Game Controls** for left click to select and right click to order
   (or set `ModernMouse=yes` under `[Options]` in `SUN.INI`).

**Uninstall:** put the backed-up `Game.exe` and `Language.dll` back. Steam's
*Verify integrity of game files* also restores the originals, which removes the
mod; extract the zip again to reinstall.

Saves and multiplayer follow the same rules as upstream OpenTS: play only with
others running the same build. Saves made with the earlier build based on OpenTS 0.1
may not load.

## Testing and feedback

The mod is still being tested. If something breaks or feels wrong, please open an
[issue](https://github.com/alkern-projects/OpenTS-SpawnMod/issues/new/choose) and
say what you were doing, the game mode and the map. Please report problems with this
mod here, not to the OpenTS project.

## Building

Same as upstream ([docs/BUILDING.md](docs/BUILDING.md)): Visual Studio 2022 with
the C++ workload, ATL/MFC and CMake.

```powershell
git clone --recurse-submodules https://github.com/alkern-projects/OpenTS-SpawnMod
cd OpenTS-SpawnMod
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target OpenTS
```

The output is `build/bin/Release/Game.exe`.

## Credits and license

OpenTS SpawnMod is built on [OpenTS](https://github.com/OpenTS-Developers/OpenTS) by
the OpenTS contributors and is licensed under the GNU General Public License,
version 3 or later, with the additional terms in [LICENSE.md](LICENSE.md). It is
not affiliated with or endorsed by the OpenTS project or Electronic Arts. Game
assets are not included; you need your own copy of Tiberian Sun.

---

<details>
<summary><b>Upstream OpenTS README</b></summary>

<p align="center">
  <img src="https://raw.githubusercontent.com/OpenTS-Developers/.github/main/assets/opents-logo.png" alt="OpenTS" width="512">
</p>

<p align="center">
  <a href="https://github.com/OpenTS-Developers/OpenTS/releases"><img src="https://img.shields.io/github/downloads/OpenTS-Developers/OpenTS/total?label=downloads" alt="Downloads"></a>
  <a href="https://github.com/OpenTS-Developers/OpenTS/actions/workflows/engine.yml"><img src="https://github.com/OpenTS-Developers/OpenTS/actions/workflows/engine.yml/badge.svg" alt="Engine build"></a>
  <a href="https://opents-developers.github.io/OpenTS/"><img src="https://github.com/OpenTS-Developers/OpenTS/actions/workflows/manual-pages.yml/badge.svg" alt="Manual"></a>
  <a href="https://www.patreon.com/c/ZivDero"><img src="https://img.shields.io/badge/Patreon-ZivDero-F96854?logo=patreon&logoColor=white" alt="Patreon"></a>
</p>

# OpenTS

OpenTS is a community-led, open-source reconstruction of *Command & Conquer:
Tiberian Sun*. Instead of patching or extending the retail executable, it
rebuilds the engine as a standalone program.

OpenTS gives equal weight to two goals: maintaining a playable engine and
providing a capable platform for modding and engine development. Work on one
goal should not come at the expense of the other.

OpenTS is:

- an independent, community-led source reconstruction targeting Tiberian Sun
  2.03 Firestorm;
- a playable engine based on Electronic Arts' GPL-released source for related
  Command & Conquer games and Tiberian Sun-specific reverse engineering; and
- the active base for maintenance, documentation, modernization, bug fixes,
  and new modding capabilities.

OpenTS is not:

- a remaster or remake;
- an official Electronic Arts source release; or
- a distribution of the original game assets.

OpenTS is an independent community project and is not affiliated with or
endorsed by Electronic Arts.

## Community

- Discord: <https://opents.net/discord>
- Bug reports and proposals:
  [GitHub issues](https://github.com/OpenTS-Developers/OpenTS/issues)

## Downloads

- **Releases** are the recommended builds. Every release on the
  [releases page](https://github.com/OpenTS-Developers/OpenTS/releases) carries
  a zip per platform, `OpenTS-<version>-Win32.zip` and
  `OpenTS-<version>-x64.zip`, each containing `Game.exe`, `Language.dll`, and
  `Game.pdb`. The 32-bit build runs on both 32-bit and 64-bit Windows and has
  the longer runtime history; the 64-bit build runs on 64-bit Windows only.
- **Nightly builds** are development snapshots from the
  [Engine nightly](https://github.com/OpenTS-Developers/OpenTS/actions/workflows/engine-nightly.yml)
  workflow. Download the latest one without a GitHub account through
  [nightly.link](https://nightly.link/OpenTS-Developers/OpenTS/workflows/engine-nightly/main).
  Nightlies contain the latest merged changes without release validation and
  expire after 90 days.

## Installing

1. Install Tiberian Sun from Command & Conquer The Ultimate Collection on
   Steam or the EA App.
2. Extract the release zip into the Tiberian Sun game directory.
3. Run `Game.exe`.

OpenTS supports Windows 10 version 1903 (build 18362) and newer. Earlier
Windows versions are untested and unsupported. Wine may work, but there is no
supported native Linux build. The processor must support SSE4.2; see
[Supported target](docs/BUILDING.md#supported-target).

Keep a saved game with the platform that wrote it, and play a network game with
peers on the same platform. The 32-bit and 64-bit builds write saves and
network packets at their own pointer widths, and neither checks which platform
produced what it is reading, so a mismatch surfaces as a failed load or a
desync.

OpenTS supplies the engine, not the game data: the installation above
provides the original assets. There is no installer, and no extra runtime
library or launch argument is required.

## Documentation

The [OpenTS manual](https://opents-developers.github.io/OpenTS/) documents
setup, runtime behavior, INI configuration, mapping, and source-level
internals.

## State and plans

Release 0.1.0 runs the full Tiberian Sun 2.03 Firestorm game. The GDI, Nod,
and Firestorm campaigns, skirmish, and save/load have received full
play-through testing. LAN multiplayer has had more limited testing. No
user-visible regression from the original game is currently known. The
renderer uses
[bgfx](https://github.com/bkaradzic/bgfx) and supports modern resolutions
through 4K, including ultrawide.

The first of the project's three development milestones is the current focus:

1. CnCNet and CnCNet client support, including porting the parts of
   [ts-patches](https://github.com/CnCNet/ts-patches) this requires.
2. Feature parity with
   [Vinifera](https://github.com/Vinifera-Developers/Vinifera) and the rest
   of ts-patches.
3. Extending Tiberian Sun with new features, striving toward feature parity
   with Red Alert 2 and Yuri's Revenge, and growing engine capabilities that
   match or exceed the popular Yuri's Revenge engine extensions.

Alongside these goals, the engine is modernized incrementally toward an
entity-component architecture, and new development is shaped so that
migration stays possible. [Project direction](docs/DIRECTION.md) explains the
reasoning.

## Building

OpenTS builds for 32-bit and 64-bit Windows with Visual Studio 2022 and CMake.
[Building OpenTS](docs/BUILDING.md) documents the exact requirements,
commands, and outputs.

## Contributing

Bug reports, proposals, documentation improvements, and focused pull requests
are welcome. Review capacity is limited, so discuss non-trivial work with the
maintainers before implementing it. [CONTRIBUTING.md](CONTRIBUTING.md)
explains the current priorities and review policy; source conventions are in
[Style](docs/STYLE.md).

## Origins

OpenTS continues the community reconstruction preserved in the
[TibSun archive](https://github.com/OpenTS-Developers/TibSun), built from
Electronic Arts' published source for related Command & Conquer games and
completed through reverse engineering against the original executable.
[History](docs/HISTORY.md) records the reconstruction's lineage and methods.

## License and acknowledgements

OpenTS is licensed under the GNU General Public License, version 3 or later.
Material derived from Electronic Arts source remains subject to the additional
GPL Section 7 terms in [LICENSE.md](LICENSE.md).
[Third-party notices](THIRD_PARTY_NOTICES.md) identify bundled dependencies
and their licenses.

[ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) thanks the people, projects, and
communities whose work made OpenTS possible.

</details>

## Support

If you enjoy this fork, you can support my work on Ko-fi:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/alkern)
