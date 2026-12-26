/*
 * main.c — Harvest Moon, played on the decompiled C.
 *
 * The game's code is the C of src/, called directly: RESET, then the
 * routine the last one went on to (g_hm_next: the title screen and its
 * frames, the demos, the names screen, the game loop...). Nothing here
 * emulates the CPU. Each NMI (each wait for the next frame, hm_nmi) ends
 * a frame: it is drawn, the pads are read, the sound chip catches up with
 * the frame's time, and the window waits for the next 1/60 s.
 *
 *   HarvestMoonNative [rom.sfc] [--scale N] [--fullscreen] [--no-vsync] [--sprite-limits]
 *                     [--no-launcher] [--game rom] [--saves folder] [--script file --headless --dump-dir dir [--mods]]
 *
 * Around the game: a launcher (launcher.c: games, options, controls, the
 * improvements), the recompilation's improvements (mods.c), its pause menu
 * (pause.c), save states, and fast forward. The saved games go next to the
 * ROM (<rom>.srm, the cartridge's battery RAM); the save states too
 * (<rom>.st1 ... .st10).
 *
 * Keys (keybinds.ini, as the recompilation's): arrows; X = A, Z = B,
 * S = X, A = Y, C = L, V = R, Enter = Start, Right Shift = Select;
 * Escape the launcher, M the pause menu, Tab held fast forward, F11 or
 * Alt+Enter full screen, F1-F10 load a state, Shift+F1-F10 save one.
 * A gamepad works too (L3 or Guide the launcher, R3 the pause menu, the
 * right trigger fast forward).
 */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "hm_decomp.h"
#include "hm_vars.h"
#include "hm_ram.h"
#include "native.h"
#include "achievements.h"
#include "config.h"
#include "host.h"
#include "i18n.h"
#include "launcher.h"
#include "modpack.h"
#include "romcode.h"
#include "mods.h"
#include "pause.h"
#include "second.h"
#include "touch.h"
#include "ui.h"
#include "update.h"
#include "wife.h"
#include "goddess.h"
#include "suitors.h"

enum { W = 256, W_MAX = 256 + 2 * WS_BUDGET, H = 224, SRAM_SIZE = 0x2000 };

enum { MENU_LAUNCHER, MENU_PAUSE, MENU_WIFE, MENU_GODDESS, MENU_SUITOR };
static uint8_t s_pixels[W_MAX * H * 4];   /* the game's picture, s_fw wide */
static uint32_t s_map[VIEW_W_MAX * VIEW_H_MAX];   /* in layers (mods_view: the camera's zoom, the dialogues' size): the map */
static uint32_t s_map_ui[VIEW_W_MAX * VIEW_H_MAX];   /* the same with the pointer's mark on it */
static uint32_t s_text[W * H];            /* the game's text, over it */
static uint32_t s_over[W * H];            /* a menu's, in its place */
static uint32_t s_toast_px[W_MAX * H];    /* a message, over all */
static bool s_layers, s_text_on, s_flat;  /* this frame is in layers; it has text; s_pixels has them together too (flatten) */
static float s_map_z = 1, s_text_z = 1;   /* the scales of the map and the text, next to the picture's at 100% */
static uint32_t s_ui[W_MAX * H];          /* a menu, or the picture with a message over it */
static uint32_t s_bg[W_MAX * H];          /* the game's last picture behind the launcher */
static int s_fw = W;                      /* the picture's width: 256, or wider for widescreen */
static uint8_t s_sram[SRAM_SIZE], s_sram_saved[SRAM_SIZE];
static char s_sram_path[1100], s_rom_path[1024];
static char s_save_dir[1024];                /* --saves: the diaries and states there, not next to the ROM */
static uint8_t *s_rom; static uint32_t s_rom_size, s_rom_crc;
static bool s_headless, s_fast, s_quit, s_booted, s_mods = true;
static bool s_bag_key;        /* the crop bag's key (Q, left trigger, middle button) */
static int s_script_bag;      /* script: "bag" holds it a few frames */
static bool s_script_menus;   /* tests (--script-menus): the host's dialogs open in --headless, the script's presses drive them */
static bool s_script_pause;   /* the script's "pause" */
static FILE *s_video;         /* tests (HM_VIDEO=file.mp4): every frame to ffmpeg */
static void video_frame(const uint8_t *px);
static uint64_t s_frame;
static double s_apu_target;
static SDL_Window *s_window;
static SDL_Renderer *s_renderer;
static SDL_Texture *s_texture; static int s_tex_w;
static SDL_AudioStream *s_audio;
static SDL_Gamepad *s_gamepad;
static uint64_t s_next_tick;
static SDL_Texture *s_up; static int s_up_k, s_up_w;   /* the picture enlarged by a whole number */
static SDL_FRect s_dst;                   /* where the picture went on the window */
static SDL_FRect s_map_dst;               /* in layers: where the map's picture did (larger than the window's part, when it does not fit) */
static SDL_FRect s_menu_dst; static int s_menu_w = W;   /* where the menu up went, and its width */
static double s_hz = 60.0988;             /* frames a second: the console's, or a 60 Hz screen's */
static bool s_screen60, s_vsync, s_cli_no_vsync, s_soft;
static char s_log_path[1100];
static uint64_t s_period_ns = 16639267;
static uint64_t s_t0, s_last_wake, s_paced, s_last_present;
static uint64_t s_work_ns, s_work_max, s_present_ns, s_late;
static uint64_t s_check_t; static int s_check_n;
static const char *s_dump_dir = "";
static FILE *s_wav;                       /* --wav: the sound, raw 32 kHz stereo 16-bit */
static uint16_t s_swallow;                /* buttons held when a menu closed: hidden until let go */
static char s_toast[160]; static uint64_t s_toast_until;
static bool s_fast_on;                    /* fast forward as last applied */

/* what the frame's end asks for */
static bool s_want_launcher, s_want_pause;
static int s_save_slot, s_load_slot;
static uint32_t s_cur_pc;                 /* the routine running (GameLoop: save states can be made) */

/* ── Saved games ──────────────────────────────────────────────────────── */
/* how many of each the crop bag's places hold, for both diaries
 * (g_hm_bag_diary, src/save.c): the diary has no room for them, so they
 * are kept beside it, in <rom>.bag */
static uint8_t s_bag_saved[sizeof g_hm_bag_diary];
static void bag_path(char *out, size_t n)
{
  snprintf(out, n, "%s", s_sram_path);
  size_t l = strlen(out);
  if (l > 4) out[l - 4] = 0;               /* ".srm" */
  strncat(out, ".bag", n - strlen(out) - 1);
}
static void bag_load(void)
{
  memset(g_hm_bag_diary, 0, sizeof g_hm_bag_diary);
  char path[1200]; bag_path(path, sizeof path);
  FILE *f = fopen(path, "rb");
  if (f) { size_t got = fread(g_hm_bag_diary, 1, sizeof g_hm_bag_diary, f); (void)got; fclose(f); }
  memcpy(s_bag_saved, g_hm_bag_diary, sizeof s_bag_saved);
}
static void sram_save(void)
{
  if (s_sram_path[0] && memcmp(g_hm_bag_diary, s_bag_saved, sizeof s_bag_saved)) {
    char path[1200]; bag_path(path, sizeof path);
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(g_hm_bag_diary, 1, sizeof g_hm_bag_diary, f); fclose(f); memcpy(s_bag_saved, g_hm_bag_diary, sizeof s_bag_saved); }
  }
  if (!s_sram_path[0] || !memcmp(s_sram, s_sram_saved, SRAM_SIZE)) return;
  FILE *f = fopen(s_sram_path, "wb");
  if (!f) return;
  fwrite(s_sram, 1, SRAM_SIZE, f);
  fclose(f);
  memcpy(s_sram_saved, s_sram, SRAM_SIZE);
}

/* ── Scripted input (the same commands as the recompilation's --script):
 *   wait N, press <button[+button]> N, dump <tag>, poke <addr> <hex>,
 *   until <addr> ==|!= <value> [timeout], turbo on|off, quit,
 *   mouse <x> <y> [left|right|up]: the pointer on the field (mouse controls),
 *   bag [frames]: the crop bag's key ─────────── */
static void state_save_file(int slot);
static void zoom_step(int dir);
typedef struct {
  enum { S_PRESS, S_DUMP, S_POKE, S_UNTIL, S_QUIT, S_NOP, S_MOUSE, S_BAG, S_SAVE, S_LOAD, S_PAUSE, S_SUITOR, S_ZOOM, S_GOTO, S_TALK } kind;
  uint16_t mask; int hold, wait;
  uint32_t addr; uint8_t bytes[64]; int nbytes;
  bool ne; uint16_t value; int width, timeout, waited;
  char tag[64];
} Step;
static Step *s_steps; static int s_nsteps, s_step, s_phase, s_count;

static uint16_t button(const char *name)
{
  static const struct { const char *n; uint16_t m; } T_[] = {
    { "start", B_START }, { "select", B_SELECT }, { "up", B_UP }, { "down", B_DOWN },
    { "left", B_LEFT }, { "right", B_RIGHT }, { "a", B_A }, { "b", B_B },
    { "x", B_X }, { "y", B_Y }, { "l", B_L }, { "r", B_R } };
  uint16_t m = 0;
  char buf[128]; snprintf(buf, sizeof buf, "%s", name);
  for (char *p = strtok(buf, "+,|"); p; p = strtok(NULL, "+,|"))
    for (size_t i = 0; i < sizeof T_ / sizeof T_[0]; i++) if (!strcmp(p, T_[i].n)) m |= T_[i].m;
  return m;
}
static void script_load(const char *path)
{
  FILE *f = fopen(path, "r");
  if (!f) { fprintf(stderr, "script: cannot open %s\n", path); exit(2); }
  char line[512]; int pending = 0, cap = 0;
  while (fgets(line, sizeof line, f)) {
    char cmd[32] = "", a1[128] = "", a2[128] = "", a3[64] = ""; int n = 0;
    n = sscanf(line, "%31s %127s %127s %63s", cmd, a1, a2, a3);
    if (n < 1 || cmd[0] == '#') continue;
    if (!strcmp(cmd, "wait")) { pending += atoi(a1); continue; }
    if (s_nsteps == cap) { cap = cap ? cap * 2 : 64; s_steps = realloc(s_steps, cap * sizeof *s_steps); }
    Step *e = &s_steps[s_nsteps]; memset(e, 0, sizeof *e);
    e->wait = pending; pending = 0;
    if (!strcmp(cmd, "press")) { e->kind = S_PRESS; e->mask = button(a1); e->hold = n >= 3 ? atoi(a2) : 1; }
    else if (!strcmp(cmd, "dump")) { e->kind = S_DUMP; snprintf(e->tag, sizeof e->tag, "%s", a1); }
    else if (!strcmp(cmd, "quit")) e->kind = S_QUIT;
    else if (!strcmp(cmd, "bag")) { e->kind = S_BAG; e->value = (uint16_t)(n >= 2 ? atoi(a1) : 3); }
    else if (!strcmp(cmd, "save")) { e->kind = S_SAVE; e->value = (uint16_t)atoi(a1); }
    else if (!strcmp(cmd, "load")) { e->kind = S_LOAD; e->value = (uint16_t)atoi(a1); }
    else if (!strcmp(cmd, "pause")) e->kind = S_PAUSE;
    else if (!strcmp(cmd, "zoom")) { e->kind = S_ZOOM; e->nbytes = atoi(a1); }   /* tests: zoom 1 | -1: the + or the - key */
    else if (!strcmp(cmd, "talk")) { e->kind = S_TALK; e->timeout = n >= 2 ? atoi(a1) : 3000; }   /* tests: A through every box until none is open */
    else if (!strcmp(cmd, "approach")) {           /* tests: approach <x> <y>: to a free side of someone there, facing him */
      e->kind = S_GOTO; e->addr = (uint32_t)atoi(a1); e->value = (uint16_t)atoi(a2); e->width = -1;
      e->timeout = 1200; e->nbytes = n >= 4 ? atoi(a3) : 20;   /* how far from him (across a counter: more) */
    }
    else if (!strcmp(cmd, "approachn")) {          /* tests: approachn <slot hex> [dist]: to whoever is in that slot, where he is now */
      e->kind = S_GOTO; e->addr = (uint32_t)strtoul(a1, NULL, 16); e->value = (uint16_t)e->addr; e->width = -2;
      e->timeout = 1200; e->nbytes = n >= 3 ? atoi(a2) : 20; e->ne = true;
    }
    else if (!strcmp(cmd, "approachsp")) {         /* tests: approachsp <sprite from> <to> [dist] (hex): to whoever shows one of those, where he is now */
      e->kind = S_GOTO; e->addr = (uint32_t)strtoul(a1, NULL, 16); e->value = (uint16_t)strtoul(a2, NULL, 16); e->width = -2;
      e->timeout = 1200; e->nbytes = n >= 4 ? atoi(a3) : 20;
    }
    else if (!strcmp(cmd, "goto")) {               /* tests: goto <x> <y> [timeout]: walk there (the map's pixels) */
      e->kind = S_GOTO; e->addr = (uint32_t)atoi(a1); e->value = (uint16_t)atoi(a2);
      e->timeout = n >= 4 ? atoi(a3) : 1200;
    }
    else if (!strcmp(cmd, "suitor")) {             /* tests: suitor <who 0-4> <love> | suitor events <hex> | suitor wed <hex> | suitor bag <item hex> | suitor bagshow | suitor goddess <flags hex> | suitor ghearts <n> | suitor gday <n> | suitor show */
      e->kind = S_SUITOR;
      e->addr = !strcmp(a1, "events") ? 100 : !strcmp(a1, "wed") ? 101 : !strcmp(a1, "show") ? 102 : !strcmp(a1, "bag") ? 103 : !strcmp(a1, "goddess") ? 104 : !strcmp(a1, "ghearts") ? 105 : !strcmp(a1, "gday") ? 106 : !strcmp(a1, "bagshow") ? 107 : (uint32_t)atoi(a1);
      e->value = (uint16_t)strtoul(a2, NULL, e->addr >= 100 && e->addr < 105 ? 16 : 10);
    }          /* --script-menus: the pause menu, as M opens it */
    else if (!strcmp(cmd, "mouse")) {
      e->kind = S_MOUSE; e->addr = (uint32_t)atoi(a1); e->value = (uint16_t)atoi(a2);
      e->width = !strcmp(a3, "left") ? 1 : !strcmp(a3, "right") ? 2 : !strcmp(a3, "up") ? -1 : 0;
    }
    else if (!strcmp(cmd, "turbo")) e->kind = S_NOP;
    else if (!strcmp(cmd, "poke")) {
      e->kind = S_POKE; e->addr = (uint32_t)strtoul(a1, NULL, 16); e->hold = 1;
      for (size_t i = 0; a2[2 * i] && a2[2 * i + 1] && i < sizeof e->bytes; i++) {
        char h[3] = { a2[2 * i], a2[2 * i + 1], 0 };
        e->bytes[e->nbytes++] = (uint8_t)strtoul(h, NULL, 16);
      }
    } else if (!strcmp(cmd, "until") || !strcmp(cmd, "until16")) {
      e->kind = S_UNTIL; e->width = cmd[5] ? 2 : 1;
      e->addr = (uint32_t)strtoul(a1, NULL, 16); e->ne = a2[0] == '!';
      e->value = (uint16_t)strtoul(a3, NULL, 16); e->timeout = 36000;
      if (sscanf(line, "%*s %*s %*s %*s %d", &e->timeout) != 1) e->timeout = 36000;
    } else { fprintf(stderr, "script: unknown command %s\n", cmd); continue; }
    s_nsteps++;
  }
  fclose(f);
  s_step = 0; s_phase = 1; s_count = s_nsteps ? s_steps[0].wait : 0;
}
static const uint8_t *s_script_menu_px;
static void flatten(void);
static void dump(const char *tag)
{
  char path[1200];
  flatten();
  if (s_layers && getenv("HM_DUMP_LAYERS")) {      /* tests: the map's own picture, and the game's screen place of its first pixel */
    const ModsView *v = mods_view();
    snprintf(path, sizeof path, "%s%s%s.map.ppm", s_dump_dir, *s_dump_dir ? "/" : "", tag);
    FILE *m = fopen(path, "wb");
    if (m) {
      fprintf(m, "P6\n# %d %d %d %d %d %d\n%d %d\n255\n", mods_ws_shift(NULL) - (v->w - 256) / 2, v->y0, v->l, v->r, v->top, v->bottom, v->w, v->h);
      for (int i = 0; i < v->w * v->h; i++) { uint8_t c[3] = { (uint8_t)(s_map[i] >> 16), (uint8_t)(s_map[i] >> 8), (uint8_t)s_map[i] }; fwrite(c, 1, 3, m); }
      fclose(m);
    }
  }
  const uint8_t *px = s_script_menu_px ? s_script_menu_px : s_pixels;   /* a menu up (--script-menus): its picture */
  snprintf(path, sizeof path, "%s%s%s.fb.bgrx", s_dump_dir, *s_dump_dir ? "/" : "", tag);
  FILE *f = fopen(path, "wb"); if (f) { fwrite(px, 1, (size_t)s_fw * H * 4, f); fclose(f); }
  snprintf(path, sizeof path, "%s%s%s.wram", s_dump_dir, *s_dump_dir ? "/" : "", tag);
  f = fopen(path, "wb"); if (f) { fwrite(g_ram, 1, sizeof g_ram, f); fclose(f); }
  snprintf(path, sizeof path, "%s%s%s.fb.ppm", s_dump_dir, *s_dump_dir ? "/" : "", tag);
  f = fopen(path, "wb");
  if (f) {
    fprintf(f, "P6\n%d %d\n255\n", s_fw, H);
    for (int i = 0; i < s_fw * H; i++) { uint8_t rgb[3] = { px[4 * i + 2], px[4 * i + 1], px[4 * i] }; fwrite(rgb, 1, 3, f); }
    fclose(f);
  }
  if (getenv("HM_DUMP_VRAM")) {                    /* tests: the picture chip's memories */
    extern void native_dump_ppu(FILE *f);
    snprintf(path, sizeof path, "%s%s%s.ppu", s_dump_dir, *s_dump_dir ? "/" : "", tag);
    f = fopen(path, "wb");
    if (f) { native_dump_ppu(f); fclose(f); }
  }
  fprintf(stderr, "script f=%llu dump %s\n", (unsigned long long)s_frame, tag);
}
/* tests: goto's way, round the fences and the people (as suitors.c sees the
 * ground: the tile's property, the doors' tiles left alone) */
