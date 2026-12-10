/*
 * farmer.c — "Choose Your Farmer", as in the newer games of the series (an
 * improvement: Improvements, "Choose your farmer").
 *
 * At a new game (NewGameSetup, through g_hm_slot_hook) a screen in the
 * look of the game's text boxes, on the diaries' own background (drifting,
 * as there), fading in and out as the game's screens do, shows the
 * farmers, four to a page, each
 * standing and from the side: Jack first, then every player look in looks/
 * (player_pack.c: a heroine, or anyone drawn with the sprite editor,
 * tools/sprite_editor). The chosen one's graphics take the place of Jack's
 * in the copy of the ROM the game reads; Jack's go back for Jack. The ROM
 * file is never written.
 *
 * With a look on, the game's words to the player are a girl's (farmer_text.c:
 * "Ms.", "young lady", "{name}さん", in the USA, European and Japanese
 * ROMs); with Jack, the ROM's own.
 *
 * Each saved game keeps its farmer. The cartridge's slots have no byte to
 * spare (src/save.c: the native build's other improvements use them all),
 * so they are kept beside the battery file, in <rom>.player, a line per
 * slot ("slot1 = heroine", the look's name; "jack" for him): SaveGameSlot
 * writes the slot's, LoadGameSlot puts its look on. A slot with no line is
 * Jack's, as every game saved before this was. Save states do not keep it:
 * the look stays as it is.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "ppu.h"
#include "hm_decomp.h"
#include "config.h"
#include "ui.h"
#include "gamefont.h"
#include "player_pack.h"
#include "farmer.h"
#include "farmer_text.h"
#include "japanese.h"

enum {
  MAX_FARMERS = 16, PER_PAGE = 4,
  ANIM_FRONT = 0, ANIM_SIDE = 3,          /* standing: facing you; from the side */
  FADE_FRAMES = 3,                        /* a brightness step every 3 frames (the file screen's) */
  FADE_OLD_OUT = 0, FADE_IN, FADE_SHOWN, FADE_OUT,
  PW = 24, PH = 32, FEET = 28,            /* a preview: its size, where his origin (feet) is */
};

static struct {
  uint8_t *rom; uint32_t size;
  uint8_t *jack;                   /* the ROM as loaded */
  uint8_t *look; char look_name[64];   /* the same with a look on, and which */
  char now[64];                    /* the farmer of the game being played ("" Jack) */
  bool want;                       /* show the screen at the next frame */
  char path[1200];                 /* <rom>.player */
  char slot[2][64];                /* each slot's farmer ("" Jack) */
  /* the screen */
  int n, sel, ox, tick;
  int phase, level, step;          /* the fades (FADE_*), the brightness 0-15 */
  bool looked;                     /* the old picture was looked at (dark already?) */
  char names[MAX_FARMERS][64];     /* [0] "" = Jack */
  uint32_t pic[MAX_FARMERS][2][PW * PH];
} F;

/* ── The looks ─────────────────────────────────────────────────────────── */
static bool look_file(const char *name, char *out, size_t n)
{
  player_look_path(name, out, n);
  SDL_PathInfo info;
  return SDL_GetPathInfo(out, &info) && info.type == SDL_PATHTYPE_FILE;
}
/* a copy of the ROM with the look `name` on (NULL if it cannot be used) */
static uint8_t *with_look(const char *name)
{
  char png[1200];
  if (!F.jack || !look_file(name, png, sizeof png)) return NULL;
  uint8_t *r = malloc(F.size);
  if (!r) return NULL;
  memcpy(r, F.jack, F.size);
  if (!player_pack_apply(r, F.size, png)) { free(r); return NULL; }
  return r;
}
/* the player's graphics in the ROM the game reads: the next time a frame
 * of his goes to the video memory it is drawn with them */
