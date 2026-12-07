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
| **Bokujou Monogatari (J) (V1.0)** | **plays**: the launcher knows it and the game runs on its data, its text and its RAM (see below) |

No ROM, nor any piece of one, is in the repository: only addresses.

The launcher's **Change ROM** goes from one to another, also in the game:
the game starts again with the other ROM, as after a RESET. Changing from
the USA ROM to the Japanese one, and from the Japanese to the European
one, gives the same frames and WRAM as restarting with that ROM (390
frames each).

## How it works (`src/romver.c`)

- `hm_rom_select` looks at the loaded ROM's header checksum (`$FFDC-$FFDF`,
  the same in every good copy) and picks the version.
- `hm_rom_at(USA address)` gives the address of the same thing in the loaded
  ROM; `hm_rom_usa` the other way. With the USA ROM (or anything that is not
  ROM) both give the address back as it is.
- Per version, two tables made by `tools/rom_align.c`: from which byte on
  the distance changes, and by how much (`src/romver_europe.inc`, 290 and
  284 entries; `src/romver_japan.inc`, 63 and 60).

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
   routine, `maptiles.c`; each map's colour cycles, `coloranim.c`): the C
   knows a routine by its USA address, so the value read goes through
   `hm_rom_usa`.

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
rom_align usa.sfc other.sfc map.txt [--same first-last=other]... [--trace reads.bin report.txt]
          [--addrs list.txt] [--sites places.txt report.txt] [--translate places.txt out.txt]
          [--c-table out.inc name] [--code first last [m8] [x8]]
```

- `rom_align` anchors on 12-byte sequences found once in each ROM and grows
  each match byte by byte. Each USA byte is **equal** (at the same address or
  another), **same place, other bytes**, or **no place** (something was added
  or taken out there). A short run at a distance of its own between two
  neighbours that agree is a chance match (repeated values) and takes theirs.
- `--same` gives by hand a stretch no anchor finds (USA addresses
  first-last, then where the other ROM has the first): the same thing at
  that distance, as when every entry of a table points somewhere else.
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

It plays: the launcher knows it (its own title is in kana, so it shows
"BOKUJOU MONOGATARI") and the game runs on its data, its text and its font:
the kana name screen, its dialogues, the diary and the dates. Its texts,
letters and name grid are read from the Japanese ROM like everything else.
Besides the tables it needed:

- **Two stretches no anchor finds**, given to `rom_align` by hand
  (`--same`): the texts' pointers (`$83:9BF6` in the USA ROM, `$83:9B9C` in
  the Japanese one: its table of names before them is shorter, 61 entries
  against 82, and every pointer is different) and the title menu's first
  colour cycle.
- **Its RAM.** The date's names take 20 bytes (`$08A1-$08B4`) where the USA
  ones take 52 (`$08A1-$08D4`), so what follows them, up to the copies of
  the screen registers (`$08D5-$19EA` in the USA version), sits `$20` lower.
  The C keeps the USA RAM; an address the Japanese ROM's data names (an
  event script's operand, the text's tables of numbers and names) goes
  through `hm_ram_usa` (`hm_decomp.h`) first. The European version has the
  same RAM as the USA one.
- **What its code does its own way.** Banks `$80`-`$84` compared
  instruction by instruction, with the RAM shift and the ROM addresses
  evened out: everything else is the same code. Each of these has its
  Japanese branch in the C:
  - `LoadDateNames` (`calendar.c`): one code for the season (`$08B1`) and
    one for the weekday (`$08B3`), no suffix;
  - `FindMostLovedName` (`people.c`): the girl's name in 4 codes, taken from
    its own routine's operands;
  - `DrawSaveFileLine` (`video.c`): the diary's line, 「1年目春の月 3日」;
  - the letters (`text.c`): two tiles wide (the digits and code `$270` one
    tile), and the waiting mark at VRAM `$5520`;
  - the diary screens (`intro.c`): with a saved game BG1 moves to x = `$100`
    (the other half of its picture).

  The rest are the reset's writes to the hardware and two instructions of
  `PrintTextFrame` in another order (the same result).

How it was checked, with pictures: the title, the intro, a new game (the
name screen, the dialogues, the shipper), the `nights` script (ten forced
nights up to the New Year), the `actions` script (tools and buttons: the
same path as with the USA ROM, a pixel off at most; the date box
「春の月 1日月曜日」), a night that writes the diary and that game loaded back
(「ああああ 1年目夏の月10日」, and the same date in RAM), and a USA test save
loaded (its name comes out in kana, as it should). With the USA and the
European ROMs nothing changes: `scripts/` and the test saves, against the
previous version, byte for byte.

**Saves:** the native version saves its own RAM, which keeps the USA layout.
Its Japanese games load back; a save from a Japanese cartridge or emulator
(the Japanese RAM) most likely does not (not tried).

**The improvements speak Japanese.** The game has no text for the male
suitors, the Goddess or your wife's help, and its Japanese font has no
lower case, so with this ROM they say their lines in Japanese:
`native/japanese.c` gives each English text its Japanese (349 of them), in
kana and the kanji the font has (a word whose kanji it lacks goes in kana).
`gamefont.c` draws them with the font's own letters, 16 x 16 (its table of
groups at `$83:98A8`), and `textbox_wrap` (`textbox.c`) breaks them into
the box's lines: 13 letters a line, between any two letters, but no line
starts with 、。！？ー… or a small kana; a new sentence starts a new line
unless it fits on what is left, and one that would run onto the next line
goes down whole from a 、 when it can. The choices sit as the game's do (the
first at the second column, two columns between). With the USA and the
European ROMs the texts stay in English and nothing changes.

Checked with pictures: the improvements' scenarios with the Japanese ROM
(a talk and a gift to the carpenter, the Golden Feather bought in town, a
heart event, the weddings, a married Goddess, the Sprites bringing a baby),
every page they open; and every Japanese text against its English (each one is there), the
font (each letter is in it) and the box (each fits, with the lines broken
as above). With the USA and the European ROMs the same scenarios give the
same frames and saves as before, byte for byte.

Not covered: most dialogues and events are not reached by the scripts. The
improvements' Japanese is a translation made for this port, not the game's,
and the texts the scenarios do not open were checked by script only.
