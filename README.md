<p align="center"><img src="site/favicon.svg" width="80" alt="Hello World"></p>
<h1 align="center">Hello World</h1>
<p align="center"><strong>Open firmware for the full-size SNOWSKY (FiiO) ECHO.</strong><br>480 × 222 · Material 3 shell · firmware 3.0.0</p>
<p align="center">
  <img src="https://img.shields.io/badge/firmware-GPL--3.0--or--later-blue" alt="Firmware: GPL-3.0-or-later">
  <img src="https://img.shields.io/badge/image-HELLOWORLD.IMG-65d6b4" alt="Image: HELLOWORLD.IMG">
  <img src="https://img.shields.io/badge/languages-7-7c6af7" alt="7 built-in languages">
  <img src="https://img.shields.io/badge/author-he0llo-65d6b4" alt="Author: he0llo">
</p>

Hello World is a complete restyle and rebuild of the open ECHO firmware. The same portable C11
application runs on the player and in an SDL simulator; an ARM emulator runs the built image. The
shell, the themes, the boot animation and the identity are new — the low-level playback, library,
USB and power code stays close to its Podium/EchoPod ancestry.

| Home | Now Playing |
|---|---|
| ![Home](site/assets/screens/home.png) | ![Now Playing](site/assets/screens/now-playing.png) |
| **Music / More / Settings sidebar** | **Cover, seek, and lyrics** |

*(Simulator captures, sample library.)*

## What you can do

- **Sidebar with three entries** — Music, More, Settings. Everything else (Audiobooks, Podcasts, Up
  Next, Mixtapes, Listening, USB Mode, Clock) lives under **More**.
- **Material 3 interface** — five official themes generated from tonal roles, a shared shape and
  motion language, animated chip switching, and slide in/out transitions at both menu levels.
- **Seven languages** — English, German, Spanish, French, Japanese, Portuguese and Chinese, with
  Chinese as the default. The language picker lists all seven as selectable.
- **Volume where you expect it** — a dedicated volume screen (from Quick Settings or Settings) with a
  number and a level bar: tap or hold the volume keys to step one level at a time. Quick Settings
  carries the same entry.
- **Keys that match the screen** — in Now Playing: volume keys tap = seek, volume keys hold = previous
  / next track, Play = pause, Menu = Quick Settings, Menu hold = lyrics.
- **Lyrics** — LRC parsing with UTF-8 text; wide CJK coverage comes from an optional
  `extra.font` (see below), so lyrics no longer fall back to boxes.
- **Everything the player already did** — Cover Flow, editable Up Next, mixtapes, graphic and
  parametric EQ, ReplayGain, clipping prevention, headphone profiles, podcasts and audiobooks with
  position memory, USB mass storage and USB DAC, Bluetooth output.
- **About names the author** — Settings → About shows the firmware version and **he0llo**.

## The image

| File | What it is |
|---|---|
| `HELLOWORLD.IMG` | Release image, 5,242,884 bytes, container CRC `7f1a5b07` |
| `HELLOWORLD-3.0.0-transition-gnarlyr.img` | Same firmware, old brand `GNARLYR` — for a player still running the previous build |
| `…-transition-frshbs / -dblsharp / -vanta.img` | Same, for the other former identifiers |

The updater only accepts an image whose brand matches the running firmware's own identifier, so a
player that still runs an older build needs the transition image first. Both kinds are verified with
`updater_check` before release.

## Install

1. Copy the image to the drive the player exposes over USB, at its top level.
2. Eject safely, then let the update run (the updater installs on a trial slot and falls back if the
   new image does not start).
3. The data folder becomes `.helloworld`. Settings from an older brand are not carried over, so
   expect a fresh configuration on the first boot under the new identity.

CJK lyrics need one more file: build or obtain `extra.font` and place it at
`.helloworld/fonts/extra.font` on the player's internal storage. Without it the interface still works
— only glyphs outside the bundled font subsets (lyrics, some language packs) show as boxes.

Do not use a derived ELF, a Ghidra database, or a stock analysis artifact in place of an image. Only
`HELLOWORLD*.IMG` files built by `firmware/tools/make_image.py` are installable.

