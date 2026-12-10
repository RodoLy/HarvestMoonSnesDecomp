/* farmer_text.h — the game's words to the player as to a girl, with a girl
 * farmer (farmer.c). farmer_text.c. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* The texts that speak to (or of) the player as a boy, in `rom` (the copy
 * the game reads, of `size` bytes): as to a girl (girl), or as the ROM has
 * them (`orig`, the ROM as loaded). Any of the three versions (src/romver.c).
 * Returns how many texts were changed. */
int farmer_text_set(uint8_t *rom, const uint8_t *orig, uint32_t size, bool girl);