static bool goto_free_point(int x, int y)
{
  uint8_t c = g_ram[HM_MAP_WIDTH]; int w = c == 1 ? 16 : c == 2 ? 32 : 64;
  int tx = x >> 4, ty = y >> 4;
  if (x < 8 || y < 8 || tx >= w || ty >= 64) return false;
  uint8_t t = g_ram[HM_MAP_TILES + ty * w + tx];
  uint32_t props = (uint32_t)(g_ram[HM_TILE_PROPS] | g_ram[HM_TILE_PROPS + 1] << 8 | g_ram[HM_TILE_PROPS_BANK] << 16);
  return !(hm_bus_rd8(g_ram, props + 4u * t + 2) & 0x1F);
}
static bool goto_free(int x, int y, int gx, int gy)
{
  if (!(goto_free_point(x - 7, y) && goto_free_point(x + 7, y) && goto_free_point(x - 7, y - 6) && goto_free_point(x + 7, y - 6))) return false;
  if (abs(x - gx) <= 4 && abs(y - gy) <= 4) return true;
  for (int n = 1; n < 0x20; n++) {                       /* the people */
    uint32_t at = 0xB586 + 0x40u * n;
    if (!g_ram[at] || !(g_ram[at + 1] & 1)) continue;
    int sx = g_ram[at + 0x1A] | g_ram[at + 0x1B] << 8, sy = g_ram[at + 0x1C] | g_ram[at + 0x1D] << 8;
    if (abs(sx - x) < 16 && abs(sy - y) < 14) return false;
  }
  return true;
}
enum { GW = 128, GH = 128 };
static uint8_t s_goto_blocked[GW * GH]; static int s_goto_map = -1, s_goto_next = -1;   /* cells found blocked by walking into them */
static uint16_t goto_pad(int px, int py, int gx, int gy)
{
  if (g_ram[HM_MAP_ID] != s_goto_map) { s_goto_map = g_ram[HM_MAP_ID]; memset(s_goto_blocked, 0, sizeof s_goto_blocked); }
  static int8_t from[GW * GH];
  static int q[GW * GH];
  int ox = gx % 8, oy = gy % 8;                           /* the grid: through the goal, 8 pixels apart */
  int sx = (px - ox + 4) / 8, sy = (py - oy + 4) / 8, tx = (gx - ox) / 8, ty = (gy - oy) / 8;
  if (sx < 0 || sy < 0 || sx >= GW || sy >= GH || tx >= GW || ty >= GH) return 0;
  memset(from, -1, sizeof from);
  int head = 0, tail = 0, goal = ty * GW + tx;
  from[goal] = 4; q[tail++] = goal;                       /* from the goal back to the player */
  static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  int start = sy * GW + sx;
  while (head < tail && from[start] < 0) {
    int c = q[head++], cx = c % GW, cy = c / GW;
    for (int k = 0; k < 4; k++) {
      int nx = cx + D[k][0], ny = cy + D[k][1];
      if (nx < 0 || ny < 0 || nx >= GW || ny >= GH) continue;
      int nc = ny * GW + nx;
      if (from[nc] >= 0) continue;
      if (nc != start && (s_goto_blocked[nc] || !goto_free(nx * 8 + ox, ny * 8 + oy, gx, gy))) continue;
      from[nc] = (int8_t)k; q[tail++] = nc;
    }
  }
  int wx, wy;
  if (from[start] < 0 || from[start] == 4) { wx = gx; wy = gy; }   /* no way found: straight */
  else {
    int k = from[start];                                    /* the next cell: back the way it was reached */
    int cx = sx - D[k][0], cy = sy - D[k][1];
    wx = cx * 8 + ox; wy = cy * 8 + oy;
    int ax = sx * 8 + ox, ay = sy * 8 + oy;                 /* first onto the grid */
    if (abs(px - ax) > 3 && D[k][0] == 0) { wx = ax; wy = py; }
    if (abs(py - ay) > 3 && D[k][1] == 0) { wy = ay; wx = px; }
  }
  int dx = wx - px, dy = wy - py;
  uint16_t m = 0;
  if (abs(dx) >= abs(dy) && dx) m = dx > 0 ? B_RIGHT : B_LEFT;
  else if (dy) m = dy > 0 ? B_DOWN : B_UP;
  /* the cell that way: the one found blocked if the player does not move */
  int bx = sx + (m == B_RIGHT) - (m == B_LEFT), by = sy + (m == B_DOWN) - (m == B_UP);
  s_goto_next = (m && bx >= 0 && by >= 0 && bx < GW && by < GH && by * GW + bx != start) ? by * GW + bx : -1;
  return m;
}
static uint16_t script_tick(void)
{
  for (;;) {
    if (s_step >= s_nsteps) return 0;
    Step *e = &s_steps[s_step];
    if (s_phase == 1) {
      if (s_count > 0) { s_count--; return 0; }
      s_phase = 0; s_count = e->hold;
    }
    if (e->kind == S_DUMP || e->kind == S_QUIT || e->kind == S_UNTIL || e->kind == S_NOP || e->kind == S_MOUSE || e->kind == S_BAG || e->kind == S_SAVE || e->kind == S_LOAD || e->kind == S_PAUSE || e->kind == S_ZOOM || e->kind == S_SUITOR) {
      if (e->kind == S_UNTIL) {
        uint16_t v = g_ram[e->addr];
        if (e->width == 2) v |= (uint16_t)(g_ram[e->addr + 1] << 8);
        if ((v == e->value) == e->ne) {
          if (++e->waited > e->timeout) { fprintf(stderr, "script: until %05X timed out\n", e->addr); s_quit = true; }
          return 0;
        }
      }
      if (e->kind == S_DUMP) dump(e->tag);
      if (e->kind == S_BAG) s_script_bag = e->value;
      if (e->kind == S_SAVE) state_save_file((int)e->value);
      if (e->kind == S_LOAD) s_load_slot = (int)e->value;   /* loaded at the frame's end, as the menu's Load */
      if (e->kind == S_PAUSE) s_script_pause = true;
      if (e->kind == S_ZOOM) zoom_step(e->nbytes);
      if (e->kind == S_SUITOR) {
        if (e->addr == 102) fprintf(stderr, "script f=%llu suitors love %u %u %u %u %u events %02X wed %02X goddess %02X hearts %u day %u\n", (unsigned long long)s_frame,
                                    g_hm_suitor[0] & 0x3FF, g_hm_suitor[1] & 0x3FF, g_hm_suitor[2] & 0x3FF, g_hm_suitor[3] & 0x3FF, g_hm_suitor[4] & 0x3FF, g_hm_suitor_events, g_hm_suitor_wed, g_hm_goddess_flags, g_hm_goddess_hearts, g_hm_goddess_day);
        else if (e->addr == 100) g_hm_suitor_events = (uint8_t)e->value;
        else if (e->addr == 101) g_hm_suitor_wed = (uint8_t)e->value;
        else if (e->addr == 104) { g_hm_goddess_flags = (uint8_t)e->value; g_hm_goddess_hearts = 1000; }   /* the Goddess: her flags, her ten hearts */
        else if (e->addr == 105) g_hm_goddess_hearts = e->value;   /* the Goddess's hearts alone */
        else if (e->addr == 106) g_hm_goddess_day = e->value;      /* her day (the last offering, the proposal) */
        else if (e->addr == 103) mods_bag_add((uint8_t)e->value);   /* into the crop bag ("bag" takes it out) */
        else if (e->addr == 107) { fprintf(stderr, "script f=%llu bag", (unsigned long long)s_frame); for (int i = 0; i < 9; i++) fprintf(stderr, " %02X:%u", g_hm_bag[i], g_hm_bag_n[i]); fprintf(stderr, "\n"); }   /* what is in the crop bag */
        else if (e->addr < HM_SUITORS) g_hm_suitor[e->addr] = (uint16_t)((g_hm_suitor[e->addr] & ~0x3FF) | (e->value & 0x3FF));
        else fprintf(stderr, "script f=%llu suitor %u = %u\n", (unsigned long long)s_frame, (unsigned)e->addr, (unsigned)e->value);
      }
      if (e->kind == S_MOUSE) {
        if (e->width < 0) mods_mouse((int)e->addr, e->value, 1, false);
        else mods_mouse((int)e->addr, e->value, e->width, e->width != 0);
      }
      if (e->kind == S_QUIT) { fprintf(stderr, "script f=%llu quit\n", (unsigned long long)s_frame); s_quit = true; }
      if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; }
      if (s_quit) return 0;
      continue;
    }
    if (e->kind == S_TALK) {                       /* a box up (the game's, or a dialog of the host's): A every 12 frames */
      bool box = s_script_menu_px || (g_ram[0x11F5B] & 0x40) || g_ram[0x19A] != 1;
      if (box) e->width = 0; else e->width++;
      if (e->width > 150 || ++e->waited > e->timeout) {   /* (a scene may wait a while between boxes) */
        if (e->waited > e->timeout) fprintf(stderr, "script f=%llu talk: timed out\n", (unsigned long long)s_frame);
        if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; }
        return 0;
      }
      return box && e->waited % 12 < 2 ? B_A : 0;
    }
    if (e->kind == S_GOTO) {                       /* x first, then y; stuck a while: the other way round */
      if (s_script_menu_px) { if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; } return 0; }   /* a dialog came up on the way: the walk is over */
      int px = g_ram[0xD6] | g_ram[0xD7] << 8, py = g_ram[0xD8] | g_ram[0xD9] << 8;
      if (e->width == -2) {                        /* approachsp: the one showing that picture, where he is */
        int found = 0;
        for (int n = 0; n < 0x20 && !found; n++) {
          uint32_t at = 0xB586 + 0x40u * (uint32_t)n;
          int sp = g_ram[at + 0x16] | g_ram[at + 0x17] << 8;
          if (g_ram[at] && (e->ne ? n == (int)e->addr : (sp >= (int)e->addr && sp <= (int)e->value))) {
            e->addr = (uint32_t)(g_ram[at + 0x1A] | g_ram[at + 0x1B] << 8); e->value = (uint16_t)(g_ram[at + 0x1C] | g_ram[at + 0x1D] << 8);
            e->width = -1; found = 1;
          }
        }
        if (!found) { fprintf(stderr, "script f=%llu approachsp: nobody\n", (unsigned long long)s_frame); if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; } return 0; }
      }
      if (e->width == -1) {                        /* approach: the side to stand on, the nearest free one */
        int r = e->nbytes;
        const int side[4][3] = { { 0, r, B_UP }, { 0, -r, B_DOWN }, { -r, 0, B_RIGHT }, { r, 0, B_LEFT } };
        int best = -1, bd = 1 << 30;
        for (int k = 0; k < 4; k++) {
          int sx = (int)e->addr + side[k][0], sy = (int)e->value + side[k][1];
          if (!goto_free(sx, sy, -100, -100)) continue;
          int d = abs(sx - px) + abs(sy - py);
          if (d < bd) { bd = d; best = k; }
        }
        if (best < 0) best = 0;
        e->addr += side[best][0]; e->value = (uint16_t)(e->value + side[best][1]); e->width = side[best][2];
      }
      int dx = (int)e->addr - px, dy = (int)e->value - py;
      if (e->width > 0 && e->hold < 0) {           /* there: facing him, a few frames */
        if (++e->hold > -1) { if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; } return 0; }
        return (uint16_t)e->width;
      }
      if (e->width > 0 && ((abs(dx) <= 1 && abs(dy) <= 1) || e->waited + 1 > e->timeout)) { if (e->waited + 1 > e->timeout) fprintf(stderr, "script f=%llu approach: stopped at %d %d\n", (unsigned long long)s_frame, px, py); e->hold = -2; e->waited++; return 0; }
      if ((abs(dx) <= 1 && abs(dy) <= 1) || ++e->waited > e->timeout) {
        if (e->waited > e->timeout) fprintf(stderr, "script f=%llu goto %u %u: stopped at %d %d\n", (unsigned long long)s_frame, (unsigned)e->addr, (unsigned)e->value, px, py);
        if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; }
        return 0;
      }
      static int lx, ly, still, side_step; static uint16_t side_dir;
      if (px == lx && py == ly) still++; else still = 0;
      lx = px; ly = py;
      if (side_step > 0) { side_step--; return side_dir; }
      if (still > 12) {                            /* stuck: that cell is not free (flowers...): round it */
        still = 0;
        if (s_goto_next >= 0) { s_goto_blocked[s_goto_next] = 1; s_goto_next = -1; }
        else {
          static int turn; static const uint16_t dirs[4] = { B_UP, B_LEFT, B_DOWN, B_RIGHT };
          side_step = 16; side_dir = dirs[turn++ & 3];
          return side_dir;
        }
      }
      if (e->waited <= 1) memset(s_goto_blocked, 0, sizeof s_goto_blocked);   /* a new walk: what was learned may be people since gone */
      uint16_t m = goto_pad(px, py, (int)e->addr, (int)e->value);
      if (getenv("HM_GOTO_DEBUG") && *getenv("HM_GOTO_DEBUG") && e->waited % 20 == 0) fprintf(stderr, "goto %u %u at %d %d pad %04X\n", (unsigned)e->addr, (unsigned)e->value, px, py, m);
      return m ? m : (abs(dx) > abs(dy) ? (dx > 0 ? B_RIGHT : B_LEFT) : (dy > 0 ? B_DOWN : B_UP));
    }
    if (s_count > 0) {
      s_count--;
      if (e->kind == S_POKE) { memcpy(g_ram + e->addr, e->bytes, e->nbytes); return 0; }
      return e->mask;
    }
    if (++s_step < s_nsteps) { s_phase = 1; s_count = s_steps[s_step].wait; }
    return 0;
  }
}

/* ── Messages over the picture ─────────────────────────────────────────── */
void host_toast(const char *text)
{
  snprintf(s_toast, sizeof s_toast, "%s", text);
  s_toast_until = SDL_GetTicks() + 2500;
  fprintf(stderr, "%s\n", text);
}
static bool toast_on(void) { return s_toast[0] && SDL_GetTicks() < s_toast_until; }
static void draw_toast(uint32_t *px, int w)
{
  ui_target(px, w, H);
  int tw = ui_text_w(UI_BODY, s_toast) + 24;
  if (tw > w - 8) tw = w - 8;
  int x = (w - tw) / 2;
  ui_frame(x, 4, tw, 24, C_PAPER);
  ui_text(UI_BODY, x + 12, 20, s_toast, C_INK);
}