static void wear(const char *name)
{
  if (!F.rom || !F.jack) return;
  if (name[0] && strcmp(F.look_name, name)) {
    free(F.look); F.look = with_look(name);
    snprintf(F.look_name, sizeof F.look_name, "%s", F.look ? name : "");
  }
  bool look = name[0] && F.look;
  player_pack_copy(F.rom, look ? F.look : F.jack, F.size);
  int words = farmer_text_set(F.rom, F.jack, F.size, look);   /* the game's words to her as to a girl (farmer_text.c) */
  if (look) fprintf(stderr, "farmer %s: %d texts as to a girl\n", name, words);
  snprintf(F.now, sizeof F.now, "%s", look ? name : "");
}

/* ── The saved games' farmers (<rom>.player) ──────────────────────────── */
static void slots_read(void)
{
  F.slot[0][0] = F.slot[1][0] = 0;
  FILE *f = fopen(F.path, "r");
  if (!f) return;
  char line[160];
  while (fgets(line, sizeof line, f)) {
    int n; char who[64];
    if (sscanf(line, " slot%d = %63[^\r\n]", &n, who) == 2 && n >= 1 && n <= 2)
      snprintf(F.slot[n - 1], sizeof F.slot[0], "%s", SDL_strcasecmp(who, "jack") ? who : "");
  }
  fclose(f);
}
static void slots_write(void)
{
  if (!F.path[0]) return;
  FILE *f = fopen(F.path, "w");
  if (!f) return;
  fprintf(f, "# Harvest Moon (native build): the farmer of each saved game (a look in looks/, or jack)\n");
  for (int i = 0; i < 2; i++) fprintf(f, "slot%d = %s\n", i + 1, F.slot[i][0] ? F.slot[i] : "jack");
  fclose(f);
}

void farmer_set_rom(uint8_t *rom, uint32_t size, const char *sram_path)
{
  free(F.jack); free(F.look);
  F.jack = F.look = NULL; F.look_name[0] = F.now[0] = 0;
  F.rom = rom; F.size = size; F.want = false;
  F.jack = malloc(size);
  if (F.jack) memcpy(F.jack, rom, size);
  snprintf(F.path, sizeof F.path, "%s", sram_path);
  size_t l = strlen(F.path);
  if (l > 4 && !SDL_strcasecmp(F.path + l - 4, ".srm")) F.path[l - 4] = 0;
  strncat(F.path, ".player", sizeof F.path - strlen(F.path) - 1);
  slots_read();
}

void farmer_reset(void) { wear(""); F.want = false; }

/* ── The background: the diaries' own ─────────────────────────────────────
 * A new game is chosen on the game's file screen (map $5E). Its BG1 is the
 * diaries' frames; its BG2 the background: the tiles and the rope letters
 * of "Harvest Moon", drifting (the game moves it a pixel right and up every
 * other frame). When NewGameSetup runs that screen is still in the video
 * memory: BG2's whole plane is drawn here, once, and the screen stands on
 * it, drifting as the game's does (its tilemap wraps, so the widescreen
 * sides are the game's own). */
