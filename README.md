<div align="center">

# Country-Box

**Native Linux, Steam Deck and Windows ports of *Donkey Kong Country Returns HD* and *Donkey Kong Country: Tropical Freeze*,
built on your machine from your own copy.**

[Español](docs/README.es.md) · [Install guide](docs/INSTALL.md) · [Install with an AI agent](AGENT-INSTALL.md) ·
[Known issues](docs/KNOWN-ISSUES.md) · [About](ABOUT.md) · [Changelog](CHANGELOG.md)


![The Country-Box launcher](docs/images/launcher.webp)

*The launcher — its art is our own, drawn in code. Out of respect for the games' owners, this repository shows no
screenshots or video of the games themselves.*

</div>

I wanted to play these two games natively on my Steam Deck — simple to set up, and smooth once running — and I
couldn't find a recompilation of either. So I made one. The game's code is converted to C and compiled into a native
program for Linux or Windows on your own computer.

> **Country-Box includes nothing from the games.** You bring your own copy; the launcher checks it, builds the game
> and runs it. Nothing here extracts or decrypts anything, and this project never says where to obtain a game.

## Requirements

**Your own copy of the game** — Nintendo Switch, extracted into a folder with `exefs/` and `romfs/`:

| Game | Version | Region tested | Title ID |
|---|---|---|---|
| Donkey Kong Country Returns HD | 1.0.0; 1.1.0 | US | `01009D901BC56000` |
| Donkey Kong Country: Tropical Freeze | 1.0.0; 1.0.2 | US | `0100C1F0051B6000` |

Other regions usually ship the same files on Switch; the launcher checks your copy and tells you if it matches.

**A computer to build it on:**

- **x86-64** with a CPU that has AVX2 (Intel Haswell / AMD Zen or newer) and a Vulkan GPU, running **Linux** or
  **Windows**.
- **Linux:** the AppImage carries a build kit for PCs without a compiler. If something is still missing, the launcher
  tells you the exact command for your distribution.
- **Windows** (🧪 experimental: tested under Wine and by a few players on Windows): nothing to install; the compiler
  (llvm-mingw), Python and the libraries are inside the ZIP.
- **Steam Deck:** you can prepare the game on the Deck itself, or build it on a Linux PC and use **Import a build**.

Windows H.264 playback uses Cisco's OpenH264 binary. The ZIP does not include it: the first Prepare downloads
`openh264-2.6.0-win64.dll.bz2` from `ciscobinary.openh264.org`, checks the DLL's SHA-256
(`2076cb5675ec6c1a4c70e7a2a322552f547b6eeed649d6dfcd9e02a543b24691`) and keeps it in `Country-Box-data/openh264/`.
If the download fails, press Prepare again, or download the file yourself into that folder. You can turn the codec
off and on in the About tab (the games need it to start).

OpenH264 Video Codec provided by Cisco Systems, Inc. [Licence](core/tools/openh264-BINARY_LICENSE.txt).

## Install

**Linux and Steam Deck**

1. Download the AppImage from [Releases](https://github.com/zWalt01/Country-Box/releases) and make it executable.
   There is also a `.tar.gz` if you prefer not to use AppImages.
2. Open it, choose **Add your copy**, and point it at your game folder.
3. Press **PREPARE** — about 9 minutes for *Returns HD* and 2½ for *Tropical Freeze* on an 8-core PC the first time.
4. Press **PLAY**.

**Windows** (🧪 experimental)

1. Download the Windows ZIP from [Releases](https://github.com/zWalt01/Country-Box/releases) and extract it anywhere.
2. Run `country-box-launcher.exe` and follow the same steps: **Add your copy**, **PREPARE**, **PLAY**. To update Country-Box, extract the
   new ZIP over the folder.

Using an AI agent? Give it [AGENT-INSTALL.md](AGENT-INSTALL.md). Full details: [docs/INSTALL.md](docs/INSTALL.md).

## Features

**Experimental**

- **Save states:** F5 saves, F6 loads, the last 3 are kept while the game stays open.
- **Local two-player co-op** in both games: `MP4_COOP=1` (no rumble or gyro for player 2 yet).
- **Native 120 Hz in *Tropical Freeze* 1.0.0:** `CB_DKCTF_120=1`, with a 120 Hz display.
- **RomFS mods** through `MP4_ROMFS_MODS`.

**Command line**

`--returns` or `--freeze` starts a game without the launcher, handy for Steam or a shortcut
([how](docs/INSTALL.md#start-a-game-directly-steam-shortcuts)). `--skip`, `--fullscreen`, `--windowed`,
`--resolution WxH`, `--data-dir DIR` and more are listed by `--help`.

In Steam launch options, set variables like this: `MP4_COOP=1 %command%`.

## Status — version 1.0.12

| | Returns HD | Tropical Freeze |
|---|---|---|
| Playable | ✅ whole game, PC and Steam Deck | ✅ PC and Steam Deck |
| Frame rate | 60 fps in all 81 levels; 99.9 % of frames without a hitch | 60 fps on the levels measured |
| Steam Deck | 60 fps with the APU at 8–9 W | plays well |
| Shaders | 1.0.0: prepared before you play; 1.1.0: translated as they first appear (short hitches) | some still compile while a level loads — short pauses ([known issue](docs/KNOWN-ISSUES.md)) |
| 16:10 screen | 16:9 | ✅ native 16:10 |
| Save states | 🧪 experimental ([feedback wanted](docs/KNOWN-ISSUES.md)) | 🧪 experimental |

How each number was measured: [docs/TESTING.md](docs/TESTING.md).

## About

I'm Walter, a data science student who wanted to find out how hard a project like this really is. I built it by
directing AI coding agents and checking every result against real runs — the story is in [ABOUT.md](ABOUT.md).
Questions and bugs: [Issues](https://github.com/zWalt01/Country-Box/issues).

Built on the recompilation core of [Metroid Prime 4 Recomp](https://github.com/jaigner-hub/metroid-prime-4-recomp)
by Jeff Aigner and the projects behind it — full credits in [docs/CREDITS.md](docs/CREDITS.md).

## License and legal

MIT — see [LICENSE](LICENSE). *Donkey Kong Country Returns HD* and *Tropical Freeze* belong to Nintendo, Retro
Studios and Forever Entertainment; Country-Box is an independent, non-commercial project, not affiliated with them.
You need your own legally obtained copy. Full statement: [LEGAL.md](LEGAL.md).