/* ── The gamepads ─────────────────────────────────────────────────────── */
int host_gamepad_count(void)
{
  int n = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&n);
  SDL_free(ids);
  return n;
}
const char *host_gamepad_name(int i)
{
  static char names[8][96];
  int n = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&n);
  const char *r = "?";
  if (ids && i >= 0 && i < n && i < 8) {
    const char *nm = SDL_GetGamepadNameForID(ids[i]);
    snprintf(names[i], sizeof names[i], "%s", nm ? nm : "?");
    r = names[i];
  }
  SDL_free(ids);
  return r;
}
int host_gamepad_current(void)
{
  if (!s_gamepad) return -1;
  int n = 0, cur = -1;
  SDL_JoystickID *ids = SDL_GetGamepads(&n);
  for (int i = 0; ids && i < n; i++) if (ids[i] == SDL_GetGamepadID(s_gamepad)) cur = i;
  SDL_free(ids);
  return cur;
}
void host_gamepad_select(int i)
{
  int n = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&n);
  if (ids && i >= 0 && i < n) {
    if (s_gamepad) SDL_CloseGamepad(s_gamepad);
    s_gamepad = SDL_OpenGamepad(ids[i]);
  }
  SDL_free(ids);
}
bool host_gamepad_down(SDL_GamepadButton b) { return s_gamepad && SDL_GetGamepadButton(s_gamepad, b); }
const char *host_gamepad_label(SDL_GamepadButton b)
{
  if (b <= SDL_GAMEPAD_BUTTON_NORTH && s_gamepad) {
    switch (SDL_GetGamepadButtonLabel(s_gamepad, b)) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
    case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return T("Cross");
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return T("Circle");
    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return T("Square");
    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return T("Triangle");
    default: break;
    }
  }
  switch (b) {
  case SDL_GAMEPAD_BUTTON_SOUTH: return T("Bottom button");
  case SDL_GAMEPAD_BUTTON_EAST: return T("Right button");
  case SDL_GAMEPAD_BUTTON_WEST: return T("Left button");
  case SDL_GAMEPAD_BUTTON_NORTH: return T("Top button");
  case SDL_GAMEPAD_BUTTON_BACK: return "Back / Select";
  case SDL_GAMEPAD_BUTTON_GUIDE: return T("Guide");
  case SDL_GAMEPAD_BUTTON_START: return "Start";
  case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "L3";
  case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "R3";
  case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "LB / L1";
  case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "RB / R1";
  case SDL_GAMEPAD_BUTTON_DPAD_UP: return T("D-pad up");
  case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return T("D-pad down");
  case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return T("D-pad left");
  case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return T("D-pad right");
  case SDL_GAMEPAD_BUTTON_MISC1: return "Share";
  case SDL_GAMEPAD_BUTTON_TOUCHPAD: return "Touchpad";
  case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1: return "P1";
  case SDL_GAMEPAD_BUTTON_LEFT_PADDLE1: return "P2";
  case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2: return "P3";
  case SDL_GAMEPAD_BUTTON_LEFT_PADDLE2: return "P4";
  default: return "?";
  }
}
static bool pad_bound(SDL_GamepadButton b)
{
  for (int i = 0; i < NBUTTONS; i++) if (g_cfg.pad[i] == b) return true;
  return false;
}

/* ── The pads ─────────────────────────────────────────────────────────── */
static uint16_t read_pad(void)
{
  const bool *k = SDL_GetKeyboardState(NULL);
  uint16_t m = 0;
  for (int i = 0; i < NBUTTONS; i++)
    if (g_cfg.keys[i] != SDL_SCANCODE_UNKNOWN && k[g_cfg.keys[i]]) m |= kButtons[i].mask;
  bool fast = k[SDL_SCANCODE_TAB];
  if (s_gamepad) {
    for (int i = 0; i < NBUTTONS; i++)
      if (g_cfg.pad[i] != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(s_gamepad, g_cfg.pad[i])) m |= kButtons[i].mask;
    int16_t lx = SDL_GetGamepadAxis(s_gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    int16_t ly = SDL_GetGamepadAxis(s_gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    if (lx < -16000) m |= B_LEFT;
    if (lx > 16000) m |= B_RIGHT;
    if (ly < -16000) m |= B_UP;
    if (ly > 16000) m |= B_DOWN;
    if (SDL_GetGamepadAxis(s_gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000) fast = true;
  }
  s_bag_key = k[SDL_SCANCODE_Q] || (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)) ||
              (s_gamepad && SDL_GetGamepadAxis(s_gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 12000);
  /* the controls on the screen (touch.c): they hide when keys or a pad are used */
  touch_input_seen(m | (fast ? 1 : 0) | (s_bag_key ? 1 : 0));
  m |= touch_pad();
  fast = fast || touch_fast();
  s_bag_key = s_bag_key || touch_bag();
  s_fast = fast;
  /* never both ways at once */
  if ((m & (B_LEFT | B_RIGHT)) == (B_LEFT | B_RIGHT)) m &= (uint16_t)~(B_LEFT | B_RIGHT);
  if ((m & (B_UP | B_DOWN)) == (B_UP | B_DOWN)) m &= (uint16_t)~(B_UP | B_DOWN);
  return m;
}

static void gamepad_event(const SDL_Event *ev)
{
  if (ev->type == SDL_EVENT_GAMEPAD_ADDED) {
    if (!s_gamepad) {
      s_gamepad = SDL_OpenGamepad(ev->gdevice.which);
      if (s_gamepad) {
        char t[160]; snprintf(t, sizeof t, "%s %s", T("Gamepad connected:"), SDL_GetGamepadName(s_gamepad));
        host_toast(t);
      }
    }
  } else if (ev->type == SDL_EVENT_GAMEPAD_REMOVED) {
    if (s_gamepad && SDL_GetGamepadID(s_gamepad) == ev->gdevice.which) {
      SDL_CloseGamepad(s_gamepad); s_gamepad = NULL;
      host_toast(T("Gamepad disconnected."));
      int n = 0;
      SDL_JoystickID *ids = SDL_GetGamepads(&n);
      if (ids && n) s_gamepad = SDL_OpenGamepad(ids[0]);
      SDL_free(ids);
    }
  }
}

static void toggle_fullscreen(void)
{
  g_cfg.fullscreen = !g_cfg.fullscreen;
  host_apply_video();
  config_save();
}

/* the pointer over the game (mouse controls, mods.c): window -> field */
static void game_mouse(float mx, float my, int button, bool down)
{
  if (!s_mods || !g_cfg.mouse || s_dst.w <= 0) return;
  if (mx < 0) { mods_mouse(-1, -1, 0, false); return; }      /* a finger lifted a while ago */
  float rx = mx, ry = my;
  SDL_RenderCoordinatesFromWindow(s_renderer, mx, my, &rx, &ry);
  float cx = (rx - s_dst.x) * s_fw / s_dst.w, cy = (ry - s_dst.y) * H / s_dst.h;
  bool in = cx >= 0 && cy >= 0 && cx < s_fw && cy < H;
  if (in && s_layers && s_map_dst.w > 0) {          /* on the map's own picture */
    const ModsView *v = mods_view();
    cx = (rx - s_map_dst.x) * v->w / s_map_dst.w; cy = (ry - s_map_dst.y) * v->h / s_map_dst.h;
    in = cx >= 0 && cy >= 0 && cx < v->w && cy < v->h;
  }
  mods_mouse(in ? (int)cx : -1, in ? (int)cy : -1, button, down);
}
/* the camera's zoom, one step nearer or farther (- and +, Ctrl and the wheel):
 * indoors, or in this place, its own (mods_zoom_setting) */
static void zoom_step(int dir)
{
  if (!s_mods) return;
  int *zoom = mods_zoom_setting(), was = mods_zoom(), i = 0;
  if (dir > 0) { while (i < ZOOMS - 1 && kZooms[i] <= was) i++; }
  else { i = ZOOMS - 1; while (i > 0 && kZooms[i] >= was) i--; }
  if (was != kZooms[i]) { *zoom = kZooms[i]; host_apply_video(); config_save(); }
  const char *whose = zoom == &g_cfg.zoom ? "Camera zoom" : zoom == &g_cfg.zoom_indoors ? "Indoor zoom" : kPlaceZooms[zoom - g_cfg.place_zoom];
  char t[64]; snprintf(t, sizeof t, "%s: %d%%", T(whose), kZooms[i]);
  host_toast(t);
}
static bool key_bound(SDL_Scancode k)
{
  for (int i = 0; i < NBUTTONS; i++) if (g_cfg.keys[i] == k) return true;
  return false;
}
static void poll_events(void)
{
  bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;           /* then as each event came: it may be up again by the end of them */
  static float wheel;                                             /* a touchpad moves it by parts of a step */
  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    switch (ev.type) {
    case SDL_EVENT_QUIT: s_quit = true; break;
    case SDL_EVENT_KEY_UP: ctrl = (ev.key.mod & SDL_KMOD_CTRL) != 0; break;
    case SDL_EVENT_KEY_DOWN: {
      ctrl = (ev.key.mod & SDL_KMOD_CTRL) != 0;
      SDL_Keycode k = ev.key.key;
      if (ev.key.repeat) break;
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK) s_want_launcher = true;   /* Android: the back button */
      else if (k == SDLK_F11 || (k == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT))) toggle_fullscreen();
      else if ((k == SDLK_MINUS || k == SDLK_KP_MINUS || k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) && !key_bound(ev.key.scancode))
        zoom_step(k == SDLK_MINUS || k == SDLK_KP_MINUS ? -1 : 1);
      else if (k == SDLK_M) {
        if (!key_bound(SDL_SCANCODE_M)) s_want_pause = true;
      } else if (k >= SDLK_F1 && k <= SDLK_F10) {
        int slot = (int)(k - SDLK_F1) + 1;
        if (ev.key.mod & SDL_KMOD_SHIFT) s_save_slot = slot; else s_load_slot = slot;
      }
      break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
      if (s_gamepad && ev.gbutton.which == SDL_GetGamepadID(s_gamepad)) {
        SDL_GamepadButton b = (SDL_GamepadButton)ev.gbutton.button;
        if ((b == SDL_GAMEPAD_BUTTON_LEFT_STICK || b == SDL_GAMEPAD_BUTTON_GUIDE) && !pad_bound(b)) s_want_launcher = true;
        if (b == SDL_GAMEPAD_BUTTON_RIGHT_STICK && !pad_bound(b)) s_want_pause = true;
      }
      break;
    case SDL_EVENT_GAMEPAD_ADDED: case SDL_EVENT_GAMEPAD_REMOVED: gamepad_event(&ev); break;
    case SDL_EVENT_MOUSE_MOTION:
      if (ev.motion.which == SDL_TOUCH_MOUSEID) break;           /* a finger: touch.c has it */
      game_mouse(ev.motion.x, ev.motion.y, 0, false); break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
      if (ev.button.which == SDL_TOUCH_MOUSEID) break;
      game_mouse(ev.button.x, ev.button.y, ev.button.button == SDL_BUTTON_LEFT ? 1 : ev.button.button == SDL_BUTTON_RIGHT ? 2 : 0,
                 ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
      break;
    case SDL_EVENT_MOUSE_WHEEL:                                    /* with Ctrl, as in a browser */
      if (!ctrl || wheel * ev.wheel.y < 0) wheel = 0;            /* the other way: from the start */
      if (ctrl) wheel += ev.wheel.y;
      for (; wheel >= 1; wheel -= 1) zoom_step(1);
      for (; wheel <= -1; wheel += 1) zoom_step(-1);
      break;
    case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: {
      int ww = 0, wh = 0, ow = 0, oh = 0;
      SDL_GetWindowSize(s_window, &ww, &wh);
      SDL_GetCurrentRenderOutputSize(s_renderer, &ow, &oh);
      touch_event(&ev, ww, wh, ow, oh, s_dst);
      break;
    }
    case SDL_EVENT_WILL_ENTER_BACKGROUND: case SDL_EVENT_TERMINATING: case SDL_EVENT_LOW_MEMORY:
      sram_save();                                                 /* a phone may close us any time now */
      break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: if (s_mods) mods_mouse(-1, -1, 0, false); break;
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED: host_apply_video(); break;   /* another screen, maybe another shape */
    default: break;
    }
  }
}

/* ── The picture on the window ────────────────────────────────────────────
 * Sharp (the default): first enlarged by a whole number with square
 * pixels (nearest), then to the window's size smoothly. A plain nearest
 * scale to a size that is not a whole multiple (full screen, a maximized
 * window) makes some rows and columns of pixels wider than others, and
 * fine patterns (the town's bricks and roofs) shimmer as they scroll; this
 * keeps them steady and sharp. Exact pixels: whole multiples only. */
static bool s_in_menu;                    /* a menu is up: no controls over it */
/* tests without a screen: HM_SHOT_AT=frame[,frame...] and HM_SHOT_DIR=dir
 * keep the whole window's picture (shot<frame>.ppm); HM_SECOND_SHOT likewise
 * the second screen's menu (second<frame>.ppm) */
static bool frame_listed(const char *env)
{
  const char *e = getenv(env);
  for (; e && *e; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) if (atol(e) == (long)s_frame) return true;
  return false;
}
/* HM_RECORD=file: every picture the window shows, raw RGB (its size), and
 * HM_RECORD2=file: the second screen's (256 x 224), for making videos */
static void test_record(void)
{
  static FILE *f; static bool init;
  if (!init) { init = true; const char *p = getenv("HM_RECORD"); if (p) f = fopen(p, "wb"); }
  if (!f) return;
  SDL_Surface *sf = SDL_RenderReadPixels(s_renderer, NULL);
  SDL_Surface *rgb = sf ? SDL_ConvertSurface(sf, SDL_PIXELFORMAT_RGB24) : NULL;
  if (rgb) for (int y = 0; y < rgb->h; y++) fwrite((uint8_t *)rgb->pixels + y * rgb->pitch, 3, (size_t)rgb->w, f);
  fflush(f);
  SDL_DestroySurface(rgb); SDL_DestroySurface(sf);
}
static void test_record_second(void)
{
  static FILE *f; static bool init;
  if (!init) { init = true; const char *p = getenv("HM_RECORD2"); if (p) f = fopen(p, "wb"); }
  if (!f) return;
  static uint32_t px[256 * 224];
  second_render(px);
  for (int i = 0; i < 256 * 224; i++) { uint8_t c[3] = { (uint8_t)(px[i] >> 16), (uint8_t)(px[i] >> 8), (uint8_t)px[i] }; fwrite(c, 1, 3, f); }
  fflush(f);
}
static void test_shot(void)
{
  test_record();
  const char *dir = getenv("HM_SHOT_DIR");
  if (!dir || !frame_listed("HM_SHOT_AT")) return;
  SDL_Surface *sf = SDL_RenderReadPixels(s_renderer, NULL);
  SDL_Surface *rgb = sf ? SDL_ConvertSurface(sf, SDL_PIXELFORMAT_RGB24) : NULL;
  char path[1200]; snprintf(path, sizeof path, "%s/shot%06ld.ppm", dir, (long)s_frame);
  FILE *f = rgb ? fopen(path, "wb") : NULL;
  if (f) {
    fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
    for (int y = 0; y < rgb->h; y++) fwrite((uint8_t *)rgb->pixels + y * rgb->pitch, 3, (size_t)rgb->w, f);
    fclose(f);
  }
  SDL_DestroySurface(rgb); SDL_DestroySurface(sf);
}
static void test_second_shot(void)
{
  const char *dir = getenv("HM_SHOT_DIR");
  if (!dir || !frame_listed("HM_SECOND_SHOT")) return;
  static uint32_t px[256 * 224];
  second_render(px);
  char path[1200]; snprintf(path, sizeof path, "%s/second%06ld.ppm", dir, (long)s_frame);
  FILE *f = fopen(path, "wb");
  if (!f) return;
  fprintf(f, "P6\n256 224\n255\n");
  for (int i = 0; i < 256 * 224; i++) { uint8_t c[3] = { (uint8_t)(px[i] >> 16), (uint8_t)(px[i] >> 8), (uint8_t)px[i] }; fwrite(c, 1, 3, f); }
  fclose(f);
}
/* HM_TOUCH_AT=frame:x,y,d|m|u[;...] (x, y from 0 to 1 over the window): fingers, for tests */
static void test_touch(void)
{
  const char *e = getenv("HM_TOUCH_AT");
  for (; e && *e; e = strchr(e, ';') ? strchr(e, ';') + 1 : NULL) {
    long fr; float x, y; char a;
    if (sscanf(e, "%ld:%f,%f,%c", &fr, &x, &y, &a) != 4 || fr != (long)s_frame) continue;
    SDL_Event ev; SDL_zero(ev);
    ev.type = a == 'd' ? SDL_EVENT_FINGER_DOWN : a == 'm' ? SDL_EVENT_FINGER_MOTION : SDL_EVENT_FINGER_UP;
    ev.tfinger.touchID = 7; ev.tfinger.fingerID = 1; ev.tfinger.x = x; ev.tfinger.y = y;
    ev.tfinger.windowID = SDL_GetWindowID(s_window);
    SDL_PushEvent(&ev);
  }
}
/* The picture's filter (Options > Filter), drawn over the game as a mask
 * that multiplies it (SDL_BLENDMODE_MOD): scanlines darken the gap between
 * two of the console's rows; CRT adds an aperture grille (red, green and
 * blue columns, one each) and a soft darkening towards the corners. The mask
 * is made once for the picture's size on the screen. */
static SDL_Texture *s_mask;
static int s_mask_w, s_mask_h, s_mask_kind;
static void draw_filter(SDL_FRect dst)
{
  int kind = g_cfg.filter;
  if (kind <= 0 || kind > 2 || dst.h < H) return;
  int mw = (int)(dst.w + 0.5f), mh = (int)(dst.h + 0.5f);
  if (!s_mask || mw != s_mask_w || mh != s_mask_h || kind != s_mask_kind) {
    if (s_mask) SDL_DestroyTexture(s_mask);
    s_mask = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, mw, mh);
    if (!s_mask) return;
    SDL_SetTextureBlendMode(s_mask, SDL_BLENDMODE_MOD);
    SDL_SetTextureScaleMode(s_mask, SDL_SCALEMODE_NEAREST);
    uint32_t *m = malloc((size_t)mw * mh * 4);
    if (!m) { SDL_DestroyTexture(s_mask); s_mask = NULL; return; }
    float rows = dst.h / H;                          /* screen pixels per console row */
    float depth = kind == 2 ? 0.42f : 0.5f;
    if (rows < 2.5f) depth *= (rows - 1.0f) / 1.5f;  /* small pictures: lighter lines, no moiré */
    bool grille = kind == 2 && rows >= 3.0f;
    for (int y = 0; y < mh; y++) {
      float g = (y + 0.5f) * H / dst.h, f = g - SDL_floorf(g);
      float e = SDL_fabsf(f - 0.5f) * 2.0f;           /* 0 in a row's middle, 1 at its edge */
      float line = 1.0f - depth * e * e * e;
      float ny = (y + 0.5f) / mh * 2.0f - 1.0f;
      for (int x = 0; x < mw; x++) {
        float r = line, gr = line, b = line;
        if (kind == 2) {
          if (grille) {
            int c = x % 3;
            r *= c == 0 ? 1.0f : 0.82f; gr *= c == 1 ? 1.0f : 0.82f; b *= c == 2 ? 1.0f : 0.82f;
          }
          float nx = (x + 0.5f) / mw * 2.0f - 1.0f, d = nx * nx * 0.5f + ny * ny * 0.5f;
          float v = 1.0f - 0.22f * d * d;
          r *= v; gr *= v; b *= v;
        }
        m[(size_t)y * mw + x] = 0xFF000000u | (uint32_t)(r * 255.0f + 0.5f) << 16 |
                                (uint32_t)(gr * 255.0f + 0.5f) << 8 | (uint32_t)(b * 255.0f + 0.5f);
      }
    }
    SDL_UpdateTexture(s_mask, NULL, m, mw * 4);
    free(m);
    s_mask_w = mw; s_mask_h = mh; s_mask_kind = kind;
  }
  SDL_FRect at = { dst.x, dst.y, (float)mw, (float)mh };
  SDL_RenderTexture(s_renderer, s_mask, NULL, &at);
}
/* Filter "Smooth": Scale2x (EPX) twice, so 4 times the picture with its
 * diagonals rounded and its edges kept sharp (no blur across a colour
 * change), then a soft scale to the screen. */
static void scale2x(const uint32_t *src, int w, int h, uint32_t *dst)
{
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      uint32_t p = src[y * w + x];
      uint32_t a = y > 0 ? src[(y - 1) * w + x] : p, d = y < h - 1 ? src[(y + 1) * w + x] : p;
      uint32_t c = x > 0 ? src[y * w + x - 1] : p, b = x < w - 1 ? src[y * w + x + 1] : p;
      uint32_t e0 = p, e1 = p, e2 = p, e3 = p;
      if (a != d && c != b) {
        if (c == a) e0 = c;
        if (a == b) e1 = b;
        if (c == d) e2 = c;
        if (d == b) e3 = b;
      }
      uint32_t *o = dst + (size_t)(2 * y) * (2 * w) + 2 * x;
      o[0] = e0; o[1] = e1; o[2 * w] = e2; o[2 * w + 1] = e3;
    }
}
static SDL_Texture *s_smooth; static int s_smooth_w;
static bool present_smooth(const void *pixels, int w, SDL_FRect dst, int ow, int oh)
{
  static uint32_t *b2, *b4; static int bw;
  if (w != bw) {
    free(b2); free(b4);
    b2 = malloc((size_t)w * H * 4 * 4); b4 = malloc((size_t)w * H * 16 * 4);
    bw = (b2 && b4) ? w : 0;
  }
  if (!bw) return false;
  if (!s_smooth || s_smooth_w != w) {
    if (s_smooth) SDL_DestroyTexture(s_smooth);
    s_smooth = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w * 4, H * 4);
    if (!s_smooth) return false;
    SDL_SetTextureScaleMode(s_smooth, SDL_SCALEMODE_LINEAR);
    s_smooth_w = w;
  }
  scale2x(pixels, w, H, b2);
  scale2x(b2, w * 2, H * 2, b4);
  SDL_UpdateTexture(s_smooth, NULL, b4, w * 4 * 4);
  SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
  SDL_RenderClear(s_renderer);
  SDL_RenderTexture(s_renderer, s_smooth, NULL, &dst);
  draw_filter(dst);
  if (!s_in_menu) touch_draw(s_renderer, ow, oh, dst);
  test_shot();
  SDL_RenderPresent(s_renderer);
  return true;
}
/* the filter "Green": the picture's brightness in 4 shades, dithered */
static const uint32_t *green(const uint32_t *src, int w, int h, bool see_through)
{
  static uint32_t *gb; static size_t gb_n;
  size_t n = (size_t)w * h;
  if (n > gb_n) { free(gb); gb = malloc(n * 4); gb_n = gb ? n : 0; }
  if (!gb) return src;
  static const uint32_t shade[4] = { 0x0F380F, 0x306230, 0x8BAC0F, 0x9BBC0F };
  static const uint8_t bayer[4] = { 0, 8, 12, 4 };
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      uint32_t c = src[(size_t)y * w + x];
      int l = (int)(((c >> 16) & 255) * 30 + ((c >> 8) & 255) * 59 + (c & 255) * 11) / 100;
      int v = (l * 3 + bayer[(x & 1) | (y & 1) << 1] * 3) / 255;
      gb[(size_t)y * w + x] = see_through && !(c >> 24) ? 0 : 0xFF000000u | shade[v > 3 ? 3 : v];
    }
  return gb;
}
/* how many whole times the picture is enlarged first */
static int whole_times(float scale) { int k = (int)scale; return k < 1 ? 1 : k > 8 ? 8 : k; }
/* the picture, w wide, on a window of ow x oh: in the middle, as large as it
 * fits (exact pixels: a whole number of times); its scale */
