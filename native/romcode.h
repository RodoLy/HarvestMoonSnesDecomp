/*
 * romcode.h — code mods: the routines a mod's patch changes run from the
 * patched ROM (romcode.c).
 */
#pragma once

#include <stdint.h>

/* After the mods are applied: compares the patched ROM with the original
 * and marks each routine whose code changed (HM_ROM_ENTRY then runs the
 * ROM's code for it). Returns how many; 0 (no mod, or only data) leaves
 * the game on its C alone. Neither ROM is kept. */
int romcode_setup(const uint8_t *orig, uint32_t orig_size, const uint8_t *patched, uint32_t size);
/* how many routines the mods turned on run from the ROM */
int romcode_marked(void);
