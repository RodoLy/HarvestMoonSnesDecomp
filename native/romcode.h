/*
 * romcode.h — code mods: the routines a mod's patch changes run from the
 * patched ROM (romcode.c).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* After the mods are applied: compares the patched ROM with the original
 * and marks each routine whose code changed (HM_ROM_ENTRY then runs the
 * ROM's code for it). Returns how many; 0 (no mod, or only data) leaves
 * the game on its C alone. Neither ROM is kept. */
int romcode_setup(const uint8_t *orig, uint32_t orig_size, const uint8_t *patched, uint32_t size);
/* how many routines the mods turned on run from the ROM */
int romcode_marked(void);

/* What a mod's code does to the improvements, for the launcher's list of
 * mods (one mod's patched ROM against the original; nothing is set up).
 * The improvements that live in the C of a routine a mod changes are done
 * at the same places in the mod's code only where those places are known:
 * the original's and Intuitive Ranch Master 2.6.1's (ROMCODE_ADAPTED_TO). */
#define ROMCODE_ADAPTED_TO "Intuitive Ranch Master 2.6.1"
typedef struct {
  int routines;          /* routines of the game's code it changes (0: only data) */
  bool bag, bag_ok;      /* it changes PutItemDown; the crop bag and walking through crops still work */
  bool seeds, seeds_ok;  /* it changes the seeds; one seed at a time still works */
  bool year;             /* it changes the diary's line: the year past the 3rd is its own */
  bool known;            /* its code is the version the improvements were adapted to */
} RomcodeReport;
bool romcode_report(const uint8_t *orig, uint32_t orig_size, const uint8_t *patched, uint32_t size, RomcodeReport *rep);