static float picture_place(int w, int ow, int oh, SDL_FRect *dst)
{
  float scale = (float)ow / w < (float)oh / H ? (float)ow / w : (float)oh / H;
  if (g_cfg.exact_pixels && !g_cfg.smooth && scale >= 1) scale = (float)whole_times(scale);
  *dst = (SDL_FRect){ (float)(int)((ow - w * scale) / 2), (float)(int)((oh - H * scale) / 2), w * scale, H * scale };
  return scale;
}
static void present(const void *pixels, int w)
{
  if (w != s_tex_w) {
    if (s_texture) SDL_DestroyTexture(s_texture);
    s_texture = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w, H);
    SDL_SetTextureScaleMode(s_texture, SDL_SCALEMODE_NEAREST);
    s_tex_w = w;
  }
  if (g_cfg.filter == 3) pixels = green(pixels, w, H, false);
  SDL_UpdateTexture(s_texture, NULL, pixels, w * 4);
  int ow = w, oh = H;
  SDL_GetCurrentRenderOutputSize(s_renderer, &ow, &oh);
  SDL_FRect dst;
  float scale = picture_place(w, ow, oh, &dst);
  int k = whole_times(scale);
  s_dst = s_menu_dst = dst; s_menu_w = w;
  if (g_cfg.smooth && present_smooth(pixels, w, dst, ow, oh)) return;
  SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
  if (s_soft || (float)k == scale) {
    SDL_RenderClear(s_renderer);
    SDL_RenderTexture(s_renderer, s_texture, NULL, &dst);
    draw_filter(dst);
    if (!s_in_menu) touch_draw(s_renderer, ow, oh, dst);
    test_shot();
    SDL_RenderPresent(s_renderer);
    return;
  }
  if (k != s_up_k || w != s_up_w) {
    if (s_up) SDL_DestroyTexture(s_up);
    s_up = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_TARGET, w * k, H * k);
    if (s_up) SDL_SetTextureScaleMode(s_up, SDL_SCALEMODE_LINEAR);
    s_up_k = k; s_up_w = w;
  }
  if (s_up && SDL_SetRenderTarget(s_renderer, s_up)) {
    SDL_RenderTexture(s_renderer, s_texture, NULL, NULL);
    SDL_SetRenderTarget(s_renderer, NULL);
    SDL_RenderClear(s_renderer);
    SDL_RenderTexture(s_renderer, s_up, NULL, &dst);
  } else {
    SDL_RenderClear(s_renderer);
    SDL_RenderTexture(s_renderer, s_texture, NULL, &dst);
  }
  draw_filter(dst);
  if (!s_in_menu) touch_draw(s_renderer, ow, oh, dst);
  test_shot();
  SDL_RenderPresent(s_renderer);
}

/* ── In layers: the camera's zoom and the dialogues' size ─────────────────
 * On a map (mods_view) the picture is several, one over another, each at
 * its own scale: the map, then the text (the game's, or a menu's in its
 * place), then a message. Their places are in the pixels of the picture at
 * 100% (s_fw x 224), on the same part of the window as that one. */
typedef struct { const uint32_t *px; int w, h; SDL_FRect at; bool see_through; } Sheet;
static Sheet sheet(const uint32_t *px, int w, int h, float z, float down, bool see_through)
{
  return (Sheet){ px, w, h, { (s_fw - w * z) / 2, (H - h * z) * down, w * z, h * z }, see_through };
}
static Sheet map_sheet(const uint32_t *px) { return sheet(px, mods_view()->w, mods_view()->h, s_map_z, 0.5f, false); }
/* The text, in the middle. The game puts its box at the top or at the bottom,
 * wherever the player is not (StartTextBox): of any size, it stays next to
 * that edge of the picture. */
static Sheet text_sheet(const uint32_t *px)
{
  int first = 0, last = W * H - 1;
  while (first < last && !(px[first] >> 24)) first++;
  while (last > first && !(px[last] >> 24)) last--;
  return sheet(px, W, H, s_text_z, first / W + last / W < H ? 0 : 1, true);
}
/* the scales for this window, and how much of the map it shows then */
static void view_size(void)
{
  float scale = 1;
  bool exact = !s_headless && g_cfg.exact_pixels && !g_cfg.smooth;
  if (!s_headless) {
    int ow = s_fw, oh = H; SDL_FRect d;
    SDL_GetCurrentRenderOutputSize(s_renderer, &ow, &oh);
    scale = picture_place(s_fw, ow, oh, &d);
  }
  float z = scale * mods_zoom() / 100, t = scale * g_cfg.text_size / 100, widest = scale * s_fw / W;   /* the text box fits */
  if (exact) { z = SDL_max(1.0f, SDL_roundf(z)); t = SDL_max(1.0f, SDL_roundf(t)); widest = SDL_max(1.0f, SDL_floorf(widest)); }
  s_map_z = z / scale; s_text_z = SDL_min(t, widest) / scale;
  mods_view_size(s_fw / s_map_z, H / s_map_z);
}
static void draw_frame(void)
{
  s_layers = s_mods && mods_view()->on;
  s_flat = !s_layers;
  if (s_layers) { s_text_on = native_draw_view(s_map, s_text); return; }
  int ml = 0, mr = 0;
  if (s_mods) mods_ws_margins(&ml, &mr);
  native_draw_frame(s_pixels, s_fw, ml, mr);
}
/* the sheets as one picture of s_fw x 224: behind the menus, and for the tests */
static void sheets_picture(uint8_t *dst, const Sheet *sh, int n)
{
  static uint32_t row[W_MAX];
  for (int y = 0; y < H; y++) {
    memset(row, 0, sizeof row);
    for (int i = 0; i < n; i++) {
      const Sheet *s = &sh[i];
      float per = s->w / s->at.w;                    /* its pixels in one of the picture's */
      int k = per > 1.01f ? 2 : 1;                   /* smaller: the middle of 4 */
      for (int x = 0; x < s_fw; x++) {
        uint32_t c[4] = { 0 };
        for (int j = 0; j < k * k; j++) {
          int sx = (int)SDL_floorf((x + (j % k + 0.5f) / k - s->at.x) * per), sy = (int)SDL_floorf((y + (j / k + 0.5f) / k - s->at.y) * per);
          if (sx < 0 || sy < 0 || sx >= s->w || sy >= s->h) continue;
          uint32_t p = s->px[(size_t)sy * s->w + sx];
          if (!s->see_through) p |= 0xFF000000u;
          for (int b = 0; b < 4; b++) c[b] += p >> (8 * b) & 255;
        }
        uint32_t left = 255 - c[3] / (k * k), out = 0;
        for (int b = 0; b < 4; b++) out |= (c[b] / (k * k) + (row[x] >> (8 * b) & 255) * left / 255) << (8 * b);
        row[x] = out;
      }
    }
    memcpy(dst + (size_t)y * s_fw * 4, row, (size_t)s_fw * 4);
  }
}
static void flatten(void)
{
  if (s_flat) return;
  Sheet sh[2] = { map_sheet(s_map), text_sheet(s_text) };
  sheets_picture(s_pixels, sh, s_text_on ? 2 : 1);
  s_flat = true;
}
/* the sheets on the window, each enlarged as present() does */
static void present_sheets(const Sheet *sh, int n)
{
  static struct { SDL_Texture *tex, *up; int w, h, uw, uh; bool soft; } keep[4];
  static uint32_t *b2, *b4; static size_t bn;        /* "Smooth": Scale2x, once or twice */
  int ow = s_fw, oh = H;
  SDL_GetCurrentRenderOutputSize(s_renderer, &ow, &oh);
  float scale = picture_place(s_fw, ow, oh, &s_dst);
  SDL_FRect at[4]; SDL_Texture *show[4];
  SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 0);
  for (int i = 0; i < n; i++) {
    const uint32_t *px = sh[i].px;
    int w = sh[i].w, h = sh[i].h;
    at[i] = (SDL_FRect){ s_dst.x + SDL_floorf(sh[i].at.x * scale + 0.01f), s_dst.y + SDL_floorf(sh[i].at.y * scale + 0.01f), sh[i].at.w * scale, sh[i].at.h * scale };
    float z = at[i].w / w;
    if (g_cfg.filter == 3) px = green(px, w, h, sh[i].see_through);
    size_t area = (size_t)w * h;
    if (g_cfg.smooth && area > bn) {
      free(b2); free(b4);
      b2 = malloc(area * 4 * 4); b4 = malloc(area * 16 * 4);
      bn = b2 && b4 ? area : 0;
    }
    bool smooth = g_cfg.smooth && bn >= area;
    if (smooth) {
      scale2x(px, w, h, b2); px = b2; w *= 2; h *= 2;
      if (z > 2) { scale2x(px, w, h, b4); px = b4; w *= 2; h *= 2; }
    }
    if (!keep[i].tex || keep[i].w != w || keep[i].h != h || keep[i].soft != smooth) {
      if (keep[i].tex) SDL_DestroyTexture(keep[i].tex);
      keep[i].tex = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
      SDL_SetTextureScaleMode(keep[i].tex, smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
      keep[i].w = w; keep[i].h = h; keep[i].soft = smooth;
    }
    SDL_UpdateTexture(keep[i].tex, NULL, px, w * 4);
    show[i] = keep[i].tex;
    int k = whole_times(z);
    if (!smooth && !s_soft && SDL_fabsf(z - k) > 0.001f) {       /* not a whole number of times: by one, then smoothly */
      if (!keep[i].up || keep[i].uw != w * k || keep[i].uh != h * k) {
        if (keep[i].up) SDL_DestroyTexture(keep[i].up);
        keep[i].up = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w * k, h * k);
        if (keep[i].up) SDL_SetTextureScaleMode(keep[i].up, SDL_SCALEMODE_LINEAR);
        keep[i].uw = w * k; keep[i].uh = h * k;
      }
      if (keep[i].up && SDL_SetRenderTarget(s_renderer, keep[i].up)) {
        SDL_SetTextureBlendMode(keep[i].tex, SDL_BLENDMODE_NONE);
        SDL_RenderClear(s_renderer);
        SDL_RenderTexture(s_renderer, keep[i].tex, NULL, NULL);
        SDL_SetRenderTarget(s_renderer, NULL);
        show[i] = keep[i].up;
      }
    }
  }
  SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
  SDL_RenderClear(s_renderer);
  SDL_Rect clip = { (int)s_dst.x, (int)s_dst.y, (int)SDL_ceilf(s_dst.w), (int)SDL_ceilf(s_dst.h) };
  SDL_SetRenderClipRect(s_renderer, &clip);
  for (int i = 0; i < n; i++) {
    SDL_SetTextureBlendMode(show[i], sh[i].see_through ? SDL_BLENDMODE_BLEND_PREMULTIPLIED : SDL_BLENDMODE_NONE);
    SDL_RenderTexture(s_renderer, show[i], NULL, &at[i]);
  }
  SDL_SetRenderClipRect(s_renderer, NULL);
  s_map_dst = at[0];
  if (n > 1) { s_menu_dst = at[1]; s_menu_w = sh[1].w; }
  draw_filter(s_dst);
  if (!s_in_menu) touch_draw(s_renderer, ow, oh, s_dst);
  test_shot();
  SDL_RenderPresent(s_renderer);
}
static int toast_sheet(Sheet *sh, int n)
{
  if (!toast_on()) return n;
  memset(s_toast_px, 0, (size_t)s_fw * H * 4);
  draw_toast(s_toast_px, s_fw);
  sh[n] = sheet(s_toast_px, s_fw, H, 1, 0, true);
  return n + 1;
}
static void present_game(void)
{
  if (s_layers) {
    const ModsView *v = mods_view();
    const uint32_t *map = s_map;
    if (mods_hud(NULL, v->w, v->h)) {
      memcpy(s_map_ui, s_map, (size_t)v->w * v->h * 4);
      mods_hud(s_map_ui, v->w, v->h);
      map = s_map_ui;
    }
    Sheet sh[3]; int n = 0;
    sh[n++] = map_sheet(map);
    if (s_text_on) sh[n++] = text_sheet(s_text);
    present_sheets(sh, toast_sheet(sh, n));
    return;
  }
  bool hud = s_mods && mods_hud(NULL, s_fw, H);
  if (hud || toast_on()) {
    memcpy(s_ui, s_pixels, (size_t)s_fw * H * 4);
    if (hud) mods_hud(s_ui, s_fw, H);
  }
  if (toast_on()) {
    draw_toast(s_ui, s_fw);
    present(s_ui, s_fw);
  } else if (hud) {
    present(s_ui, s_fw);
  } else {
    present(s_pixels, s_fw);
  }
}
/* A menu over the game's picture (run_menu): the dialogs drawn by the host
 * (the wife's, the Goddess's, the suitors') are text, at the text's size;
 * the pause menu fills the picture, or, with a smaller text, is a panel of
 * that size in the middle of it. Its sheets, 0 when it is all in s_ui. */
