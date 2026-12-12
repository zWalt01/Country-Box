# Installing Country-Box

**[Español](README.es.md)** is the Spanish overview; this page is English only.

Country-Box does not include any game: you need your own copy, **already extracted** into `exefs/` and `romfs/`.
It does not extract, decrypt or dump anything. See [../LEGAL.md](../LEGAL.md).

## With the launcher (recommended)

**Linux and Steam Deck**

1. Download the AppImage from [Releases](https://github.com/zWalt01/Country-Box/releases) and make it executable
   (`chmod +x Country-Box-*.AppImage`). If you prefer not to use AppImages, download the `.tar.gz`, extract it and run
   `./Country-Box/country-box`.
2. Open it, choose **Add your copy**, and point it at the folder that holds `exefs/` and `romfs/`.
3. Press **PREPARE**. The first time it sets up its own Python modules (about 40 MB download), converts the game's
   code, compiles it and prepares the shaders. If a system tool is missing and the bundled build kit can't stand in for
   it, it shows the exact command for your distribution.
4. Press **PLAY**.

**Windows** (🧪 experimental)

1. Download `Country-Box-<version>-Windows-x86_64.zip` from
   [Releases](https://github.com/zWalt01/Country-Box/releases) and extract it anywhere.
2. Run `country-box-launcher.exe`, then **Add your copy**, **PREPARE** and **PLAY** as above. The compiler, Python and
   the libraries are in the ZIP. The first Prepare downloads Cisco's OpenH264 codec (see the
   [README](../README.md#install)).
3. To update, extract the new ZIP over the folder; `Country-Box-data` is not touched.

**Where your data goes:** builds, saves, settings and logs are kept in `Country-Box-data`, next to the AppImage or the
extracted `Country-Box` folder on Linux, and inside the extracted folder on Windows. If that place can't be used on
Linux, the launcher falls back to `~/.local/share/country-box` and says why.

With an AI agent: give it [AGENT-INSTALL.md](../AGENT-INSTALL.md) — it drives the launcher's command line
(`--status`, `--add`, `--prepare`, `--play`), which answers in JSON.

## Start a game directly (Steam, shortcuts)

Once a game is prepared, Country-Box can start it without opening the launcher:

```sh
./Country-Box-*.AppImage --returns    # Donkey Kong Country Returns HD
./Country-Box-*.AppImage --freeze     # Donkey Kong Country: Tropical Freeze
```

(`--play returns` and `--play freeze` do the same.) **In Steam:** *Add a Non-Steam Game* → pick the AppImage, then in
its *Properties* → *Launch Options* write `--returns` or `--freeze`. Add it twice to have one entry per game. If the
game can't start yet (not prepared, or the copy's drive isn't connected), a window says why; open the launcher to fix
it.

## Requirements

**Game copy** — Nintendo Switch version 1.0.0, no update applied, or Tropical Freeze 1.0.2 (the game with its update v131072 applied) and Returns HD 1.1.0 (with its update v65536 applied):

| Game | Title ID | Version | Files checked | Tested with |
|---|---|---|---|---|
| Donkey Kong Country Returns HD | `01009D901BC56000` | 1.0.0; 1.1.0 | 368; 367 | US release |
| Donkey Kong Country: Tropical Freeze | `0100C1F0051B6000` | 1.0.0; 1.0.2 | 88 | US release |

Other regions usually ship the same files on Switch (not verified). The launcher checks every file by size and SHA-256
and says plainly if one is missing, damaged, or from another version (usually an update applied on top).

**Computer** — x86-64 with Linux or Windows:

- CPU with AVX2 (Intel Haswell / AMD Zen or newer) and a Vulkan GPU.
- Disk: about 4.2 GB for Returns HD and 1.6 GB for Tropical Freeze, plus your copy.
- Linux: `clang`, `lld`, `ninja`, `pkg-config`, `python3` (with `venv`), and the development packages of SDL3, Vulkan,
  Opus, libvpx and zlib. The AppImage and tarball carry a build kit for PCs without a compiler.
- Windows (experimental): nothing to install.
- Internet once, on the first Prepare.

## Manual build (developers, Linux)

Without the launcher, from a clone of this repository. Building the shader translator needs the .NET 10 SDK.


```sh
git clone <this repository> && cd country-box/core
python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt

# 1. Generate C from your extracted copy (output stays OUTSIDE the repository)
.venv/bin/python recomp/gen.py --exefs /path/to/exefs --out ../gen/dkcrhd --jobs 16

# 2. Build the shader translator (Ryujinx-derived, MIT; writes mp4_xlate)
.venv/bin/python tools/build_xlate.py

# 3. Compile the game + runtime into <out>/country-box
.venv/bin/python tools/build_linux.py --gen ../gen/dkcrhd \
    --exefs /path/to/exefs --romfs /path/to/romfs --out ../build/dkcrhd --jobs 14
```

## Running

Run `./country-box` from the build folder, with `exefs/` and `romfs/` next to the binary (or pass
`--exefs` / `--romfs`). The first start prepares the shaders (a blocking "Preparing shaders" screen),
and then the game boots. See [KNOWN-ISSUES.md](KNOWN-ISSUES.md) for when that repeats.

## Steam Deck

You can use the AppImage on the Deck itself (Desktop Mode): it carries the build tools and uses them only while a game
is being prepared.

You can also prepare the game on a Linux PC and use **Import a build** (`--import-build GAME PATH`, a folder or `.tar`)
on the Deck. For a manual build, this makes a portable folder (binary, translator, lists, checks):

```sh
core/tools/deck_bundle.sh <build> <gen> <bundle>
```

Put your `exefs/` and `romfs/` next to it on the Deck. The script does not put anything from your game into the bundle.

## Settings

Settings are shared by the in-game overlay menu (F1) and the command line (`--settings-dump` /
`--settings-set`), stored in a single `mp4.ini`. Per-machine defaults: the Deck gets borderless
1280×800 with 720p render and FSR 1. The refresh setting offers 60 Hz only; see [TESTING.md](TESTING.md) for why.

Options you turn on by hand (in Steam: `NAME=1 %command%` in the launch options):

| Setting | What it does |
|---|---|
| `MP4_COOP=1` (or `coop = 1` in `mp4.ini`) | local two-player co-op (experimental) |
| `CB_DKCTF_120=1` | native 120 Hz in Tropical Freeze 1.0.0 (experimental, needs a 120 Hz display) |
| `CB_WATCHDOG=0` | turns off the freeze report in the log |
| `MP4_NVIDIA_WAYLAND=1` | keeps native Wayland on NVIDIA (XWayland is used otherwise) |

## Hardware

See [HARDWARE.md](HARDWARE.md).

## How long does the first build take? (measured 2026-11-12)

On an AMD Ryzen 7 5700X3D (8 cores / 16 threads) with all cores in use:

| Game | First build | After an update |
|---|---|---|
| Donkey Kong Country Returns HD | **9 min 21 s** (code conversion 1 min 46 s, compile ~7 min 25 s, shaders 2 s) | seconds: only what changed is rebuilt |
| Donkey Kong Country: Tropical Freeze | **2 min 31 s** | **10 s** with one runtime file changed (measured) |

A machine with fewer cores takes longer roughly in proportion. Prepare times on the Steam Deck and on Windows have not
been measured.