extern Ppu *g_ppu;
enum { PLANE = 512 };
static uint32_t s_plane[PLANE * PLANE];
static int s_pw, s_ph, s_hs, s_vs;
static bool s_bg_ok;
static uint32_t bgr(uint16_t c)
{
  int r = (c & 31) << 3, g = ((c >> 5) & 31) << 3, b = ((c >> 10) & 31) << 3;
  return 0xFF000000u | (uint32_t)(r | r >> 5) << 16 | (uint32_t)(g | g >> 5) << 8 | (uint32_t)(b | b >> 5);
}
static void grab_background(void)
{
  s_bg_ok = false;
  const Ppu *p = g_ppu;
  if (!p || (p->bgmode & 7) != 1) return;                  /* (mode 1: BG2 has 16 colours) */
  const int l = 1;
  const uint16_t *v = p->vram;
  uint16_t map = PPU_bgTilemapAdr(p, l), chr = PPU_bgTileAdr(p, l);
  bool wide = PPU_bgTilemapWider(p, l), high = PPU_bgTilemapHigher(p, l);
  s_pw = wide ? 512 : 256; s_ph = high ? 512 : 256;
  s_hs = p->hScroll[l]; s_vs = p->vScroll[l];
  uint32_t back = bgr(p->cgram[0]);
  for (int Y = 0; Y < s_ph; Y++)
    for (int X = 0; X < s_pw; X++) {
      int tx = X >> 3, ty = Y >> 3;
      uint16_t at = (uint16_t)(map + (ty & 31) * 32 + (tx & 31));
      if (tx & 32) at += 0x400;
      if (ty & 32) at += wide ? 0x800 : 0x400;
      uint16_t e = v[at & 0x7FFF];
      int px = X & 7, py = Y & 7;
      if (e & 0x4000) px = 7 - px;
      if (e & 0x8000) py = 7 - py;
      uint16_t t = (uint16_t)(chr + (e & 0x3FF) * 16);     /* 4 bits a pixel: 16 words a tile */
      uint16_t w0 = v[(t + py) & 0x7FFF], w1 = v[(t + 8 + py) & 0x7FFF];
      int bit = 7 - px;
      int c = (w0 >> bit & 1) | (w0 >> (bit + 8) & 1) << 1 | (w1 >> bit & 1) << 2 | (w1 >> (bit + 8) & 1) << 3;
      s_plane[Y * PLANE + X] = c ? bgr(p->cgram[((e >> 10) & 7) * 16 + c]) : back;
    }
  s_bg_ok = true;
}

void farmer_slot_hook(int what, int slot)
{
  switch (what) {
  case HM_SLOT_NEW:
    wear("");
    if (g_cfg.choose_farmer) { char names[1][64]; F.want = player_looks(names, 1) > 0; }
    if (F.want) grab_background();
    break;
  case HM_SLOT_LOADED:
    slots_read();
    wear(g_cfg.choose_farmer && slot >= 0 && slot < 2 ? F.slot[slot] : "");
    break;
  case HM_SLOT_SAVED:
    if (slot < 0 || slot > 1) break;
    slots_read();
    snprintf(F.slot[slot], sizeof F.slot[0], "%s", F.now);
    slots_write();
    break;
  }
}

/* ── The screen ────────────────────────────────────────────────────────── */
#define LILAC  UI_RGB(0x8484B5)
#define WHITE  UI_RGB(0xFFFFFF)
#define YELLOW UI_RGB(0xF8E048)
#define DARK   UI_RGB(0x424252)
#define GRASS  UI_RGB(0x6E9A4A)
#define GRASS2 UI_RGB(0x5E8A3E)
#define SOIL   UI_RGB(0x8C5A30)

/* a box in the look of the game's text boxes: a rounded lilac and white
 * (or yellow) frame, see-through checks inside */
static void box(int x0, int y0, int w, int h, uint32_t edge)
{
  static const char *corner[10] = {
    "......LLLL", "....LLLWWW", "...LLWWWWW", "..LLWWWWLL", ".LLWWWLL..",
    ".LWWWL....", "LLWWL.....", "LWWWL.....", "LWWL......", "LWWL......" };
  static const char side[4] = { 'L', 'W', 'W', 'L' };
  for (int y = y0 + 4; y < y0 + h - 4; y++)
    for (int x = x0 + 4; x < x0 + w - 4; x++)
      if ((x + y) & 1) ui_px(x, y, DARK);
  for (int i = 0; i < 4; i++) {
    uint32_t c = side[i] == 'L' ? LILAC : edge;
    ui_hline(x0 + 10, y0 + i, w - 20, c); ui_hline(x0 + 10, y0 + h - 1 - i, w - 20, c);
    ui_vline(x0 + i, y0 + 10, h - 20, c); ui_vline(x0 + w - 1 - i, y0 + 10, h - 20, c);
  }
  for (int j = 0; j < 10; j++)
    for (int i = 0; i < 10; i++) {
      char k = corner[j][i];
      int xs[2] = { x0 + i, x0 + w - 1 - i }, ys[2] = { y0 + j, y0 + h - 1 - j };
      for (int a = 0; a < 2; a++)
        for (int b = 0; b < 2; b++) {
          if (k == '.') {
            if (j >= 4 && i >= 4 && j + i >= 9 && ((xs[a] + ys[b]) & 1)) ui_px(xs[a], ys[b], DARK);
          } else ui_px(xs[a], ys[b], k == 'L' ? LILAC : edge);
        }
    }
}
/* the ground behind: the farm's grass, in 16 x 16 squares, with a path */
static void ground(int w)
{
  for (int y = 0; y < 224; y++)
    for (int x = 0; x < w; x++) {
      int tx = x >> 4, ty = y >> 4;
      uint32_t c = ((tx + ty) & 1) ? GRASS : GRASS2;
      if (ty == 13) c = SOIL;                       /* a path along the bottom */
      if ((x & 15) == 15 || (y & 15) == 15) c = (c & 0xFEFEFE) >> 1 | 0xFF000000;
      ui_px(x, y, c);
    }
}