static void dialog_draw(int kind, uint32_t *px, int w)
{
  if (kind == MENU_WIFE) wife_dialog_draw(px, w);
  else if (kind == MENU_GODDESS) goddess_dialog_draw(px, w);
  else suitors_dialog_draw(px, w);
}
static int menu_sheets(int kind, Sheet *sh)
{
  size_t all = (size_t)s_fw * H;
  if (kind == MENU_PAUSE) {
    if (s_text_z > 0.999f) { pause_draw(s_ui, s_fw); return 0; }
    for (size_t i = 0; i < all; i++) s_ui[i] = s_bg[i] >> 1 & 0x7F7F7F;
    pause_draw(s_over, W);
    sh[0] = sheet(s_ui, s_fw, H, 1, 0, false); sh[1] = sheet(s_over, W, H, s_text_z, 0.5f, true);
    return 2;
  }
  if (!s_layers) { memcpy(s_ui, s_bg, all * 4); dialog_draw(kind, s_ui, s_fw); return 0; }
  memset(s_over, 0, sizeof s_over);
  dialog_draw(kind, s_over, W);
  sh[0] = map_sheet(s_map); sh[1] = text_sheet(s_over);
  return 2;
}

/* ── Applying the settings ─────────────────────────────────────────────── */
static void set_vsync(bool on)
{
  s_vsync = false;
  if (on && s_screen60 && (SDL_SetRenderVSync(s_renderer, -1) || SDL_SetRenderVSync(s_renderer, 1))) s_vsync = true;
  else SDL_SetRenderVSync(s_renderer, 0);
  s_next_tick = 0; s_check_n = 0; s_last_wake = 0;
}
/* the screen's shape, for the widescreen's width (mods_ws_budget) */
static void screen_shape(SDL_DisplayID d)
{
  const SDL_DisplayMode *m = d ? SDL_GetDesktopDisplayMode(d) : NULL;
  if (m && m->w > 0 && m->h > 0) mods_screen_aspect((float)m->w / (float)m->h);
  int tw, th; const char *e = getenv("HM_TEST_WINDOW");             /* tests: a phone's shape */
  if (e && sscanf(e, "%dx%d", &tw, &th) == 2 && th > 0) mods_screen_aspect((float)tw / (float)th);
}
/* a window of the size asked for, or as much of it as the screen has room
 * for, in the same shape (32:9 at x3 is 2388 pixels wide) */
static void window_fit(int *w, int *h)
{
  SDL_Rect r;
  if (!SDL_GetDisplayUsableBounds(s_window ? SDL_GetDisplayForWindow(s_window) : SDL_GetPrimaryDisplay(), &r)) return;
  int t = 32, l = 8, b = 8, rt = 8;                /* the window's frame, before there is one */
  if (s_window) SDL_GetWindowBordersSize(s_window, &t, &l, &b, &rt);
  float f = SDL_min((float)(r.w - l - rt) / (float)*w, (float)(r.h - t - b) / (float)*h);
  if (f > 0 && f < 1) { *w = (int)((float)*w * f); *h = (int)((float)*h * f); }
}
static void window_resize(int w, int h)
{
  window_fit(&w, &h);
  SDL_SetWindowSize(s_window, w, h);
  SDL_Rect r; int x, y, t = 0, l = 0, b = 0, rt = 0;
  if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(s_window), &r) || !SDL_GetWindowPosition(s_window, &x, &y)) return;
  SDL_GetWindowBordersSize(s_window, &t, &l, &b, &rt);
  /* grown past the screen's edge: back inside */
  int nx = SDL_max(SDL_min(x, r.x + r.w - rt - w), r.x + l), ny = SDL_max(SDL_min(y, r.y + r.h - b - h), r.y + t);
  if (nx != x || ny != y) SDL_SetWindowPosition(s_window, nx, ny);
}
void host_apply_video(void)
{
  static int a_full = -1, a_scale = -1, a_vsync = -1, a_fw = -1;
#ifdef SDL_PLATFORM_ANDROID
  g_cfg.fullscreen = true;                         /* a phone has no windows */
#endif
  g_native_ppu_flags = g_cfg.sprite_limits ? (g_native_ppu_flags & ~8u) : (g_native_ppu_flags | 8u);
  if (s_headless) screen_shape(0);                 /* only a test's shape */
  else if (s_window) screen_shape(SDL_GetDisplayForWindow(s_window));
  int fw = s_mods ? mods_field_width() : W;
  if (s_headless) { s_fw = fw; return; }
  bool fw_changed = fw != s_fw || fw != a_fw;
  s_fw = fw;
  if ((int)g_cfg.fullscreen != a_full) {
    SDL_SetWindowFullscreen(s_window, g_cfg.fullscreen);
    a_full = g_cfg.fullscreen;
  }
  bool maximized = (SDL_GetWindowFlags(s_window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN)) != 0;
  if (!g_cfg.fullscreen && !maximized && (g_cfg.scale != a_scale || fw_changed) && a_fw != -1)
    window_resize(fw * g_cfg.scale, H * g_cfg.scale);
  a_scale = g_cfg.scale; a_fw = fw;
  bool want = g_cfg.vsync && !s_cli_no_vsync;
  if ((int)want != a_vsync) { set_vsync(want); a_vsync = want; }
}
void host_apply_sound(void)
{
  if (s_audio) SDL_SetAudioStreamGain(s_audio, g_cfg.volume / 100.0f);
}
void host_apply_language(void) { i18n_set(g_cfg.language); }

/* ── The sound ─────────────────────────────────────────────────────────── */
static void run_sound(void)
{
  /* the sound chip: 1,024,000 cycles a second (a frame's share: on a 60 Hz
   * screen the game runs at the screen's rate, and the sound follows it,
   * 0.16 % slower at most) */
  s_apu_target += 1024000.0 / s_hz;
  native_apu_run_to((uint64_t)s_apu_target);
  if (getenv("HM_APU_DEBUG") && s_frame % 60 == 0) fprintf(stderr, "[apu] frame %llu: target %.0f run %llu\n", (unsigned long long)s_frame, s_apu_target, (unsigned long long)native_apu_cycles());
  int16_t samples[2 * 4096];
  uint32_t n = native_audio_samples(samples, 4096);
  if (s_audio && n) {
    /* more than 0.2 s waiting (of the game's time): the screen runs slower
     * than the sound (a slow monitor, a busy computer): drop these */
    int speed = s_fast_on ? g_cfg.ff_speed : 1;
    if (SDL_GetAudioStreamQueued(s_audio) < 32000 * 4 / 5 * speed) SDL_PutAudioStreamData(s_audio, samples, (int)(n * 4));
  }
  if (s_wav && n) fwrite(samples, 4, n, s_wav);
}

/* ── The pace ──────────────────────────────────────────────────────────── */
static void log_line(const char *fmt, const char *a, double b)
{
  FILE *lg = s_log_path[0] ? fopen(s_log_path, "a") : NULL;
  if (!lg) return;
  fprintf(lg, fmt, (unsigned long long)s_frame, a, b);
  fclose(lg);
}
static void pace(bool count)
{
  static int no_pace = -1;                         /* HM_NO_PACE=1: as fast as it goes (tests) */
  if (no_pace < 0) no_pace = getenv("HM_NO_PACE") != NULL;
  if (no_pace) return;
  uint64_t now = SDL_GetTicksNS();
  if (!s_t0) s_t0 = now;
  if (count) s_paced++;
  if (s_fast_on) {
    /* fast forward: the clock, ff_speed frames to a frame's time */
    uint64_t period = s_period_ns / (uint64_t)g_cfg.ff_speed;
    if (s_next_tick == 0 || now > s_next_tick + 4 * period) s_next_tick = now;
    s_next_tick += period;
    if (s_next_tick > now) SDL_DelayPrecise(s_next_tick - now);
    s_last_wake = 0;
    return;
  }
  if (s_vsync) {
    /* the screen's refresh paces the frames (the present waited for it).
     * If they fall behind (under 55 a second over two seconds: frames
     * missing the refresh and waiting a whole one), the clock takes over */
    if (s_check_n == 0) s_check_t = now;
    if (++s_check_n == 121) {
      double fps = 120e9 / (double)(now - s_check_t);
      s_check_n = 0;
      if (fps < 55.0) {
        SDL_SetRenderVSync(s_renderer, 0);
        s_vsync = false;
        log_line("frame %llu: %s %.1f\n", "frames a second with vsync, now the clock:", fps);
      }
    }
    if (count && s_last_wake && now - s_last_wake > s_period_ns * 3 / 2) s_late++;
    s_last_wake = now;
    return;
  }
  /* an even pace from the clock, never nudged, so movement stays smooth */
  if (s_next_tick == 0 || now > s_next_tick + 4 * s_period_ns) s_next_tick = now;
  if (count && now > s_next_tick + s_period_ns / 2) s_late++;
  s_next_tick += s_period_ns;
  if (s_next_tick > now) SDL_DelayPrecise(s_next_tick - now);
  s_last_wake = SDL_GetTicksNS();
}
static void set_fast(bool on)
{
  if (on == s_fast_on) return;
  s_fast_on = on;
  if (s_audio) SDL_SetAudioStreamFrequencyRatio(s_audio, on ? (float)g_cfg.ff_speed : 1.0f);
  if (s_vsync && !(on ? SDL_SetRenderVSync(s_renderer, 0) : (SDL_SetRenderVSync(s_renderer, -1) || SDL_SetRenderVSync(s_renderer, 1)))) s_vsync = false;
  s_next_tick = 0; s_check_n = 0; s_last_wake = 0;
}

/* ── Quitting ──────────────────────────────────────────────────────────── */
static char **s_new_version;     /* set: a new version is in place (update.c); the arguments it starts with */
static void quit_now(void)
{
  update_quit();
  sram_save();
  achievements_shutdown();
  if (s_log_path[0] && s_t0) {
    FILE *lg = fopen(s_log_path, "a");
    double secs = (SDL_GetTicksNS() - s_t0) / 1e9;
    if (lg) {
      fprintf(lg, "%llu frames in %.1f s (%.2f a second, fast forward and menus left out); work %.2f ms a frame"
                  " (at most %.1f), showing it %.2f ms; %llu frames late; vsync %s\n",
              (unsigned long long)s_paced, secs, secs > 0 ? s_paced / secs : 0,
              s_paced ? s_work_ns / 1e6 / s_paced : 0, s_work_max / 1e6,
              s_paced ? s_present_ns / 1e6 / s_paced : 0, (unsigned long long)s_late,
              s_vsync ? "on" : "off");
      fclose(lg);
    }
  }
  if (s_wav) fclose(s_wav);
  if (s_video) { pclose(s_video); s_video = NULL; }
  if (s_audio) SDL_DestroyAudioStream(s_audio);
  SDL_Quit();
  if (s_new_version) update_restart(s_new_version);
  exit(0);
}

/* ── Save states ───────────────────────────────────────────────────────────
 * <rom>.st1 ... .st10: the whole machine at the start of a GameLoop frame
 * (the one point where no routine of the game is half done), so a state
 * is made there and loads back there. The diaries (the battery RAM) are
 * not in it: loading a state never undoes a diary. */
static HmRegs s_regs;
typedef struct { char magic[8]; uint32_t crc, size; HmRegs regs; } StateHeader;
static void state_path(int slot, char *out, size_t n)
{
  snprintf(out, n, "%s", s_sram_path);
  size_t l = strlen(out);
  if (l > 4) out[l - 4] = 0;               /* ".srm" */
  char ext[8]; snprintf(ext, sizeof ext, ".st%d", slot);
  strncat(out, ext, n - strlen(out) - 1);
}
bool host_state_info(int slot, char *when, size_t n)
{
  if (!s_sram_path[0]) return false;
  char path[1200]; state_path(slot, path, sizeof path);
  SDL_PathInfo info;
  if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) return false;
  if (when && n) {
    SDL_DateTime dt;
    if (SDL_TimeToDateTime(info.modify_time, &dt, true))
      snprintf(when, n, "%02d/%02d/%04d  %02d:%02d", dt.day, dt.month, dt.year, dt.hour, dt.minute);
    else snprintf(when, n, "?");
  }
  return true;
}
static void state_save_file(int slot)
{
  size_t size = native_state_size();
  uint8_t *buf = malloc(size);
  if (!buf || !native_state_save(buf, size)) { free(buf); host_toast(T("The state could not be saved.")); return; }
  StateHeader h; memset(&h, 0, sizeof h);
  memcpy(h.magic, "HMNATST1", 8); h.crc = s_rom_crc; h.size = (uint32_t)size; h.regs = s_regs;
  char path[1200]; state_path(slot, path, sizeof path);
  FILE *f = fopen(path, "wb");
  bool ok = f && fwrite(&h, sizeof h, 1, f) == 1 && fwrite(buf, 1, size, f) == size;
  if (f) fclose(f);
  free(buf);
  char t[96]; snprintf(t, sizeof t, ok ? T("State saved in slot %d.") : T("The state could not be saved."), slot);
  host_toast(t);
}

/* the restarts: longjmp back to main's loop, from anywhere in a frame */
/* On Windows (mingw-w64) setjmp/longjmp unwind through Windows' own
 * exception handling, which can close the program when the jump crosses
 * the game's frames; the compiler's own pair does not: it only puts back
 * the stack and the registers. It can carry only 1, so where to go is
 * kept beside it (s_jump). */