## Build

Requirements: CMake 3.24+, Python 3.14, and for the device presets the Arm GNU Toolchain
(`arm-none-eabi-gcc`) on `PATH`. The simulator additionally needs SDL2 development files.

```sh
python3.14 -m venv .venv
. .venv/bin/activate
python -m pip install -r firmware/tools/requirements.txt

cmake -S firmware --preset release -DPython3_EXECUTABLE="$VIRTUAL_ENV/bin/python"
cmake --build firmware/build/release --parallel 4
```

The result is `firmware/build/release/HELLOWORLD.IMG`. Use the `device` preset for a build with the
developer rows in Settings → About. `cmake --build … --target echo_size_report` prints the full code
and RAM breakdown; every image build prints the region table and saves it to `size-summary.txt`.

Checks that do not need hardware:

```sh
ctest --test-dir firmware/build/dev --output-on-failure   # host tests, including the UI suites
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests
```

## Key map

| Key | Now Playing | Menus |
|---|---|---|
| Volume + / − | tap: seek ±, hold: next / previous track | move selection |
| Play | play / pause | open the selected row |
| Menu | tap: Quick Settings, hold: Lyrics | — |
| Back | leave the screen | one level up |
| Menu hold (every screen) | — | the action chosen in Settings → Buttons |

## Repository map

| Path | Purpose |
|---|---|
| `firmware/` | Portable C11 firmware: `src/`, `platform/` (device board, drivers, SDL simulator, emulator seams), `tests/`, `tools/`, `assets/`, `docs/` |
| `site/` | Static website (HTML/CSS/JS) and product screenshots |
| `tools/` | Build wrapper, USB and release helpers, stock-image analysis |
| `tests/` | Host-side checks for the root tools and the website |
| `docs/` | Development workflow, device protocols, downloads, references |
| `ghidra/` | Stock-firmware analysis scripts |

Build trees, generated images, analysis output and working notes are deliberately not in the
repository; they belong on a scratch volume, never in Git.

## Status

Verified on the build host for this release: the UI syntax gate over every screen file, the release
link, the image container CRC and the updater's acceptance of the image (`UPDATE_VALID`), plus the
host UI suites that run there (status bar, menu, brand mark, Home art).

Not verified yet, and required before calling the firmware finished:

- on-player power cycles, playback on both outputs, settings kept across restarts, charging and file
  transfers (see `firmware/docs/known-issues.md`);
- the release code window: resident code is **156,860 of 157,292 bytes (432 free)** against a 4,096
  byte floor, so the next sizeable feature needs a matching cut elsewhere;
- the app-level test suites, which need the simulator build and the emulator on a POSIX host.

## License and credits

Firmware is **GPL-3.0-or-later**; see `firmware/LICENSE`, `firmware/CREDITS.md` and
`firmware/UPSTREAM.md` for authorship, provenance and bundled third-party licenses.

Hello World builds on [Podium](https://podium-echo.online) and, through it,
[EchoPod](https://github.com/BasilSkyWalk/echopod). SNOWSKY, FiiO and ECHO belong to their respective
owners; this is an independent project with no affiliation.

## 中文简述

- **这是什么**：给全尺寸 SNOWSKY（FiiO）ECHO 播放器（480×222）重写的开源固件，Material 3 界面，
  侧边栏为「音乐 / 更多 / 设置」，五种官方配色主题，界面与开机动画都换成了绿圆+H 的新品牌。
- **镜像**：`HELLOWORLD.IMG`
- **中文**：内置中文语言包且为默认语言；歌词里的生僻字需要把 `extra.font` 放到
  内部存储 `.helloworld/fonts/extra.font`。
- **音量**：快捷设置或设置里的「音量」进入独立界面，上下键点按/长按每次一级；正在播放界面
  长按上下键切换上/下一曲。
- **构建**：`cmake -S firmware --preset release` 然后 `cmake --build firmware/build/release`。
- **尚未验证**：真机上的开关机、双输出播放、断电记忆与充电/传输；另外 release 代码窗口只剩
  432 字节，低于 4,096 字节的底线，需要后续删减代码补齐。
