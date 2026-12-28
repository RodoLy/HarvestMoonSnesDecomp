# HarvestMoonSnesDecomp — Harvest Moon (SNES) rewritten in C

**English** · [Español](README.es.md)

<!-- progress -->
![Rewritten in C: 100.00%](https://img.shields.io/badge/rewritten%20in%20C-100.00%25-2f855a)

**100.00%** of the game's code rewritten in C and verified: 45176 of 45176 instructions, 778 of 778 routines (100.0%).
Computed with `python3 tools/progress.py --decomp ../HM-Decomp` over the HM-Decomp disassembly.
<!-- /progress -->
![platform: Windows / macOS / Linux / Android](https://img.shields.io/badge/platform-Windows%20x64%20%7C%20Windows%20ARM64%20%7C%20macOS%20%7C%20Linux%20%7C%20Android-blue)
![ROM: not included](https://img.shields.io/badge/ROM-not%20included-red)

[![Get it on RecompLauncher](https://recomplauncher.com/assets/press/launcher/badge-dark.svg)](https://recomplauncher.com)

The whole game rewritten, routine by routine, as C a person can read and
change, and **playable on that C alone**. Every routine was checked against
the original byte for byte (the whole memory, the CPU registers and the DMA
registers must come out identical). Strictly speaking it is a C
*reimplementation*: the game was written in 65816 assembly, so there was no
original C to recover. It builds on the community disassembly
[HM-Decomp](https://github.com/ElisaS-Codes/HM-Decomp) (ElisaS-Codes and
DasK) and comes from
[HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp),
the earlier recompilation of the game, now archived: this project took its
place.

## Play it

> [!IMPORTANT]
> **You need your own, legally obtained copy of Harvest Moon (USA or Europe) or Bokujou Monogatari (Japan).** No
> ROM and nothing taken from it is included: the first time, the program
> asks for your copy, checks it and remembers it (**Change ROM**, in its
> menu, plays another one). Please don't ask for ROMs.

**[⬇ Download v1.7.1](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/tag/v1.7.1)** (all versions: [Releases](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases)) · What's new: [CHANGELOG.md](CHANGELOG.md)

| | Download | Or build it yourself |
|---|---|---|
| **Windows** 10/11 | [**HarvestMoon-1.7.1-Windows.zip**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.1/HarvestMoon-1.7.1-Windows.zip): unzip, open `HarvestMoonNative.exe` | `build.bat` |
| **Mac** (macOS 11+) | [**HarvestMoon-1.7.1-Mac.zip**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.1/HarvestMoon-1.7.1-Mac.zip): unzip, double-click `Harvest Moon.command` | `build_mac.command` |
| **Android** 8+ | [**HarvestMoon-1.7.1-Android.apk**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.1/HarvestMoon-1.7.1-Android.apk): open it on the device to install it | `build_android.bat` (on Windows) |
| **Linux** (x86_64) | [**HarvestMoon-1.7.1-Linux.tar.gz**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.1/HarvestMoon-1.7.1-Linux.tar.gz): unpack, run `./HarvestMoonNative` | [see below](#building-and-checking) |

**Or from [RecompLauncher](https://recomplauncher.com)** (Windows, Mac,
Linux): it installs the game, asks for your ROM once (USA, Europe or Japan),
checks it and starts the game straight away. Every option is on the game's
page too: video, language, the improvements (male suitors, the Goddess, the
pause menu and its crop bag...), the cheats and the mods (all of the mods
folder, or none). It keeps your diaries and save states in the game's own
`saves` folder, so it can back them up (the first time, the ones next to your
ROM are copied there). The file that tells it how is
[`recomplauncher.json`](recomplauncher.json), in every download. By hand,
the same start is `HarvestMoonNative --no-launcher --game "path/to/rom.sfc"`
(add `--saves "folder"` to keep the diaries there).
With only a controller: **L3** (or Guide) opens the game's own menu, the
line at its bottom names your pad's buttons for choosing and going back.

> [!NOTE]
> **The first time, your computer or phone will warn you: that is
> expected.** The programs are not signed with a paid certificate and the
> APK is not from the Play Store. Windows: **More info → Run anyway**. Mac:
> right-click → **Open**. Android: allow installing apps from your browser
> or file manager. The downloads are built by GitHub from this public
> source (the **Actions** tab) and each release lists their SHA-256.

**New versions**: the launcher says when there is one, and *Update*
downloads it, puts it in place and opens it again (on Android, through
Android's installer). Your diaries, save states, mods and options stay.

**On Android** the controls are drawn on the screen in the look of the
game's menus (they hide when you use a gamepad or the device's buttons).
On a two-screen device like the **AYN Thor**, the pause menu stays live on
the lower screen, used by touch (launch the app on the top screen).

| Touch controls | The AYN Thor's two screens |
|---|---|
| ![Touch controls](docs/screenshots/android_touch.png) | ![Two screens](docs/screenshots/android_two_screens.png) |

## What it brings

**Everything starts off**, so the game is exactly the console's: turn on
what you like in the launcher.

### A launcher in the look of the game

The program's first screen, drawn at the SNES's resolution with the game's
wooden frames; in the game it opens with **Esc** (or L3 / Guide), with the
game paused. In English, Spanish and Italian.

- **Options**: full screen, window size, sharp or exact pixels, vsync,
  widescreen, camera zoom (and one of its own indoors or in each place), dialogue size,
  sprites without flicker, volume, fast-forward speed, language.
- **Controls**: **gamepads are mapped automatically** (Xbox, PlayStation,
  Switch Pro, 8BitDo… USB or Bluetooth): plug one in and play. Every
  button and key can still be changed.
- **Save states**: 10 slots (F1–F10 load, Shift+F1–F10 save).
- **What each version brought**, from the first one: in Options > General,
  and by itself after an update.

| Launcher | Options | Controls | Gamepad |
|---|---|---|---|
| ![Launcher](docs/screenshots/launcher.png) | ![Options](docs/screenshots/options.png) | ![Controls](docs/screenshots/controls.png) | ![Gamepad](docs/screenshots/gamepad.png) |

### Widescreen

More of the map at the sides instead of black bars, in the shape you choose
in Options: your screen's own, 16:10, 16:9 or **ultrawide** (21:9 as in
3440×1440 and 5120×2160, and 32:9), the start screens included. The view
stops at the map's edges, and small rooms keep their size, in the middle.

| Original (4:3) | Widescreen |
|---|---|
| ![4:3](docs/screenshots/widescreen_off.png) | ![16:9](docs/screenshots/widescreen.png) |

### Camera zoom

See more of the map on every side, or see it larger, from 50% to 200%: with
the **-** and **+** keys, **Ctrl and the mouse's wheel**, or in Options. The
text boxes and the menus have their own size, so they read the same at any
zoom.

The zoom is the same everywhere, unless you give houses, shops, barns and
caves one of their own with **Indoor zoom**: the whole farm outside and a
room that fills the screen inside, for example.

With **Remember zoom per place**, each place outside keeps its own too: the
farm at 50% and the small road at 125%, say. Choose them in Options, or change
it with the same keys while you are there, and it is back every time you are,
in every season.

| 100% | 50% |
|---|---|
| ![100%](docs/screenshots/zoom_100.png) | ![50%](docs/screenshots/zoom_50.png) |

### Harvest Moon 64-style pause menu *(M or R3)*

Date, money and stamina; your tools and the tool shed; each girl's hearts;
the farm's status; and every cow and chicken with its own sprite, hearts
and today's care. All pictures are the game's own, read from your ROM.

| Inventory | Hearts | Farm | Animals |
|---|---|---|---|
| ![Inventory](docs/screenshots/pause_tools.png) | ![Hearts](docs/screenshots/pause_hearts.png) | ![Farm](docs/screenshots/pause_farm.png) | ![Animals](docs/screenshots/pause_animals.png) |

### New: male suitors

Five men can be courted as the girls are (an improvement, off by default):
**Eve's fan**, **a carpenter**, **Ann's father** and **the two shipping
workers**. Each has his own favourite gifts, lines in the game's text box,
hearts in the pause menu, a **heart event** at five hearts, a dance at the
Flower and Harvest festivals and his own line on the Star Night. At ten
hearts the Blue Feather brings **the wedding** (the game's own scene);
married, he lives the wife's day in the house and on the farm, and with
"Your wife helps" he does her chores. Children come by **adoption**: two
Harvest Sprites bring the baby to the crib. He is in **the ending** too.
Everything is kept in the diary ([details](CHANGELOG.md),
[the plan](docs/suitors/PLAN.md)).

| The wedding | At home |
|---|---|
| ![The wedding](docs/screenshots/suitors_wedding.png) | ![At home](docs/screenshots/suitors_home.png) |

### New: the Goddess of Spring

Offerings at her pond on the mountain raise her hearts (an improvement, off
by default). At ten hearts, a **Golden Feather** shown at her pond calls her
out of the water; a week later **the wedding** plays in front of the church,
with the seven Harvest Sprites as guests. Married, she floats through the
wife's day, blesses the field at midday, talks to you, can have
**children** and walks with you in **the ending**. Her face and hearts are
in the pause menu ([details](CHANGELOG.md)).

| Her hearts | The wedding | At home | Talking | A child | The ending |
|---|---|---|---|---|---|
| ![Hearts](docs/screenshots/goddess_hearts.png) | ![Wedding](docs/screenshots/goddess_wedding.png) | ![Home](docs/screenshots/goddess_home.png) | ![Talking](docs/screenshots/goddess_talk.png) | ![Child](docs/screenshots/goddess_child.png) | ![Ending](docs/screenshots/goddess_ending.png) |

### More improvements

- **Crop bag** (with the pause menu): Q keeps what you carry, fodder from
  the silo too: 9 places of up to 10 of a kind, and takes out of the place
  you mark in the pause menu; held at the shipping box, it ships that
  place, all of it.
- **Hand feeding**: in the barn, A with fodder in your hands facing a grown
  cow, and she eats it from your hand (fed for the day, her trough empty).
- **Your wife helps**: married, with her ten hearts, she offers to help
  for a day, three or a week; mornings she feeds the animals and waters
  (half of the work at most, each plant as long as you would).
- **Her old clothes some days**: one day in two she wears the clothes from
  before the wedding.
- **Walk through crops** (they sway as you pass) and **one seed at a time**.
- **Mouse controls**: click to use a tool, walk or talk.
- **Endless game**, **fast text**, **longer days**, **fast forward** (Tab)
  and **cheats**.

| Crop bag | Your wife offers to help | Her old clothes |
|---|---|---|
| ![Crop bag](docs/screenshots/crop_bag.png) | ![Your wife helps](docs/screenshots/wife_help.png) | ![Her old clothes](docs/screenshots/wife_clothes.png) |

| Improvements | Cheats |
|---|---|
| ![Improvements](docs/screenshots/improvements.png) | ![Cheats](docs/screenshots/cheats.png) |

### Mods from the community

New pictures, text, maps or music as IPS / BPS patches, in a folder inside
`mods/`; the launcher's **Mods** page turns each one on or off. Your ROM
file is never changed. How to make one: [docs/MODS.md](docs/MODS.md).

**New: mods that change the game's code work too**, such as *Intuitive
Ranch Master*: the routines a mod changes run from the patched ROM in a
built-in 65816 interpreter, the rest stays C. Only with the USA ROM and a
mod turned on;
without one the game is the C as always. The improvements keep working
with it: those inside the routines a mod changes (the crop bag, walking
through crops, one seed at a time) are **adapted only to Intuitive Ranch
Master 2.6.1**. The Mods page says, for each mod, whether it changes only
data or the code, which improvements work with it, and when two mods turned
on change the same bytes (the last one turned on wins there). A **ROM
column** shows which version each mod is for (USA, EUR, JPN; `ROM =` in its
`mod.ini`, USA if it says nothing): one that is not for the ROM being
played is greyed out and not applied.

| The Mods page | A code mod |
|---|---|
| ![The Mods page](docs/screenshots/mods.png) | ![A code mod](docs/screenshots/mods_code.png) |

### Achievements

Started from [RecompLauncher](https://recomplauncher.com), the game earns
[Recomp Achievements](https://recomplauncher.com/achievements): the launcher
shows each one as it unlocks and keeps your points and your place on the
leaderboards. The achievements are rules on the game's memory, written on
recomplauncher.com, so new ones arrive without an update. The cheats
(money, stamina, frozen clock, full stock and bags, chosen weather) and
loading a save state make the session's unlocks *Casual* instead of
*Ranked*; the improvements, the mods and fast forward do not. Started on
its own, the game does the same as always.

### Keys

| Key | SNES / action |
|---|---|
| Arrows · X Z S A · C V | D-pad · A B X Y · L R |
| Enter · Right Shift | Start · Select |
| Esc · M · Tab (held) | Launcher · pause menu · fast forward |
| F1…F10 · Shift+F1…F10 · F11 | Load · save a state · full screen |

## The code

All 778 routines of the game are in `src/`, one file per system (the
weather, the farm, the animals, the events, the menus…), with readable
names: `src/hm_vars.h` names once every variable the files share, with a
note on what it is for, and `src/hm_regs.h` the console's registers.
**[GUIDE.md](GUIDE.md)** explains how the game works inside, for someone
new to it, with everything found along the way (the weather's odds, the
original game's bugs…). Spanish: [GUIDE.es.md](GUIDE.es.md).

- `src/` — the routines, and the checker that compares them with the
  original (`hm_decomp.c`).
- `native/` — the playable build: the window, sound and pads (`main.c`),
  the launcher, the improvements, and the console's picture and sound chips
  (`native/chips/`, from snesrecomp, unmodified).
- `tools/`, `scripts/` — the checks and their playthroughs.
- `DECOMPILATION.md` (the method) and `STATUS.md` (notes), in Spanish.

### Building and checking

```
cmake -S native -B build/native && cmake --build build/native
build/native/HarvestMoonNative /path/to/your/rom.sfc
```

For Windows from Linux add `-DCMAKE_TOOLCHAIN_FILE=native/mingw-w64.cmake`.
To check the routines against the original, with
[HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp)
and HM-Decomp next to this folder:

```
tools/build.sh --rom /path/to/your/rom.sfc
HM_ROM=/path/to/your/rom.sfc tools/check.sh 2000 10
```

## Why it exists

Harvest Moon is one of my favourite games. After the recompilation I
wanted to go further: understand the game routine by routine, and have it
play on that code alone.

**This project was made with the help of AI.** I directed it and
supervised every step: what to do, how it should behave, testing it on my
own PC and deciding what stays. If you don't like that it was made with
AI's help, that's fine: just don't use it.

## Legal notice

This repository and its releases **contain no ROM and nothing generated
from one** (no code, graphics, text or music of the game): the programs read
your copy when they start. You need your own legal copy of *Harvest Moon
(USA)*, SHA-256
`73a3aa87ddd5ce5df5ba51292316f42b6e128280179b0a1b11b4dcddc17d4163`, of
*Harvest Moon (Europe)*, SHA-256
`8132c05907286564bff12906df6f30c2dc6166c7e3f2a6dcafadef8aa29106df`, or of
*Bokujou Monogatari (Japan)*, SHA-256
`c6f59a195737ff5c5eaa15a9f38e8ec38dcb9f6b62a649a93ac4e0d14ba90392`
(see [docs/versiones/MAP.md](docs/versiones/MAP.md)).

## License

[PolyForm Noncommercial 1.0.0](LICENSE), the same as HarvestMoonSNESRecomp:
free for non-commercial use. It covers this repository's code only, not the
game or its data.

## Credits

- [HM-Decomp](https://github.com/ElisaS-Codes/HM-Decomp) by ElisaS-Codes and
  DasK: the disassembly, the names and the RAM map.
- [snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp)
  (RetroPortingToolKit / Matthew Stanley): the recompiler the checker runs
  on, and the picture and sound chips (`native/chips/`, with their licenses).
- [HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp):
  the improvements, the pause menu and the RAM map `hm_ram.h`.
- [SDL3](https://libsdl.org): window, sound and gamepads.
- [Recomp Achievements](https://github.com/elripalda/RecompAchievements)
  (RecompLauncher, with rcheevos and cJSON, MIT): the achievements
  (`third_party/rl_achievements/`, with its license).
- [Pixelify Sans](https://github.com/eifetx/Pixelify-Sans) and
  [Tiny5](https://github.com/Gissio/font_tiny5) (SIL OFL): the menus' type.
  The icons and the launcher's farm are drawn for this project.
- **Harvest Moon** © 1996 Pack-In-Video / AMCCUS, © 1997 Natsume. All
  names, characters and graphics belong to their owners; this is a
  non-profit fan project, not affiliated with or endorsed by them.