#if defined(__MINGW32__)
static void *s_jmp[5];
#define SET_JUMP() (__builtin_setjmp(s_jmp) ? s_jump : J_START)
#define JUMP(to) do { s_jump = (to); __builtin_longjmp(s_jmp, 1); } while (0)
#else
static jmp_buf s_jmp;
#define SET_JUMP() setjmp(s_jmp)
#define JUMP(to) longjmp(s_jmp, (to))
#endif
static int s_jump;
enum { J_START, J_RESET, J_SWITCH, J_STATE, J_ENDLESS };
static uint8_t *s_load_buf; static size_t s_load_len; static HmRegs s_load_regs;
static uint8_t *s_keep_buf; static size_t s_keep_cap; static HmRegs s_keep_regs; static bool s_keep_ok;

static bool state_read_file(int slot)
{
  char path[1200]; state_path(slot, path, sizeof path);
  FILE *f = fopen(path, "rb");
  if (!f) { char t[96]; snprintf(t, sizeof t, T("Slot %d is empty."), slot); host_toast(t); return false; }
  StateHeader h;
  bool ok = fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, "HMNATST1", 8) && native_state_size_ok(h.size) && h.crc == s_rom_crc;
  if (ok) {
    size_t size = h.size;
    free(s_load_buf);
    s_load_buf = malloc(size);
    ok = s_load_buf && fread(s_load_buf, 1, size, f) == size;
    s_load_len = size; s_load_regs = h.regs;
  }
  fclose(f);
  if (!ok) host_toast(T("That state is from another ROM or version."));
  return ok;
}

/* ── The menus: the game stands still, the music goes on ──────────────── */
static bool s_menu_mouse;
static uint16_t s_test_press;
static int s_test_mx = -1, s_test_my = -1, s_test_click;   /* HM_UI_TEST's pointer (@x,y ! ~) */
static void menu_input(UiInput *in, uint16_t *prev, uint32_t *held_frames)
{
  memset(in, 0, sizeof *in);
  in->key = SDL_SCANCODE_UNKNOWN; in->pad_button = -1; in->mouse_x = in->mouse_y = -1;
  static float mx = -1, my = -1;
  bool tab_l = false, tab_r = false;
  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    switch (ev.type) {
    case SDL_EVENT_QUIT: s_quit = true; break;
    case SDL_EVENT_KEY_DOWN:
      if (ev.key.repeat) break;
      if (in->key == SDL_SCANCODE_UNKNOWN) in->key = ev.key.scancode;
      if (ev.key.key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT)) { toggle_fullscreen(); in->key = SDL_SCANCODE_UNKNOWN; break; }
      if (ev.key.key == SDLK_F11) { toggle_fullscreen(); break; }
      if (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER || ev.key.key == SDLK_SPACE) in->accept = true;
      if (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_BACKSPACE || ev.key.key == SDLK_AC_BACK) in->back = true;
      if (ev.key.key == SDLK_PAGEUP || ev.key.key == SDLK_Q) tab_l = true;
      if (ev.key.key == SDLK_PAGEDOWN || ev.key.key == SDLK_E || ev.key.key == SDLK_TAB) tab_r = true;
      break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
      if (s_gamepad && ev.gbutton.which == SDL_GetGamepadID(s_gamepad)) {
        if (in->pad_button < 0) in->pad_button = ev.gbutton.button;
        if ((ev.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK || ev.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE ||
             ev.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) && !pad_bound((SDL_GamepadButton)ev.gbutton.button))
          in->back = true;
      }
      break;
    case SDL_EVENT_GAMEPAD_ADDED: case SDL_EVENT_GAMEPAD_REMOVED: gamepad_event(&ev); break;
    case SDL_EVENT_MOUSE_MOTION:
      mx = ev.motion.x; my = ev.motion.y; in->mouse_moved = true; s_menu_mouse = true;
      if (ev.motion.which == SDL_TOUCH_MOUSEID) in->touch = true;
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      mx = ev.button.x; my = ev.button.y; s_menu_mouse = true;
      if (ev.button.which == SDL_TOUCH_MOUSEID) in->touch = true;
      if (ev.button.button == SDL_BUTTON_LEFT) in->click = true;
      if (ev.button.button == SDL_BUTTON_RIGHT) in->rclick = true;
      break;
    case SDL_EVENT_MOUSE_WHEEL: in->wheel += ev.wheel.y > 0 ? 1 : ev.wheel.y < 0 ? -1 : 0; break;
    default: break;
    }
  }
  if (s_menu_mouse && mx >= 0 && s_menu_dst.w > 0) {
    float rx = mx, ry = my;
    SDL_RenderCoordinatesFromWindow(s_renderer, mx, my, &rx, &ry);
    float cx = (rx - s_menu_dst.x) * s_menu_w / s_menu_dst.w, cy = (ry - s_menu_dst.y) * H / s_menu_dst.h;
    if (cx >= 0 && cy >= 0 && cx < s_menu_w && cy < H) { in->mouse_x = (int)cx; in->mouse_y = (int)cy; }
  }
  /* the game's buttons, and the arrows whatever keys the game has */
  uint16_t held = read_pad();
  const bool *k = SDL_GetKeyboardState(NULL);
  if (k[SDL_SCANCODE_UP]) held |= B_UP;
  if (k[SDL_SCANCODE_DOWN]) held |= B_DOWN;
  if (k[SDL_SCANCODE_LEFT]) held |= B_LEFT;
  if (k[SDL_SCANCODE_RIGHT]) held |= B_RIGHT;
  held |= s_test_press;
  s_test_press = 0;
  uint16_t pressed = held & (uint16_t)~*prev;
  /* directions held repeat */
  uint16_t dirs = held & (B_UP | B_DOWN | B_LEFT | B_RIGHT);
  if (dirs && dirs == (*prev & (B_UP | B_DOWN | B_LEFT | B_RIGHT))) {
    if (++*held_frames > 18 && (*held_frames - 18) % 5 == 0) pressed |= dirs;
  } else *held_frames = 0;
  *prev = held;
  if (tab_l) pressed |= B_L;
  if (tab_r) pressed |= B_R;
  in->held = held; in->pressed = pressed;
  if (s_test_mx >= 0) {
    in->mouse_x = s_test_mx; in->mouse_y = s_test_my; in->mouse_moved = true;
    if (s_test_click == 1) in->click = true; else if (s_test_click == 2) in->rclick = true;
    s_test_mx = -1; s_test_click = 0;
  }
  if (pressed & (B_A | B_START)) in->accept = true;
  if (pressed & B_B) in->back = true;
}

/* HM_UI_TEST=keys (u d l r A B L R X Y, one every 10 frames; @x,y the
 * pointer there, ! a left click there, ~ a right click) and
 * HM_UI_SHOT=dir: the menus' pictures, for checking them without a screen */
static void ui_test(uint32_t *t, int kind, const Sheet *sh, int n)
{
  static const char *keys; static int pos, shot;
  if (!keys) { keys = getenv("HM_UI_TEST"); if (!keys) keys = ""; }
  const char *dir = getenv("HM_UI_SHOT");
  if (!dir || *t % 10 != 9) return;
  if (n) { static uint8_t whole[W_MAX * H * 4]; sheets_picture(whole, sh, n); memcpy(s_ui, whole, sizeof whole); }
  char path[1200];
  snprintf(path, sizeof path, "%s/ui%03d.ppm", dir, shot++);
  FILE *f = fopen(path, "wb");
  if (f) {
    fprintf(f, "P6\n%d %d\n255\n", s_fw, H);
    for (int i = 0; i < s_fw * H; i++) { uint8_t rgb[3] = { (uint8_t)(s_ui[i] >> 16), (uint8_t)(s_ui[i] >> 8), (uint8_t)s_ui[i] }; fwrite(rgb, 1, 3, f); }
    fclose(f);
  }
  char k = keys[pos];
  if (!k) { if (kind == MENU_PAUSE) pause_action('B'); else s_quit = true; return; }
  pos++;
  static int lx = -1, ly = -1;
  if (k == '@') { int n = 0; if (sscanf(keys + pos, "%d,%d%n", &lx, &ly, &n) >= 2) pos += n; s_test_mx = lx; s_test_my = ly; return; }
  if (k == '!' || k == '~') { s_test_mx = lx; s_test_my = ly; s_test_click = k == '!' ? 1 : 2; return; }
  static const struct { char c; uint16_t m; } M[] = { { 'u', B_UP }, { 'd', B_DOWN }, { 'l', B_LEFT }, { 'r', B_RIGHT },
    { 'A', B_A }, { 'B', B_B }, { 'L', B_L }, { 'R', B_R }, { 'X', B_X }, { 'Y', B_Y } };
  for (size_t i = 0; i < sizeof M / sizeof M[0]; i++) if (M[i].c == k) s_test_press = M[i].m;
  if (k == '.') { /* stay */ }
  if (k == 'q') s_quit = true;
}
static int s_bg_w;
static int run_menu(int kind, bool in_game)
{
  if (s_headless) return LA_PLAY;
  uint16_t prev = read_pad();
  uint32_t held_frames = 0;
  int result = LA_NONE;
  if (kind == MENU_LAUNCHER) launcher_open(in_game);
  else if (kind == MENU_WIFE) wife_dialog_open();
  else if (kind == MENU_GODDESS) goddess_dialog_open();
  else if (kind == MENU_SUITOR) suitors_dialog_open();
  else pause_open();
  if (in_game) { flatten(); memcpy(s_bg, s_pixels, (size_t)s_fw * H * 4); s_bg_w = s_fw; }
  int zoom = mods_zoom(), text_size = g_cfg.text_size;
  set_fast(false);
  s_menu_mouse = false;
  SDL_ShowCursor();
  touch_release_all();
  s_in_menu = true;
  uint32_t t = 0;
  for (;;) {
    Sheet sh[3]; int sheets = 0;
    UiInput in;
    menu_input(&in, &prev, &held_frames);
    if (s_quit) quit_now();
    if (in_game) second_frame();
    if (kind == MENU_WIFE || kind == MENU_GODDESS || kind == MENU_SUITOR) {
      if (kind == MENU_WIFE ? wife_dialog_update(&in) : kind == MENU_GODDESS ? goddess_dialog_update(&in) : suitors_dialog_update(&in)) break;
      sheets = menu_sheets(kind, sh);
    } else if (kind == MENU_PAUSE) {
      if (in.back || in.key == SDL_SCANCODE_M) pause_action('B');
      else {
        if (in.accept) pause_action('A');
        if (in.pressed & B_X) pause_action('X');
        if (in.pressed & B_Y) pause_action('Y');
        if (in.pressed & B_L) pause_action('L');
        if (in.pressed & B_R) pause_action('R');
        if (in.pressed & B_UP) pause_action('u');
        if (in.pressed & B_DOWN) pause_action('d');
        if (in.pressed & B_LEFT) pause_action('l');
        if (in.pressed & B_RIGHT) pause_action('r');
        if (s_mods && (g_cfg.mouse || in.touch) && (in.mouse_moved || in.click || in.rclick || in.wheel))
          pause_mouse(in.mouse_x < 0 ? -1 : in.mouse_x - (s_menu_w - 256) / 2, in.mouse_y, in.mouse_moved, in.click, in.rclick, in.wheel);
      }
      if (!pause_is_open()) break;
      sheets = menu_sheets(kind, sh);
    } else {
      result = launcher_update(&in);
      if (s_quit) quit_now();
      if (result != LA_NONE) break;
      const uint32_t *bg = NULL;
      if (in_game) {
        if (zoom != mods_zoom() || text_size != g_cfg.text_size || (s_layers && s_bg_w != s_fw)) {   /* seen at once, behind the menu */
          zoom = mods_zoom(); text_size = g_cfg.text_size;
          view_size(); mods_view_again(); draw_frame(); flatten();
          memcpy(s_bg, s_pixels, (size_t)s_fw * H * 4); s_bg_w = s_fw;
        }
        if (s_bg_w != s_fw) {   /* widescreen turned on or off: the old picture, centred */
          static uint32_t tmp[W_MAX * H];
          memset(tmp, 0, sizeof tmp);
          int off = (s_fw - s_bg_w) / 2;
          for (int y = 0; y < H; y++)
            for (int x = 0; x < s_bg_w; x++) if (x + off >= 0 && x + off < s_fw) tmp[y * s_fw + x + off] = s_bg[y * s_bg_w + x];
          memcpy(s_bg, tmp, (size_t)s_fw * H * 4);
          s_bg_w = s_fw;
        }
        bg = s_bg;
      }
      launcher_draw(s_ui, s_fw, H, bg, t);
    }
    if (toast_on() && !sheets) draw_toast(s_ui, s_fw);
    ui_test(&t, kind, sh, sheets);
    if (sheets) present_sheets(sh, toast_sheet(sh, sheets));
    else present(s_ui, s_fw);
    if (s_booted) run_sound();
    pace(false);
    t++;
  }
  if (g_cfg.fullscreen && !g_cfg.mouse) SDL_HideCursor();
  s_in_menu = false;
  s_swallow = read_pad();            /* what closed the menu stays out of the game */
  s_next_tick = 0; s_last_wake = 0; s_check_n = 0;
  return result;
}
static void launcher_in_game(void)
{
  int r = run_menu(MENU_LAUNCHER, true);
  switch (r) {
  case LA_QUIT: quit_now(); break;
  case LA_RESET: JUMP(J_RESET);
  case LA_SWITCH_ROM: JUMP(J_SWITCH);
  case LA_SAVE_STATE: s_save_slot = launcher_slot(); break;
  case LA_LOAD_STATE: s_load_slot = launcher_slot(); break;
  default: break;
  }
}

/* tests (--headless --script-menus): a host dialog, the script's presses in
 * place of the keys; the game stands still as in run_menu; "dump" and
 * HM_VIDEO take the dialog's picture */
static void video_frame(const uint8_t *px)
{
  static bool tried;
  if (!tried) {
    tried = true;
    const char *out = getenv("HM_VIDEO");
    if (out && *out) {
      char cmd[1400];
      snprintf(cmd, sizeof cmd, "ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgr0 -s %dx%d -r 60 -i - "
               "-vf scale=iw*2:ih*2:flags=neighbor -c:v libx264 -pix_fmt yuv420p -crf 20 '%s'", s_fw, H, out);
      s_video = popen(cmd, "w");
    }
  }
  if (s_video) fwrite(px, 1, (size_t)s_fw * H * 4, s_video);
}
static void script_menu(int kind)
{
  if (kind == MENU_WIFE) wife_dialog_open();
  else if (kind == MENU_SUITOR) suitors_dialog_open();
  else if (kind == MENU_GODDESS) goddess_dialog_open();
  else pause_open();
  flatten();
  memcpy(s_bg, s_pixels, (size_t)s_fw * H * 4); s_bg_w = s_fw;
  s_in_menu = true;
  s_script_menu_px = (const uint8_t *)s_ui;
  memcpy(s_ui, s_bg, (size_t)s_fw * H * 4);
  uint16_t prev = 0;
  fprintf(stderr, "script f=%llu menu %s opened\n", (unsigned long long)s_frame,
          kind == MENU_WIFE ? "wife" : kind == MENU_SUITOR ? "suitor" : kind == MENU_GODDESS ? "goddess" : "pause");
  for (int guard = 0; guard < 36000; guard++) {
    uint16_t held = s_nsteps ? script_tick() : 0;
    if (s_quit) quit_now();
    UiInput in; memset(&in, 0, sizeof in);
    in.key = SDL_SCANCODE_UNKNOWN; in.pad_button = -1; in.mouse_x = in.mouse_y = -1;
    uint16_t pressed = held & (uint16_t)~prev; prev = held;
    in.held = held; in.pressed = pressed;
    if (pressed & (B_A | B_START)) in.accept = true;
    if (pressed & B_B) in.back = true;
    bool done;
    if (kind == MENU_WIFE) done = wife_dialog_update(&in);
    else if (kind == MENU_SUITOR) done = suitors_dialog_update(&in);
    else if (kind == MENU_GODDESS) done = goddess_dialog_update(&in);
    else {
      if (in.back) pause_action('B');
      else {
        if (in.accept) pause_action('A');
        if (pressed & B_X) pause_action('X');
        if (pressed & B_Y) pause_action('Y');
        if (pressed & B_L) pause_action('L');
        if (pressed & B_R) pause_action('R');
        if (pressed & B_UP) pause_action('u');
        if (pressed & B_DOWN) pause_action('d');
        if (pressed & B_LEFT) pause_action('l');
        if (pressed & B_RIGHT) pause_action('r');
      }
      done = !pause_is_open();
    }
    if (done) memcpy(s_ui, s_bg, (size_t)s_fw * H * 4);
    else {
      Sheet sh[3]; int n = menu_sheets(kind, sh);
      if (n) { static uint8_t whole[W_MAX * H * 4]; sheets_picture(whole, sh, n); memcpy(s_ui, whole, sizeof whole); }
    }
    video_frame((const uint8_t *)s_ui);
    s_frame++;
    if (done) break;
  }
  s_script_menu_px = NULL;
  s_in_menu = false;
  fprintf(stderr, "script f=%llu menu closed\n", (unsigned long long)s_frame);
}

