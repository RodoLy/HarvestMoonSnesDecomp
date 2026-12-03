/* farmer.h — "Choose Your Farmer": at a new game, Jack or one of the
 * player looks in looks/, kept with each saved game (an improvement, on by
 * default; it only shows when there is a look). farmer.c. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "host.h"

/* the ROM in use (the copy in memory the game reads) and its battery file
 * (<rom>.srm: each slot's farmer is kept next to it, in <rom>.player) */
void farmer_set_rom(uint8_t *rom, uint32_t size, const char *sram_path);
void farmer_slot_hook(int what, int slot);   /* g_hm_slot_hook (src/save.c) */
void farmer_reset(void);                     /* a reset: Jack again */

/* the screen, at a new game */
bool farmer_screen_wanted(void);
void farmer_screen_open(void);
bool farmer_screen_update(const UiInput *in);   /* true: chosen */
void farmer_screen_draw(uint32_t *dst, int w);