static void cell_rect(int i, int *x, int *y) { *x = F.ox + 24 + 108 * (i & 1); *y = 56 + 74 * ((i >> 1) & 1); }
enum { CW = 100, CH = 68 };

bool farmer_screen_wanted(void) { bool b = F.want; F.want = false; return b; }
void farmer_screen_open(void)
{
  char looks[MAX_FARMERS - 1][64];
  int nl = player_looks(looks, MAX_FARMERS - 1);
  F.n = 0; F.sel = 0; F.tick = 0;
  F.phase = FADE_OLD_OUT; F.level = 15; F.step = 0; F.looked = false;
  for (int i = -1; i < nl; i++) {
    const char *name = i < 0 ? "" : looks[i];
    uint8_t *r = i < 0 ? F.jack : with_look(name);
    if (!r) continue;
    int k = F.n++;
    snprintf(F.names[k], sizeof F.names[0], "%s", name);
    for (int v = 0; v < 2; v++) {
      memset(F.pic[k][v], 0, sizeof F.pic[k][v]);
      player_pack_draw(r, F.size, v ? ANIM_SIDE : ANIM_FRONT, 0, false, F.pic[k][v], PW, PH, PW / 2, FEET);
    }
    if (r != F.jack) free(r);
  }
}

/* one step of a fade, as the file screen's: the brightness moves by one
 * every FADE_FRAMES frames; true when it gets to `to` */
static bool fade_step(int to)
{
  if (++F.step < FADE_FRAMES) return false;
  F.step = 0;
  F.level += to > F.level ? 1 : -1;
  return F.level == to;
}

bool farmer_screen_update(const UiInput *in)
{
  F.tick++;
  if (F.n <= 1) { wear(""); return true; }
  switch (F.phase) {                                 /* the way in and out, as the game's screens */
  case FADE_OLD_OUT: if (F.level <= 0 || fade_step(0)) { F.phase = FADE_IN; F.level = 0; } return false;
  case FADE_IN: if (fade_step(15)) F.phase = FADE_SHOWN; return false;
  case FADE_OUT: return fade_step(0);
  }
  int s = F.sel;
  if (in->pressed & B_LEFT) s -= 1;
  if (in->pressed & B_RIGHT) s += 1;
  if (in->pressed & B_UP) s -= 2;
  if (in->pressed & B_DOWN) s += 2;
  if (in->pressed & B_L) s -= PER_PAGE;
  if (in->pressed & B_R) s += PER_PAGE;
  if (s != F.sel) { F.sel = s < 0 ? 0 : s >= F.n ? F.n - 1 : s; host_text_sound(); }
  int page = F.sel / PER_PAGE;
  for (int i = 0; i < PER_PAGE && page * PER_PAGE + i < F.n; i++) {
    int x, y; cell_rect(i, &x, &y);
    if (in->mouse_x >= x && in->mouse_x < x + CW && in->mouse_y >= y && in->mouse_y < y + CH) {
      if (in->mouse_moved) F.sel = page * PER_PAGE + i;
      if (in->click) { F.sel = page * PER_PAGE + i; goto chosen; }
    }
  }
  if (!in->accept) return false;
chosen:
  wear(F.names[F.sel]);
  F.phase = FADE_OUT; F.step = 0;                   /* then black, and the game goes on */
  return false;
}