/* ── The end of a frame (every NMI) ───────────────────────────────────── */
static void end_of_frame(uint8_t *ram)
{
  native_oam_latch();
  if (s_mods) { view_size(); mods_frame(ram); }
  draw_frame();
  native_frame_done();
  if (s_headless && getenv("HM_VIDEO")) { flatten(); video_frame(s_pixels); }
  s_frame++;
  achievements_frame(ram);
  run_sound();

  uint16_t pad = 0;
  if (!s_headless) {
    test_touch();
    test_second_shot();
    test_record_second();
    poll_events();
    touch_frame();
    { int rq = touch_request(); if (rq == 1) s_want_pause = true; else if (rq == 2) s_want_launcher = true; }
    second_frame();
    pad = read_pad();
    s_swallow &= pad;
    pad &= (uint16_t)~s_swallow;
    set_fast(s_fast);
    uint64_t t = SDL_GetTicksNS();
    if (s_last_wake && !s_fast_on) {
      uint64_t w = t - s_last_wake;
      s_work_ns += w;
      if (w > s_work_max) s_work_max = w;
    }
    if (!s_fast_on || t - s_last_present >= 16000000) {   /* fast: about 60 pictures a second */
      present_game();
      s_last_present = t;
    }
    if (!s_fast_on) s_present_ns += SDL_GetTicksNS() - t;
  }
  { static long d0 = -1, d1 = -1;                     /* HM_DUMP_FRAMES=a:b: every frame's picture and WRAM */
    if (d0 < 0) { const char *e = getenv("HM_DUMP_FRAMES"); d0 = 0; if (e) sscanf(e, "%ld:%ld", &d0, &d1); }
    if ((long)s_frame >= d0 && (long)s_frame <= d1) { char t[32]; snprintf(t, sizeof t, "fr%06ld", (long)s_frame); dump(t); } }
  { static int ws = -2; static uint32_t last; if (ws == -2) ws = getenv("HM_WATCH_SLOT") ? atoi(getenv("HM_WATCH_SLOT")) : -1;
    if (ws >= 0) {                                   /* tests: a slot's picture and place, when they change */
      uint32_t at = 0xB586 + 0x40 * (uint32_t)ws;
      int obj = g_ram[at + 0x12] | g_ram[at + 0x13] << 8;
      int shown = obj < 40 ? g_ram[0x19C + obj * 0x24 + 2] | g_ram[0x19C + obj * 0x24 + 3] << 8 : -1;
      uint32_t now = (uint32_t)(g_ram[at + 0x16] | g_ram[at + 0x17] << 8) << 20 ^ (uint32_t)(g_ram[at + 0x1A] | g_ram[at + 0x1B] << 8) << 10 ^ (g_ram[at + 0x1C] | g_ram[at + 0x1D] << 8)
                     ^ (uint32_t)shown << 7 ^ (uint32_t)obj << 3 ^ g_ram[at + 1];
      if (g_ram[at] && now != last)
        fprintf(stderr, "SLOT f=%llu sprite %03X obj %d shown %03X flags %02X xy %d %d\n", (unsigned long long)s_frame, g_ram[at + 0x16] | g_ram[at + 0x17] << 8,
                obj, shown, g_ram[at + 1], g_ram[at + 0x1A] | g_ram[at + 0x1B] << 8, g_ram[at + 0x1C] | g_ram[at + 0x1D] << 8);
      last = now;
    } }
  static int watch_wife = -1;
  if (watch_wife < 0) watch_wife = getenv("HM_WATCH_WIFE") != NULL;
  if (watch_wife) {                                 /* tests: the wife's slot ($13) showing a picture of hers */
    uint32_t at = 0xB586 + 0x40 * 0x13;
    if (g_ram[at]) {
      int obj = g_ram[at + 0x12] | g_ram[at + 0x13] << 8;
      int shown = obj < 40 ? (g_ram[0x19C + obj * 0x24 + 2] | g_ram[0x19C + obj * 0x24 + 3] << 8) : -1;
      if ((shown >= 0x2E2 && shown <= 0x2F7) || (shown >= 0x21E && shown <= 0x225))
        fprintf(stderr, "WIFE f=%llu map %02X shown %03X slot %03X\n", (unsigned long long)s_frame, g_ram[HM_MAP_ID], shown,
                g_ram[at + 0x16] | g_ram[at + 0x17] << 8);
    }
  }
  if (s_nsteps) pad |= script_tick();
  if (s_mods) pad = mods_mouse_pad(pad);
  if (s_mods) { bool key = s_bag_key || s_script_bag > 0; if (s_script_bag > 0) s_script_bag--; pad = mods_bag_pad(pad, key); }
  if (s_mods) pad = mods_feed_pad(pad);
  if (s_mods) pad = wife_pad(pad);
  if (s_mods) pad = goddess_pad(pad);
  if (s_mods) pad = suitors_pad(pad);
  native_set_pads(pad, 0);
  if (s_frame % 60 == 0) sram_save();
  if (s_quit) quit_now();
  if (s_mods && mods_endless_restore() && s_keep_ok) {
    free(s_load_buf);
    s_load_buf = malloc(s_keep_cap);
    if (s_load_buf) {
      memcpy(s_load_buf, s_keep_buf, s_keep_cap);
      s_load_len = s_keep_cap; s_load_regs = s_keep_regs;
      JUMP(J_ENDLESS);
    }
  }
  if (s_headless && s_load_slot) {                  /* the tests' "load" (the player's is the menu's, below) */
    int slot = s_load_slot;
    s_load_slot = 0;
    if (state_read_file(slot)) { fprintf(stderr, "state %d loaded\n", slot); JUMP(J_STATE); }
  }
  if (s_headless && s_script_menus) {               /* tests: the host's dialogs, driven by the script */
    if (s_mods && wife_dialog_wanted()) { script_menu(MENU_WIFE); native_set_pads(0, 0); }
    if (s_mods && goddess_dialog_wanted()) { script_menu(MENU_GODDESS); native_set_pads(0, 0); }
    if (s_mods && suitors_dialog_wanted()) { script_menu(MENU_SUITOR); native_set_pads(0, 0); }
    if (s_script_pause) {
      s_script_pause = false;
      if (pause_can_open()) { script_menu(MENU_PAUSE); native_set_pads(0, 0); }
      else fprintf(stderr, "script f=%llu pause: cannot open here\n", (unsigned long long)s_frame);
    }
  }
  if (s_headless) return;

  { const char *e = getenv("HM_EVENT_AT");          /* HM_EVENT_AT=frame:group:script (tests) */
    long fr; unsigned g, sc;
    if (e && sscanf(e, "%ld:%x:%x", &fr, &g, &sc) == 3 && fr == (long)s_frame) {
      HmRegs r = s_regs; r.d = 0; r.db = 0x7E; r.a = 0x15; r.x = (uint16_t)g; r.y = (uint16_t)sc;
      hm_StartEventScriptLong(g_ram, &r);
      fprintf(stderr, "event %X:%X started at %ld\n", g, sc, fr);
    } }
  { const char *e = getenv("HM_MENU_AT");            /* HM_MENU_AT=frame:p|l[,frame:p|l] (tests) */
    for (; e && *e; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) {
      const char *c = strchr(e, ':');
      if (atol(e) == (long)s_frame) { if (c && c[1] == 'p') s_want_pause = true; else s_want_launcher = true; }
    } }
  if (s_mods && wife_dialog_wanted()) { run_menu(MENU_WIFE, true); native_set_pads(0, 0); }
  if (s_mods && goddess_dialog_wanted()) { run_menu(MENU_GODDESS, true); native_set_pads(0, 0); }
  if (s_mods && suitors_dialog_wanted()) { run_menu(MENU_SUITOR, true); native_set_pads(0, 0); }
  if (s_want_pause) {
    s_want_pause = false;
    if (g_cfg.pause_menu && pause_can_open()) { run_menu(MENU_PAUSE, true); native_set_pads(0, 0); }
  }
  if (s_want_launcher) {
    s_want_launcher = false;
    launcher_in_game();
    native_set_pads(0, 0);
  }
  if (s_save_slot && s_cur_pc != 0x808083) {
    s_save_slot = 0;
    host_toast(T("States can be saved only while playing (not on the title or in the intro)."));
  }
  if (s_load_slot) {
    int slot = s_load_slot;
    s_load_slot = 0;
    if (state_read_file(slot)) {
      char t[96]; snprintf(t, sizeof t, T("State %d loaded."), slot);
      host_toast(t);
      JUMP(J_STATE);
    }
  }
  pace(true);
}

/* the start of a GameLoop frame: nothing of the game is half done */
static void at_clean_point(void)
{
  if (s_mods) wife_clean_point(g_ram, &s_regs);
  if (s_save_slot) { state_save_file(s_save_slot); s_save_slot = 0; }
  if (s_mods && mods_endless_keep()) {
    if (!s_keep_buf) { s_keep_cap = native_state_size(); s_keep_buf = malloc(s_keep_cap); }
    s_keep_ok = s_keep_buf && native_state_save(s_keep_buf, s_keep_cap);
    s_keep_regs = s_regs;
    mods_endless_kept(s_keep_ok);
  }
}

/* The game's letter sound (PrintTextFrame: effect 3, bank 6, $0A), for the
 * host's own text boxes (the wife's question). It speaks to the sound chip
 * with the game's own handshake (PlaySoundEffect, audio.c), but every wait
 * has a limit and the sound is simply skipped when the chip does not
 * answer: the menu may have opened while the game itself was in the middle
 * of a command (a lag frame), and then it must not be disturbed. */
static bool s_in_lag;
static bool apu_wait(uint8_t v)
{
  for (int i = 0; i < 60000; i++) {               /* about a quarter of a second of the chip's time */
    uint8_t a = hm_apu_read(0x2143), b = hm_apu_read(0x2143);
    if (a == b && hm_apu_read(0x2143) == v) return true;
  }
  return false;
}
void host_text_sound(void)
{
  if (!s_booted || s_headless || s_in_lag) return;
  void (*lag)(void) = g_native_lag_frame;
  g_native_lag_frame = NULL;                      /* no game frame inside these waits */
  if (apu_wait(1) && !(hm_apu_read(0x2140) & 0x10)) {          /* ready, not busy */
    hm_apu_write(0x2140, 0x0A); hm_apu_write(0x2141, 0); hm_apu_write(0x2142, 0); hm_apu_write(0x2143, 2);
    if (apu_wait(4)) {
      hm_apu_write(0x2143, 0);
      if (apu_wait(1)) {
        hm_apu_write(0x2140, 3); hm_apu_write(0x2141, 6); hm_apu_write(0x2142, 0x0A); hm_apu_write(0x2143, 2);
        apu_wait(8);
      }
    }
    hm_apu_write(0x2143, 0);
  }
  g_native_lag_frame = lag;
}

/* a frame that ends inside a wait for the sound chip (hw.c) */
static void lag_frame(void)
{
  s_in_lag = true;
  if (native_nmi_enabled()) {
    /* the NMI saves and restores everything; the C's live flags too */
    HmRegs keep = s_regs;
    hm_nmi(g_ram, &s_regs, 0x0000, s_regs.p);
    s_regs = keep;
  } else {
    end_of_frame(g_ram);
  }
  s_in_lag = false;
}

/* ── The routines the game goes on to ─────────────────────────────────── */
typedef void Fn(uint8_t *ram, HmRegs *r);
static Fn *routine_at(uint32_t pc)
{
  static const struct { uint32_t pc; Fn *fn; } T_[] = {
    { 0x82D75E, hm_IntroScreen }, { 0x82D80D, hm_IntroFrame },
    { 0x82D93F, hm_ParentsSceneFrame }, { 0x82E0EB, hm_NewFileScreenFrame },
    { 0x82D871, hm_IntroDemoCheck },
    { 0x82E1F1, hm_ContinueFileScreen }, { 0x82E337, hm_ContinueFileScreenFrame },
    { 0x82D1C0, hm_FirstDemo }, { 0x82D347, hm_DemoFrame },
    { 0x82D3C7, hm_DemoPresentation }, { 0x82D6C9, hm_DemoPresentationFrame },
    { 0x82E7F9, hm_StartFromNewGame }, { 0x82E7E9, hm_StartFromLoad },
    { 0x808083, hm_GameLoop },
    { 0x82E80C, hm_NamesScreen }, { 0x82E95F, hm_NamesScreenFrame },
    { 0x8080ED, hm_SetPlayerName }, { 0x80815F, hm_SetCowNameBought },
    { 0x8081D2, hm_SetCowNameBorn }, { 0x808254, hm_SetDogName },
    { 0x8082C6, hm_SetHorseName }, { 0x808338, hm_SetKid1Name }, { 0x8083AE, hm_SetKid2Name },
  };
  for (size_t i = 0; i < sizeof T_ / sizeof T_[0]; i++) if (T_[i].pc == pc) return T_[i].fn;
  return NULL;
}

/* ── The ROM ───────────────────────────────────────────────────────────── */
static uint8_t *load_rom(const char *path, uint32_t *size)
{
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  if (n <= 0) { fclose(f); return NULL; }
  uint8_t *d = malloc((size_t)n);
  if (!d || fread(d, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(d); return NULL; }
  fclose(f);
  long skip = (n % 1024) == 512 ? 512 : 0;       /* a copier's header */
  if (skip) memmove(d, d + skip, (size_t)(n - skip));
  *size = (uint32_t)(n - skip);
  return d;
}
static uint32_t crc32_of(const uint8_t *d, size_t n)
{
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; }
  return c ^ 0xFFFFFFFFu;
}
/* --saves <folder> (RecompLauncher's, so it can back them up): the diary
 * and the states of <rom>.sfc are <folder>/<rom>.srm, .st1 ... .st10. The
 * first time, those found next to the ROM are copied there (and left). */
static void copy_file(const char *from, const char *to)
{
  size_t n = 0;
  void *d = SDL_LoadFile(from, &n);
  if (!d) return;
  SDL_IOStream *o = SDL_IOFromFile(to, "wb");
  if (o) { SDL_WriteIO(o, d, n); SDL_CloseIO(o); }
  SDL_free(d);
}
static void saves_moved(void)
{
  char old[1100], name[600];
  snprintf(old, sizeof old, "%s", s_sram_path);
  const char *b = strrchr(old, '/'), *b2 = strrchr(old, '\\');
  if (b2 > b) b = b2;
  snprintf(name, sizeof name, "%s", b ? b + 1 : old);
  SDL_CreateDirectory(s_save_dir);
  size_t l = strlen(s_save_dir);
  bool sep = l && (s_save_dir[l - 1] == '/' || s_save_dir[l - 1] == '\\');
  snprintf(s_sram_path, sizeof s_sram_path, "%s%s%s", s_save_dir, sep ? "" : "/", name);
  SDL_PathInfo info;
  if (SDL_GetPathInfo(s_sram_path, &info)) return;      /* moved already */
  if (!SDL_GetPathInfo(old, &info)) return;             /* nothing to move */
  copy_file(old, s_sram_path);
  { char from[1200], to[1200];                          /* the bag's counts */
    snprintf(from, sizeof from, "%.*s.bag", (int)(strlen(old) - 4), old);
    snprintf(to, sizeof to, "%.*s.bag", (int)(strlen(s_sram_path) - 4), s_sram_path);
    if (SDL_GetPathInfo(from, &info)) copy_file(from, to); }
  for (int slot = 1; slot <= 10; slot++) {
    char from[1200], to[1200], ext[8];
    snprintf(ext, sizeof ext, ".st%d", slot);
    snprintf(from, sizeof from, "%.*s%s", (int)(strlen(old) - 4), old, ext);
    snprintf(to, sizeof to, "%.*s%s", (int)(strlen(s_sram_path) - 4), s_sram_path, ext);
    if (SDL_GetPathInfo(from, &info)) copy_file(from, to);
  }
}
/* the ROM at `path` in use, with its battery RAM */
static bool use_rom(const char *path)
{
  uint32_t size = 0;
  uint8_t *rom = load_rom(path, &size);
  if (!rom) return false;
  /* the community's mods (mods/), on this copy in memory; the routines
   * whose code they change run from the patched ROM (romcode.c) */
  char why[300];
  uint32_t orig_size = size;
  uint8_t *orig = malloc(size);
  if (orig) memcpy(orig, rom, size);
  int mods = modpack_apply(&rom, &size, why, sizeof why);
  /* the routines' addresses (routines.inc) are the USA ROM's: a mod's code
   * runs from the ROM only on that one */
  romcode_setup(orig, orig_size, mods && hm_rom_identify(orig, orig_size) == HM_ROM_USA ? rom : NULL, size);
  free(orig);
  if (why[0]) { char t[400]; snprintf(t, sizeof t, "%s %s", T("A mod could not be used:"), why); host_toast(t); }
  if (mods && s_log_path[0]) { FILE *lg = fopen(s_log_path, "a"); if (lg) { fprintf(lg, "mods %s\n", g_cfg.mods_on); fclose(lg); } }
  sram_save();
  free(s_rom);
  s_rom = rom; s_rom_size = size; s_rom_crc = crc32_of(rom, size);
  snprintf(s_rom_path, sizeof s_rom_path, "%s", path);
  snprintf(s_sram_path, sizeof s_sram_path, "%s", path);
  char *dot = strrchr(s_sram_path, '.');
  if (dot && !strchr(dot, '/') && !strchr(dot, '\\')) *dot = 0;
  strncat(s_sram_path, ".srm", sizeof s_sram_path - strlen(s_sram_path) - 1);
  if (s_save_dir[0]) saves_moved();
  memset(s_sram, 0, sizeof s_sram);
  FILE *f = fopen(s_sram_path, "rb");
  if (f) { size_t got = fread(s_sram, 1, SRAM_SIZE, f); (void)got; fclose(f); }
  memcpy(s_sram_saved, s_sram, SRAM_SIZE);
  bag_load();
  return true;
}
bool host_running(void) { return s_booted; }
/* the launcher's list of mods: what mod i alone does to the game's code
 * and the improvements, and which other mods change the same bytes (the
 * ROM to be played, read again) */
