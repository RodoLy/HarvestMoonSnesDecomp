/* gamefont.h — text in the game's own font, from the ROM (gamefont.c),
 * drawn on the current ui canvas (ui_target). Letters are 8 x 16 (the
 * Japanese version's kana and kanji, 16 x 16); `y` is the top. */
#pragma once
#include <stdint.h>

int gamefont_text(int x, int y, const char *s, uint32_t ink);   /* the width drawn */
int gamefont_width(const char *s);
int gamefont_char_width(uint32_t c);                            /* 8, or 16 (Japanese) */
int gamefont_wrap(int x, int y, int w, const char *s, uint32_t ink); /* lines, 16 apart */
int gamefont_text_box(int x, int y, const char *s, uint32_t ink, uint32_t dark);   /* the game's box look */
int gamefont_japan_code(uint32_t c);                            /* a character's code in the Japanese ROM's font, -1 none */