static void picture(const uint32_t *p, int x, int y)
{
  for (int j = 0; j < PH; j++)
    for (int i = 0; i < PW; i++) if (p[j * PW + i]) ui_px(x + i, y + j, p[j * PW + i]);
}

/* the whole picture at `level` of 15, as the console's brightness */
static void dim(uint32_t *dst, int w, int level)
{
  if (level >= 15) return;
  for (int i = 0; i < w * 224; i++) {
    uint32_t c = dst[i];
    uint32_t r = ((c >> 16) & 255) * (uint32_t)level / 15, g = ((c >> 8) & 255) * (uint32_t)level / 15, b = (c & 255) * (uint32_t)level / 15;
    dst[i] = 0xFF000000u | r << 16 | g << 8 | b;
  }
}

void farmer_screen_draw(uint32_t *dst, int w)
{
  ui_target(dst, w, 224);
  int ox = (w - 256) / 2;
  F.ox = ox;
  if (F.phase == FADE_OLD_OUT) {                     /* what the game showed, to black first */
    if (!F.looked) {
      F.looked = true;
      uint64_t sum = 0;
      for (int i = 0; i < w * 224; i++) sum += ((dst[i] >> 16) & 255) + ((dst[i] >> 8) & 255) + (dst[i] & 255);
      if (sum / ((uint64_t)w * 224 * 3) < 8) F.level = 0;   /* dark already: straight in */
    }
    dim(dst, w, F.level);
    return;
  }
  if (s_bg_ok) {                                     /* the diaries' background, drifting */
    int d = F.tick / 2;
    for (int y = 0; y < 224; y++)
      for (int x = 0; x < w; x++)
        ui_px(x, y, s_plane[((y + s_vs - d) & (s_ph - 1)) * PLANE + ((x - ox + s_hs + d) & (s_pw - 1))]);
  } else ground(w);
  box(ox + 24, 8, 208, 40, WHITE);
  const char *title = japanese("Choose Your Farmer");   /* (in Japanese with that ROM: japanese.c) */
  if (!title) title = "Choose Your Farmer";
  gamefont_text_box(ox + 128 - gamefont_width(title) / 2, 20, title, WHITE, DARK);
  box(ox + 16, 50, 224, 172, WHITE);
  int page = F.sel / PER_PAGE, pages = (F.n + PER_PAGE - 1) / PER_PAGE;
  for (int i = 0; i < PER_PAGE && page * PER_PAGE + i < F.n; i++) {
    int k = page * PER_PAGE + i, x, y;
    cell_rect(i, &x, &y);
    bool sel = k == F.sel;
    box(x, y, CW, CH, sel ? YELLOW : WHITE);
    int bob = sel && (F.tick / 16) & 1;            /* the chosen one steps in place */
    picture(F.pic[k][0], x + 20, y + 18 - bob);
    picture(F.pic[k][1], x + 56, y + 18 - bob);
  }
  if (pages > 1) {                                   /* more farmers: L / R */
    char t[16]; snprintf(t, sizeof t, "%d/%d", page + 1, pages);
    gamefont_text_box(ox + 128 - gamefont_width(t) / 2, 201, t, WHITE, DARK);
    if (page > 0) gamefont_text_box(ox + 40, 201, "L", WHITE, DARK);
    if (page < pages - 1) gamefont_text_box(ox + 208, 201, "R", WHITE, DARK);
  }
  dim(dst, w, F.level);
}
