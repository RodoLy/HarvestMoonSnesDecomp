/*
 * player_pack.c — another look for the player (a "player pack").
 *
 * A pack is a PNG of the player's own 16x16 pieces (palette 4), 32 to a
 * row, in the order the sprite editor (tools/sprite_editor) and
 * tools/player_pack.py write them (the pieces of the 259 animations at
 * $81:D210, sorted by number). Its pieces replace the player's graphics in
 * the copy of the ROM the program keeps in memory: the ROM file is never
 * written, and with no pack the game draws Jack, as the console does.
 *
 * The packs live in looks/ next to the program (beside mods/; on Android in
 * the app's shared folder); "Choose Your Farmer"
 * (farmer.c) shows them at a new game and puts the chosen one on.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "hm_decomp.h"
#include "config.h"
#include "player_pack.h"

enum { N_ANIMS = 259, PLAYER_PALETTE = 4, PALETTE_ROM = 0x14DE80, ROW = 32, MAX_PIECES = 4096 };

static uint32_t s_size;
static uint32_t off(uint32_t a) { return (((a >> 16) & 0x7F) << 15) | (a & 0x7FFF); }
static uint8_t rb(const uint8_t *rom, uint32_t a) { uint32_t o = off(a); return o < s_size ? rom[o] : 0; }
static uint16_t rw(const uint8_t *rom, uint32_t a) { return (uint16_t)(rb(rom, a) | rb(rom, a + 1) << 8); }

/* The addresses below are the USA ROM's; with another version (src/romver.c)
 * hm_rom_at gives the same data's place in it. The pieces' graphics (banks
 * $88 on) are in the same place in all three. */
/* where animation n's frames are listed (with the bank of its pointers) */
static uint32_t anim_frames(const uint8_t *rom, int n)
{
  uint16_t s = rw(rom, hm_rom_at(0x81D210) + 3u * n);
  uint32_t table = hm_rom_at(s >= 0x262 ? 0x878080u : 0x868080u), bank = table & 0xFF0000u;
  return bank | rw(rom, table + 2u * (s >= 0x262 ? s - 0x262u : s));
}
/* the player's 16 colours (OBJ palette 4, $A9:DE80) */
static uint16_t palette_word(const uint8_t *rom, int i)
{
  uint32_t o = hm_rom_file(PALETTE_ROM) + 2u * i;
  return o + 1 < s_size ? (uint16_t)(rom[o] | rom[o + 1] << 8) : 0;
}

/* the player's pieces, sorted (as tools/player_pack.py) */
static int player_pieces(const uint8_t *rom, uint16_t *out)
{
  static uint8_t seen[MAX_PIECES];
  memset(seen, 0, sizeof seen);
  for (int n = 0; n < N_ANIMS; n++) {
    uint32_t a = anim_frames(rom, n), bank = a >> 16;
    for (int f = 0; f < 64; f++, a += 3) {
      uint16_t pl = rw(rom, a);
      if (!pl) break;
      uint32_t list = bank << 16 | pl;
      int count = rb(rom, list);
      for (int i = 0; i < count; i++) {
        uint16_t p = rw(rom, list + 1 + 5u * i);
        uint8_t attr = rb(rom, list + 5 + 5u * i);
        if ((attr & 7) == PLAYER_PALETTE && p < MAX_PIECES) seen[p] = 1;
      }
    }
  }
  int n = 0;
  for (int p = 0; p < MAX_PIECES; p++) if (seen[p]) out[n++] = (uint16_t)p;
  return n;
}

static uint32_t piece_src(const uint8_t *rom, uint16_t p)
{
  uint32_t low = p & 63, part = p >> 6;
  uint32_t bank = 0x88 + (part >> 2);
  return bank << 16 | (0x8000 + (part & 3) * 0x2000 + (rw(rom, hm_rom_at(0x868000) + 2 * low) & 0xFF) * 0x20u);
}

bool player_pack_apply(uint8_t *rom, uint32_t size, const char *png)
{
  s_size = size;
  SDL_Surface *loaded = SDL_LoadPNG(png);
  if (!loaded) { fprintf(stderr, "player look %s: %s\n", png, SDL_GetError()); return false; }
  SDL_Surface *img = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_ARGB8888);
  SDL_DestroySurface(loaded);
  if (!img) return false;
  static uint16_t pieces[MAX_PIECES];
  int n = player_pieces(rom, pieces);
  int rows = (n + ROW - 1) / ROW;
  if (img->w < ROW * 16 || img->h < rows * 16) {
    fprintf(stderr, "player look %s: %dx%d, expected %dx%d (another ROM or tool version?)\n", png, img->w, img->h, ROW * 16, rows * 16);
    SDL_DestroySurface(img);
    return false;
  }
  /* the player's 15 colours */
  int pal[16][3];
  for (int i = 0; i < 16; i++) {
    uint16_t v = palette_word(rom, i);
    int r = (v & 31) << 3, g = ((v >> 5) & 31) << 3, b = ((v >> 10) & 31) << 3;
    pal[i][0] = r | r >> 5; pal[i][1] = g | g >> 5; pal[i][2] = b | b >> 5;
  }
  for (int k = 0; k < n; k++) {
    int ox = (k % ROW) * 16, oy = (k / ROW) * 16;
    uint8_t px[16][16];
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 16; x++) {
        uint32_t c = ((uint32_t *)((uint8_t *)img->pixels + (size_t)(oy + y) * img->pitch))[ox + x];
        int a = c >> 24, r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        int best = 0;
        if (a >= 128) {
          int bd = 1 << 30;
          for (int i = 1; i < 16; i++) {
            int d = (pal[i][0] - r) * (pal[i][0] - r) + (pal[i][1] - g) * (pal[i][1] - g) + (pal[i][2] - b) * (pal[i][2] - b);
            if (d < bd) { bd = d; best = i; }
          }
        }
        px[y][x] = (uint8_t)best;
      }
    /* back into the 4 tiles: top half at the source, bottom half $200 on */
    uint32_t src = piece_src(rom, pieces[k]);
    for (int half = 0; half < 2; half++)
      for (int tx = 0; tx < 2; tx++) {
        uint32_t t = off(src + 0x200u * half + tx * 0x20u);
        if (t + 32 > size) continue;
        uint8_t *tile = rom + t;
        memset(tile, 0, 32);
        for (int y = 0; y < 8; y++)
          for (int x = 0; x < 8; x++) {
            int c = px[half * 8 + y][tx * 8 + x], bit = 7 - x;
            tile[y * 2] |= (uint8_t)((c & 1) << bit);
            tile[y * 2 + 1] |= (uint8_t)(((c >> 1) & 1) << bit);
            tile[16 + y * 2] |= (uint8_t)(((c >> 2) & 1) << bit);
            tile[17 + y * 2] |= (uint8_t)(((c >> 3) & 1) << bit);
          }
      }
  }
  SDL_DestroySurface(img);
  fprintf(stderr, "player look %s: %d pieces\n", png, n);
  return true;
}