static uint8_t *mod_alone(int i, const uint8_t *orig, uint32_t size, uint32_t *sz)
{
  uint8_t *rom = malloc(size);
  if (!rom) return NULL;
  memcpy(rom, orig, size);
  *sz = size;
  if (modpack_apply_one(i, &rom, sz)) return rom;
  free(rom);
  return NULL;
}
bool host_mod_report(int i, ModReport *rep)
{
  memset(rep, 0, sizeof *rep);
  const char *path = s_booted ? s_rom_path : g_cfg.rom;
  uint32_t size = 0, sz = 0;
  uint8_t *orig = path[0] ? load_rom(path, &size) : NULL;
  if (!orig) return false;
  rep->version = hm_rom_identify(orig, size);
  rep->fits = modpack_fits(i, rep->version);
  if (!rep->fits || rep->version != HM_ROM_USA) { free(orig); return true; }   /* what it does: only on the USA ROM */
  uint8_t *rom = mod_alone(i, orig, size, &sz);
  bool ok = rom && romcode_report(orig, size, rom, sz, &rep->code);
  for (int j = 0; ok && j < modpack_count() && rep->n < 8; j++) {
    if (j == i || !modpack_get(j)->patches) continue;
    uint32_t sz2 = 0;
    uint8_t *other = mod_alone(j, orig, size, &sz2);
    if (!other) continue;
    bool both = false;
    for (uint32_t k = 0; k < size && k < sz && k < sz2 && !both; k++) both = rom[k] != orig[k] && other[k] != orig[k];
    if (both) rep->with[rep->n++] = j;
    free(other);
  }
  free(rom);
  free(orig);
  return ok;
}
const char *host_rom(void) { return s_rom_path; }

/* the system's file window (its answer may come on another thread) */
static SDL_AtomicInt s_dialog_done;
static char s_dialog_path[1024];
static void SDLCALL dialog_done(void *u, const char *const *files, int filter)
{
  (void)u; (void)filter;
  if (files && files[0]) { snprintf(s_dialog_path, sizeof s_dialog_path, "%s", files[0]); SDL_SetAtomicInt(&s_dialog_done, 1); }
}
void host_rom_dialog(void)
{
  static const SDL_DialogFileFilter filters[] = { { "SNES ROM (*.sfc, *.smc)", "sfc;smc" }, { "*", "*" } };
  SDL_ShowOpenFileDialog(dialog_done, NULL, s_window, filters, 2, config_dir(), false);
}
bool host_rom_dialog_result(char *out, size_t n)
{
  if (!SDL_GetAtomicInt(&s_dialog_done)) return false;
  snprintf(out, n, "%s", s_dialog_path);
  SDL_SetAtomicInt(&s_dialog_done, 0);
#ifdef SDL_PLATFORM_ANDROID
  /* Android answers with a content:// address, which only SDL can open: a
   * copy goes into the app's folder as rom.sfc (the diaries beside it) */
  if (!strncmp(out, "content://", 10)) {
    size_t size = 0;
    void *data = SDL_LoadFile(out, &size);
    char path[1100]; snprintf(path, sizeof path, "%srom.sfc", config_dir());
    if (data && size && SDL_SaveFile(path, data, size)) snprintf(out, n, "%s", path);
    SDL_free(data);
  }
#endif
  return true;
}

/* a window icon: the harvest moon over a hill, drawn here */
static void window_icon(void)
{
  static uint32_t px[32 * 32];
  ui_target(px, 32, 32);
  ui_rect(0, 0, 32, 32, UI_RGB(0x18204C));
  for (int y = 0; y < 32; y++)
    for (int x = 0; x < 32; x++) {
      int dx = x - 18, dy = y - 12;
      if (dx * dx + dy * dy <= 81) ui_px(x, y, dy > 3 ? UI_RGB(0xF2A23A) : UI_RGB(0xFFE28C));
      if (y > 24 - (int)(4 * SDL_sin(x * 0.2))) ui_px(x, y, UI_RGB(0x2E5426));
    }
  ui_rect(5, 18, 8, 7, UI_RGB(0x7E2620));
  for (int j = 0; j < 5; j++) ui_rect(4 + j, 17 - j, 10 - 2 * j, 1, UI_RGB(0x4A1614));
  SDL_Surface *s = SDL_CreateSurfaceFrom(32, 32, SDL_PIXELFORMAT_ARGB8888, px, 32 * 4);
  if (s) { SDL_SetWindowIcon(s_window, s); SDL_DestroySurface(s); }
}

static void boot(void)
{
  memset(&s_regs, 0, sizeof s_regs);
  s_regs.s = 0x1EFC; s_regs.p = 0x34; s_regs.pb = 0x00; s_regs.db = 0x00;
  g_hm_next = 0;
  if (s_nsteps) native_set_pads(script_tick(), 0);
  s_cur_pc = 0x808000;
  hm_RESET(g_ram, &s_regs);
  s_regs.s = 0x1F00;   /* RESET's stack (the rewrite gives the checker's own back) */
}

static void find_rom(const char *arg)
{
  if (arg) { snprintf(g_cfg.rom, sizeof g_cfg.rom, "%s", arg); return; }
  if (g_cfg.rom[0]) { FILE *f = fopen(g_cfg.rom, "rb"); if (f) { fclose(f); return; } }
  static const char *names[] = { "rom.sfc", "harvestmoon.sfc", "harvestmoon.smc", "Harvest Moon (USA).sfc" };
  const char *base = config_dir();
  for (int where = 0; where < 2; where++)
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
      char path[1100];
      snprintf(path, sizeof path, "%s%s", where ? base : "", names[i]);
      FILE *f = fopen(path, "rb");
      if (f) { fclose(f); snprintf(g_cfg.rom, sizeof g_cfg.rom, "%s", path); return; }
    }
}

int main(int argc, char **argv)
{
  const char *rom_arg = NULL, *script = NULL;
  int cli_scale = 0; bool cli_full = false, cli_limits = false, no_launcher = false, cli_mods = false, cli_ws = false;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
    else if (!strcmp(argv[i], "--headless")) s_headless = true;
    else if (!strcmp(argv[i], "--script-menus")) s_script_menus = true;   /* tests: see script_menu */
    else if (!strcmp(argv[i], "--dump-dir") && i + 1 < argc) s_dump_dir = argv[++i];
    else if (!strcmp(argv[i], "--scale") && i + 1 < argc) cli_scale = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--fullscreen")) cli_full = true;
    else if (!strcmp(argv[i], "--no-vsync")) s_cli_no_vsync = true;
    else if (!strcmp(argv[i], "--sprite-limits")) cli_limits = true;
    else if (!strcmp(argv[i], "--no-launcher")) no_launcher = true;
    else if (!strcmp(argv[i], "--mods")) cli_mods = true;
    else if (!strcmp(argv[i], "--widescreen")) cli_ws = true;
    else if (!strcmp(argv[i], "--wav") && i + 1 < argc) s_wav = fopen(argv[++i], "wb");
    else if (!strcmp(argv[i], "--game") && i + 1 < argc) rom_arg = argv[++i];   /* the ROM, named (as RecompLauncher passes it) */
    else if (!strcmp(argv[i], "--saves") && i + 1 < argc) snprintf(s_save_dir, sizeof s_save_dir, "%s", argv[++i]);   /* (as RecompLauncher passes it) */
    else if (argv[i][0] != '-') rom_arg = argv[i];
  }
  if (s_headless && !cli_mods) {
    /* the tests: the game alone, as the console runs it */
    config_defaults(&g_cfg);
    g_cfg.widescreen = cli_ws; g_cfg.pause_menu = g_cfg.endless = false;
    s_mods = cli_ws;
  } else {
    config_load();
    char path[1100]; snprintf(path, sizeof path, "%sconfig.ini", config_dir());
    FILE *f = fopen(path, "r");
    if (f) fclose(f); else if (!s_headless) config_save();       /* the first start: write both files */
    if (cli_ws) g_cfg.widescreen = true;
  }
  if (cli_scale >= 1 && cli_scale <= 6) g_cfg.scale = cli_scale;
  if (cli_full) g_cfg.fullscreen = true;
  if (cli_limits) g_cfg.sprite_limits = true;
  i18n_set(g_cfg.language);
  find_rom(rom_arg);
  if (script) script_load(script);
  { const char *e = getenv("HM_PPU_FLAGS"); if (e) g_native_ppu_flags = (uint32_t)strtoul(e, NULL, 0); }
  if (g_cfg.sprite_limits) g_native_ppu_flags &= ~8u;
  if (s_headless) screen_shape(0);
  s_fw = s_mods ? mods_field_width() : W;

#ifdef SDL_PLATFORM_ANDROID
  /* the back button reaches the game (the launcher, or back in a menu);
   * the game lies on its side; always the whole screen */
  SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
  SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
  g_cfg.fullscreen = true;
#endif
  if (!s_headless) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
      fprintf(stderr, "SDL: %s\n", SDL_GetError());
      return 1;
    }
    screen_shape(SDL_GetPrimaryDisplay());          /* widescreen: as wide as the screen */
    s_fw = s_mods ? mods_field_width() : W;
#ifdef SDL_PLATFORM_ANDROID
    SDL_WindowFlags wflags = SDL_WINDOW_FULLSCREEN;
#else
    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE;
#endif
    int win_w = s_fw * g_cfg.scale, win_h = H * g_cfg.scale;
    window_fit(&win_w, &win_h);
    { const char *e = getenv("HM_TEST_WINDOW"); if (e) sscanf(e, "%dx%d", &win_w, &win_h); }   /* tests: a phone's shape */
    if (!SDL_CreateWindowAndRenderer("Harvest Moon", win_w, win_h, wflags,
                                     &s_window, &s_renderer)) {
      fprintf(stderr, "SDL: %s\n", SDL_GetError());
      return 1;
    }
    window_icon();
    if (!g_cfg.fullscreen && !getenv("HM_TEST_WINDOW")) window_resize(s_fw * g_cfg.scale, H * g_cfg.scale);   /* its frame's size is known now: all of it on the screen */
    SDL_RaiseWindow(s_window);   /* started by another program (RecompLauncher): in front, so the pad reaches it */
    /* the pace: on a 60 Hz screen, the game at the screen's own rate (each
     * frame shown once, evenly; the sound follows, 0.16 % off at most),
     * with vsync unless it is turned off; on other screens, our own clock */
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(s_window));
    float hz = mode ? mode->refresh_rate : 0;
    s_screen60 = hz >= 58.5f && hz <= 61.5f;
    if (s_screen60) { s_hz = hz; s_period_ns = (uint64_t)(1e9 / hz); }
    const char *rname = SDL_GetRendererName(s_renderer);
    s_soft = rname && !strcmp(rname, "software") && !getenv("HM_TEST_NOT_SOFT");   /* tests: the other way too, without a screen */
    snprintf(s_log_path, sizeof s_log_path, "%sHarvestMoonNative.log", config_dir());
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 32000 };
    s_audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (s_audio) {
      static int16_t quiet[2 * 1600];                   /* 50 ms of silence first: room for the pace to wobble */
      SDL_PutAudioStreamData(s_audio, quiet, sizeof quiet);
      SDL_ResumeAudioStreamDevice(s_audio);
    }
    else fprintf(stderr, "no sound: %s\n", SDL_GetError());
    host_apply_video();
    host_apply_sound();
    FILE *lg = fopen(s_log_path, "w");
    if (lg) {
      fprintf(lg, "HarvestMoonNative " HM_NATIVE_VERSION "\nrenderer %s, screen %.2f Hz, vsync %s\n", rname ? rname : "?", hz, s_vsync ? "on" : "off");
      fclose(lg);
    }
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    if (ids && n) s_gamepad = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
#ifdef SDL_PLATFORM_ANDROID
    touch_init(s_gamepad == NULL, game_mouse);   /* a phone: the controls from the start */
#else
    touch_init(false, game_mouse);               /* a touch screen: when it is touched */
#endif
    second_init();
  }

  /* the launcher first (unless it is turned off and the ROM is there) */
  for (;;) {
    char why[200] = "";
    bool ok = g_cfg.rom[0] && launcher_rom_ok(g_cfg.rom, why, sizeof why);
    if (s_headless) {
      if (!ok || !use_rom(g_cfg.rom)) {
        fprintf(stderr, "Harvest Moon: no ROM. Put your rom.sfc next to the program, or pass its path.\n");
        return 1;
      }
      break;
    }
    if (ok && (no_launcher || !g_cfg.show_launcher) && use_rom(g_cfg.rom)) break;
    int r = run_menu(MENU_LAUNCHER, false);
    if (r == LA_UPDATED) s_new_version = argv;
    if (r == LA_QUIT || r == LA_UPDATED) quit_now();
    if (g_cfg.rom[0] && launcher_rom_ok(g_cfg.rom, NULL, 0) && use_rom(g_cfg.rom)) break;
    host_toast(T("That ROM could not be opened."));
    no_launcher = false;
  }
  if (s_log_path[0]) { FILE *lg = fopen(s_log_path, "a"); if (lg) { fprintf(lg, "rom %s\n", s_rom_path); fclose(lg); } }
  if (!native_hw_init(s_rom, s_rom_size, s_sram, SRAM_SIZE)) { fprintf(stderr, "out of memory\n"); return 1; }
  if (!s_headless && g_cfg.fullscreen && !g_cfg.mouse) SDL_HideCursor();

  g_hm_frame_hook = end_of_frame;
  g_native_lag_frame = lag_frame;
  achievements_init();
  s_booted = true;
  switch ((s_jump = SET_JUMP())) {
  case J_START: boot(); break;
  case J_SWITCH:
    if (!use_rom(g_cfg.rom)) host_toast(T("That ROM could not be opened."));
    /* fall through */
  case J_RESET:
    if (s_jump == J_RESET && modpack_changed()) {             /* the mods turned on or off: the ROM again */
      char again[sizeof s_rom_path];
      snprintf(again, sizeof again, "%s", s_rom_path);
      if (!use_rom(again)) host_toast(T("That ROM could not be opened."));
    }
    sram_save();
    native_hw_reset(s_rom, s_rom_size);
    mods_reset();
    s_want_launcher = s_want_pause = false; s_save_slot = s_load_slot = 0;
    boot();
    break;
  case J_STATE:
  case J_ENDLESS:
    native_state_load(s_load_buf, s_load_len);
    if (s_jump == J_STATE) achievements_state_loaded();
    if (s_jump == J_ENDLESS) mods_endless_restored();
    s_regs = s_load_regs;
    g_hm_next = 0x808083;
    s_want_launcher = s_want_pause = false;
    s_next_tick = 0;
    break;
  }
  for (;;) {
    uint32_t pc = g_hm_next;
    Fn *fn = routine_at(pc);
    if (!fn) {
      fprintf(stderr, "native: the game went to $%06X, which this build does not know\n", (unsigned)pc);
      sram_save();
      return 3;
    }
    s_cur_pc = pc;
    if (pc == 0x808083) at_clean_point();
    g_hm_next = 0;
    fn(g_ram, &s_regs);
  }
}
