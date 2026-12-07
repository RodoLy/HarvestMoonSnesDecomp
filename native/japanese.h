/* japanese.h — the improvements' words in Japanese, for the Japanese ROM
 * (japanese.c). */
#pragma once

/* the Japanese of `english` (a text of the improvements as their source
 * writes it; one written over several lines, the lines joined by single
 * spaces); NULL when the ROM is not the Japanese one, or it has none */
const char *japanese(const char *english);
