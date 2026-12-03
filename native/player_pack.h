/* player_pack.h — another look for the player (player_pack.c). */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* the pack (a PNG made with tools/player_pack.py) into the ROM copy in memory */
bool player_pack_apply(uint8_t *rom, uint32_t size, const char *png);
/* the player's graphics (every tile of his pieces) copied from `from` to
 * `to`, two copies of the same ROM: to change looks while the game runs */
void player_pack_copy(uint8_t *to, const uint8_t *from, uint32_t size);
/* one frame of the player's animation `anim` (0-258) drawn into `out`
 * (w x h) with his feet at (fx, fy), in his colours; mirror: the other way */
bool player_pack_draw(const uint8_t *rom, uint32_t size, int anim, int frame, bool mirror,
                      uint32_t *out, int w, int h, int fx, int fy);
/* the looks in looks/ next to the program (names without .png) */
int player_looks(char names[][64], int max);
void player_look_path(const char *name, char *out, size_t n);
