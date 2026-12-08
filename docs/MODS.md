# Making a mod

*[Español](MODS.es.md)*

The native build loads **mods**: changes to the game's pictures, text,
maps, music or tables, made by anyone and turned on in the launcher
(**Mods**, on its first page). Your ROM file is never changed: the mods
you turn on are applied to a copy in memory when the game starts (and on
**Restart**).

## What a mod is

A folder inside `mods/`, next to the program (on Android, in the app's
folder on the shared storage, `Android/data/io.github.rodriloy.harvestmoon/files/mods/`,
beside `config.ini`):

```
mods/
  Spanish text/
    mod.ini
    spanish.ips
  Winter outfit/
    mod.ini
    outfit.bps
```

- **`mod.ini`** (optional) — what the launcher shows:

  ```ini
  [Mod]
  Name = Winter outfit
  Author = Your name
  Version = 1.0
  Description = The farmer wears a scarf and a coat all year.
  ROM = USA
  ```

  Without it the mod is listed by its folder's name. **`ROM`** says which
  version of the ROM the patches were made for: `USA`, `Europe` or `Japan`
  (one or more, separated by commas); without it, `USA`. The Mods page
  shows it in a column (USA, EUR, JPN), and a mod that is not for the ROM
  being played is greyed out and not applied (its bytes would land in the
  wrong places). Mods that change the game's code work only with the USA
  ROM.
- **`*.ips` and `*.bps`** — the patches, applied in the order of their
  file names. These are the usual ROM-hacking patches, so any patch made
  for **Harvest Moon (USA)** can be dropped in.

## Making the patch

1. Copy your ROM and change the copy with the usual tools: a tile editor
   (YY-CHR, Tile Molester) for pictures, a hex editor with the game's
   text table for text, a level editor for maps...
2. Make a patch from the original and the changed ROM with
   [Floating IPS (Flips)](https://github.com/Alcaro/Flips): **BPS** is the
   better choice (it checks that it is applied to the right ROM); **IPS**
   works too.
3. Put the patch and a `mod.ini` in a folder, the folder in `mods/`, and
   turn it on in the launcher.

The patch is all you share: never share the ROM itself.

## What works

This program is the game rewritten in C: it reads the ROM's **data** (the
graphics, the text, the maps, the palettes, the music, the game's tables),
so a patch that changes data (most graphics and text hacks) shows in the
game as it is.

Patches that change the game's 65816 **code** (gameplay hacks such as
*Intuitive Ranch Master*, bug-fix patches) work too: when the mods are
applied, the program compares the patched ROM with the original, and each
of the game's routines whose code the mods changed runs **from the
patched ROM**, in a 65816 interpreter built in, on the same memory and
chips as the C. Everything else stays C. This only happens with a mod in
`mods/` that is turned on: with no mods, or mods that change only data,
the game runs on its C alone, exactly as before.

What to know:

- **The improvements and a code mod.** The improvements (Endless game,
  the crop bag, one seed at a time, walking through crops, the male
  suitors, the Goddess...) are written in the C. Where a mod changes the same
  routine an improvement acts in, the mod's version runs; for the mods
  known, the improvement is done at the same place in the mod's code, so
  both act. With *Intuitive Ranch Master* 2.6.1 everything keeps working:
  the crop bag and walking through crops (putting an item down) and one
  seed at a time (its seeds, which no longer need watering again) work
  alongside it, as do the suitors, the Goddess, the wife's help, Endless
  game and the pause menu (the routines a mod's code calls that it did not
  change still run as C, with their improvements). What the mod itself
  changes, it changes: the diary's year shows its own way (1st, 2nd, 3rd,
  4th... up to 9th), and a wife (or a husband, who follows the wife's
  scripts) comes in by the door instead of being in two places at once.
  With another code mod that changes those same routines, the mod's code
  runs as it is and the improvement does not act there.
- **The Mods page says it.** For each mod: whether it changes only data
  or the game's code; for a code mod, which improvements work with it (they
  are adapted only to *Intuitive Ranch Master* 2.6.1: with another mod, or
  another version of it, that changes their routines, the page names the
  ones that won't work); and when two mods turned on change the same bytes,
  that the last one turned on wins there.
- The game still runs at 60 frames a second with a code mod: only the
  computer's work per frame grows a little, and a frame takes well under a
  millisecond of the 16.7 it has, so it can't be seen.
- Save states belong to the mods they were made with (as before).

## Details

- IPS patches are for the ROM **without** a copier's header (`.sfc`, 2 MB).
  For a patch made for a headered ROM (`.smc`), add `Header = yes` to
  `mod.ini`.
- Mods are applied in the order you turned them on. A BPS patch checks
  the ROM it gets: when another mod changed the same ROM first, it is not
  applied and the launcher says why. IPS patches are applied as they are
  (two that change the same bytes: the later one wins).
- A mod that fails is left out; the others still apply.
- Turning mods on or off in the game takes effect at the next **Restart**
  (or the next time the program starts). Save states belong to the mods
  they were made with.