void player_pack_copy(uint8_t *to, const uint8_t *from, uint32_t size)
{
  s_size = size;
  static uint16_t pieces[MAX_PIECES];
  int n = player_pieces(from, pieces);
  for (int k = 0; k < n; k++) {
    uint32_t src = piece_src(from, pieces[k]);
    for (int half = 0; half < 2; half++) {                 /* 2 tiles, then 2 more $200 on */
      uint32_t t = off(src + 0x200u * half);
      if (t + 64 <= size) memcpy(to + t, from + t, 64);
    }
  }
}

/* one frame of one of the player's animations, as the game puts it
 * together, into `out` (w x h, 0xAARRGGBB) with his feet at (fx, fy): only
 * his own pieces (palette 4), in his colours; false if there is no such
 * frame */
bool player_pack_draw(const uint8_t *rom, uint32_t size, int anim, int frame, bool mirror,
                      uint32_t *out, int w, int h, int fx, int fy)
{
  s_size = size;
  if (anim < 0 || anim >= N_ANIMS) return false;
  uint32_t a = anim_frames(rom, anim), bank = a >> 16;
  for (int f = 0; f < frame; f++, a += 3) if (!rw(rom, a)) return false;
  uint16_t pl = rw(rom, a);
  if (!pl) return false;
  uint32_t pal[16];
  for (int i = 0; i < 16; i++) {
    uint16_t v = palette_word(rom, i);
    int r = (v & 31) << 3, g = ((v >> 5) & 31) << 3, b = ((v >> 10) & 31) << 3;
    pal[i] = 0xFF000000u | (uint32_t)(r | r >> 5) << 16 | (uint32_t)(g | g >> 5) << 8 | (uint32_t)(b | b >> 5);
  }
  uint32_t list = bank << 16 | pl;
  int count = rb(rom, list);
  for (int i = count - 1; i >= 0; i--) {             /* the first piece on top */
    uint16_t p = rw(rom, list + 1 + 5u * i);
    int px = (int8_t)rb(rom, list + 3 + 5u * i), py = (int8_t)rb(rom, list + 4 + 5u * i);
    uint8_t attr = rb(rom, list + 5 + 5u * i);
    if ((attr & 7) != PLAYER_PALETTE || p >= MAX_PIECES) continue;
    bool hf = (attr & 0x10) != 0, vf = (attr & 0x20) != 0;
    if (mirror) { hf = !hf; px = -px - 16; }
    uint32_t src = piece_src(rom, p);
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 16; x++) {
        uint32_t t = off(src + 0x200u * (y >> 3) + 0x20u * (x >> 3));
        if (t + 32 > size) continue;
        int yy = y & 7, bit = 7 - (x & 7);
        int c = ((rom[t + yy * 2] >> bit) & 1) | ((rom[t + yy * 2 + 1] >> bit) & 1) << 1 |
                ((rom[t + 16 + yy * 2] >> bit) & 1) << 2 | ((rom[t + 17 + yy * 2] >> bit) & 1) << 3;
        if (!c) continue;
        int X = fx + px + (hf ? 15 - x : x), Y = fy + py + (vf ? 15 - y : y);
        if (X >= 0 && Y >= 0 && X < w && Y < h) out[Y * w + X] = pal[c];
      }
  }
  return true;
}

int player_looks(char names[][64], int max)
{
  char dir[1100];
  snprintf(dir, sizeof dir, "%slooks", config_dir());     /* beside mods/ (on Android the shared folder) */
  int n = 0, count = 0;
  char **list = SDL_GlobDirectory(dir, "*.png", SDL_GLOB_CASEINSENSITIVE, &count);
  for (int i = 0; list && i < count && n < max; i++) {
    snprintf(names[n], 64, "%s", list[i]);
    char *dot = strrchr(names[n], '.');
    if (dot) *dot = 0;
    n++;
  }
  SDL_free(list);
  return n;
}

void player_look_path(const char *name, char *out, size_t n)
{
  snprintf(out, n, "%slooks/%s.png", config_dir(), name);
}
