# Other versions of the ROM

*(Español: [MAPA.es.md](MAPA.es.md))*

The native version follows **Harvest Moon (USA)**: each routine in C does
what that ROM's does and reads its data (graphics, tables, text) at that
ROM's addresses. In another version of the cartridge the same data is partly
somewhere else. This is how each piece is found, and what plays already.

| Version | State |
|---|---|
| Harvest Moon (USA) | the reference |
| **Harvest Moon (Europe)**, PAL | **plays**: the launcher knows it and the game runs on its data |
| Bokujou Monogatari (J) (V1.0) | measured, does not play: its text system is missing (see below) |

No ROM, nor any piece of one, is in the repository: only addresses.

## How it works (`src/romver.c`)

- `hm_rom_select` looks at the loaded ROM's header checksum (`$FFDC-$FFDF`,
  the same in every good copy) and picks the version.
- `hm_rom_at(USA address)` gives the address of the same thing in the loaded
  ROM; `hm_rom_usa` the other way. With the USA ROM (or anything that is not
  ROM) both give the address back as it is.
- Per version, two tables in `src/romver_europe.inc`, made by
  `tools/rom_align.c`: from which byte on the distance changes, and by how
  much (290 and 284 entries).

Only what the C takes **from its own code** is looked up; a pointer read from
the ROM already points into the loaded ROM. Four cases:

1. **24-bit constants** (`#define TABLE 0x81A2AD`): now `HM_ROM(0x81A2AD)`
   (in `src/*.c` and `hm_vars.h`).
2. **Absolute addressing through the data bank**: each file's `db()` /
   `db_addr()` / `abs_()` helper calls `hm_rom_at` (what is not ROM goes
   through unchanged, so they still serve for writes).
3. **Pointers the C writes into the direct page** (16-bit address + bank):
   the name screen's grid (`menus.c`), the shelf lists (`maptiles.c`), the
   colour cycles (`intro.c`, `transition.c`, `coloranim.c`), the text arrow
   (`text.c`), the tile graphics (`mapedit.c`) and DMA copies (`intro.c`,
   `names.c`).
4. **Routine addresses read from the ROM** (`MAP_ROUTINES`, each map's
   routine, `maptiles.c`): the C knows a routine by its USA address, so the
   value read goes through `hm_rom_usa`.

The native code that reads the ROM by itself does the same: the pause menu
(`pause.c`: shelves, prices, the girls' and the suitors' faces), `mods.c`
(the tile changes, their graphics, the sprite table), the host text box's
font (`gamefont.c`), the wife's help (`wife.c`: her scripts and animation
tables), the suitors (`suitors.c`) and the Goddess (`goddess.c`). Besides
reading data (the sale table, colours, graphics), these two know some of the
game's scripts by their address (the carpenter, the wedding, the pond's
sparkles): the address found in an event slot goes through `hm_rom_usa`; a
script they put in a slot (the feather seller, the Goddess at home) through
`hm_rom_at`. What is named by its place in the ROM file goes through
`hm_rom_file` (`hm_decomp.h`).

## How it was checked

- **With the USA ROM nothing changes:** the four `scripts/` and the three test
  saves (with the improvements on), against unchanged `main` (with the male
  suitors and the Goddess): all 5,025 dumps (screen, WRAM, VRAM every 30
  frames) and the saved games byte-identical.
- **With the European ROM, frame by frame against USA:** the same script with
  both ROMs, a picture every 30 frames: the demo, a new game, actions,
  nights, the three test saves and nine more scenarios (the four festivals,
  the town, the crossroads, the ending, married life, a heart event): 5,185
  frames. The only differences are the European version's own content:
  - the title's graphics (its copyright lines);
  - the diary's day without "th" (the European version moves two boxes over it);
  - item `$0B` does not make sound `$19` on a miss;
  - lines the European version corrects or rewords ("anything" whole where
    the USA one breaks "a / nything", "weathercock", another line of the
    grandmother's).

  The first three were confirmed by putting the European data into a copy
  of the USA ROM, after which both match.
- **The male suitors and the Goddess** (improvements on), also frame by
  frame and with pictures while their text box is open: talking to the
  carpenter and giving him something, the wedding with him, Ann's father's
  heart event, the baby that comes when married to him, the wedding with the
  Goddess, the married Goddess (at home, on the farm and blessing the field
  with her sparkles) and the Golden Feather's seller. The same with both
  ROMs, and so is what they say and add up (texts, love, flags). Without
  these lookups the European version showed broken letters in that text box
  and a gift to the carpenter added 4 instead of 20.
- **The pause menu** (its pages, also the suitors' with their faces,
  offscreen): the same with both.

Not covered: what the scripts do not reach (most dialogues), the Goddess's
pond scene (no test save has the pond open), dancing and the Star Night with
a suitor, and the ending with one of them or with the Goddess. The European
version is PAL, but it plays here at 60 frames a second, with the USA timing.

## The tools

```
x86_64-w64-mingw32-clang -O2 -o rom_align.exe tools/rom_align.c
rom_align usa.sfc other.sfc map.txt [--trace reads.bin report.txt] [--addrs list.txt]
          [--sites places.txt report.txt] [--translate places.txt out.txt] [--c-table out.inc name]
          [--code first last [m8] [x8]]
```

- `rom_align` anchors on 12-byte sequences found once in each ROM and grows
  each match byte by byte. Each USA byte is **equal** (at the same address or
  another), **same place, other bytes**, or **no place** (something was added
  or taken out there). A short run at a distance of its own between two
  neighbours that agree is a chance match (repeated values) and takes theirs.
- `tools/rom_trace.ps1` builds a separate measuring program (it does not touch
  `HarvestMoonNative.exe`) that notes every ROM byte the game reads and every
  one the chips read by DMA, and runs it over `scripts/` and the test saves.
- `--sites` takes a per-line measurement (which source line read which byte):
  that is how the reads still missing a lookup were found.
- `--code` disassembles the USA code in a range (for example `$80:8000
  $84:FFFF`) and prints each instruction that is not the same thing in the
  other ROM (another instruction, another value, an address that does not
  point to the same thing).

Generated here: `lecturas_*.txt` (what the game reads, by bank, and the
stretches read that are not equal) and `constantes_*.txt` (the 101 ROM
addresses the code names, and where each is in the other version). The full
map of a version is what `rom_align` writes to `map.txt` (not in the
repository: 200 KB, made in under a second).

## The Japanese version

The same method covers most of the way, but it also needs its **text** (kana
encoding, font, line length, dakuten, the kana name screen), eight constants
with **no place** (mostly text: season, weekday and suffix names in
`calendar.c`, the diary lines in `video.c`, the text table at `$83:9BF6`),
the launcher to accept it (its title is in kana), and its **RAM**:
`rom_align --code` over the code banks (`$80`-`$84`) finds 1,875
instructions with another RAM address. 1,816 are variables moved down by
`$20`, nearly all between `$08D5` and `$09B6` (the map to go to, `$098B` in
the USA version, is `$096B` in the Japanese one); the rest is data read as
code. The C is consistent with the USA RAM, but the Japanese ROM's data that
names a variable (event scripts, tables) would point at another one: it
would need translating too. The European version has the same RAM as the
USA one.

An experiment (the Japanese tables added to `romver.c`) gets through the
Pack-In-Video logo, the intro and the title; on the title the logo is on the
layer the game slides for the clouds, and the diary screen comes out broken.
