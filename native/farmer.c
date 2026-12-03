/*
 * farmer.c — "Choose Your Farmer", as in the newer games of the series (an
 * improvement: Improvements, "Choose your farmer").
 *
 * At a new game (NewGameSetup, through g_hm_slot_hook) a screen in the
 * look of the game's text boxes shows the farmers, four to a page, each
 * standing and from the side: Jack first, then every player look in looks/
 * (player_pack.c: a heroine, or anyone drawn with the sprite editor,
 * tools/sprite_editor). The chosen one's graphics take the place of Jack's
 * in the copy of the ROM the game reads; Jack's go back for Jack. The ROM
 * file is never written.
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

#include "hm_decomp.h"
#include "config.h"
#include "ui.h"
#include "gamefont.h"
#include "player_pack.h"
#include "farmer.h"

enum {
  MAX_FARMERS = 16, PER_PAGE = 4,
  ANIM_FRONT = 0, ANIM_SIDE = 3,          /* standing: facing you; from the side */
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

void farmer_slot_hook(int what, int slot)
{
  switch (what) {
  case HM_SLOT_NEW:
    wear("");
    if (g_cfg.choose_farmer) { char names[1][64]; F.want = player_looks(names, 1) > 0; }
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

bool farmer_screen_update(const UiInput *in)
{
  F.tick++;
  if (F.n <= 1) { wear(""); return true; }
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
  return true;
}

static void picture(const uint32_t *p, int x, int y)
{
  for (int j = 0; j < PH; j++)
    for (int i = 0; i < PW; i++) if (p[j * PW + i]) ui_px(x + i, y + j, p[j * PW + i]);
}

void farmer_screen_draw(uint32_t *dst, int w)
{
  ui_target(dst, w, 224);
  int ox = (w - 256) / 2;
  F.ox = ox;
  ground(w);
  box(ox + 24, 8, 208, 40, WHITE);
  const char *title = "Choose Your Farmer";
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
}
