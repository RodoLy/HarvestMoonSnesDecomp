/*
 * launcher.c — the native build's launcher, in the look of the game.
 *
 * Before the game starts it is the program's first screen, on a farm on a
 * sunny day; in the game it opens over the last picture
 * (Escape, or the pad's L3 or Guide button) with the game standing still. Its pages:
 *   Change ROM    (by itself the first time, when no ROM is found) the
 *                 ROMs found next to the program (and in roms/), or any
 *                 other picked with the system's file window; each is
 *                 checked (its header, its CRC) and the choice is
 *                 remembered. In the game another one starts it again.
 *   Options       two tabs: the screen (window, full screen, widescreen,
 *                 the picture, vsync, sprites) and the rest (volume, fast
 *                 forward, language, this menu at start).
 *   Controls      the keys and the gamepad's buttons for each SNES button,
 *                 the gamepads connected (and which one plays).
 *   Improvements  the recompilation's quality-of-life features, by theme
 *                 (general, the farm, love and family), and cheats.
 *   Save states   (in the game) ten slots.
 * Everything is saved at once in config.ini / keybinds.ini.
 *
 * Drawn on a canvas at the console's resolution (ui.c), with the menus'
 * wooden frames, parchment and the pointing hand, so it has the game's own
 * size of pixels. Keyboard (arrows, Enter, Escape, and the game's keys),
 * gamepad and mouse all work.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "mods.h"
#include "i18n.h"
#include "launcher.h"
#include "modpack.h"
#include "native.h"
#include "second.h"
#include "touch.h"
#include "ui.h"
#include "update.h"

enum { P_MAIN, P_GAMES, P_OPTIONS, P_CONTROLS, P_MODS, P_PACKS, P_STATES, NPAGES };
enum { K_ACTION, K_TOGGLE, K_CHOICE, K_SLIDER, K_KEY, K_PAD };
enum {
  A_PLAY = 1, A_GAMES, A_OPTIONS, A_CONTROLS, A_MODS, A_STATES, A_RESET, A_QUIT, A_BROWSE,
  A_DEFAULT_OPTIONS, A_DEFAULT_KEYS, A_DEFAULT_PAD, A_DEFAULT_ALL, A_NEWS, A_HOTKEYS, A_PADHELP, A_PACKS, A_PACKDIR, A_PACKHELP,
  A_GAME = 100, A_SLOT = 200,
};
enum {
  V_FULLSCREEN = 1, V_SCALE, V_PICTURE, V_VSYNC, V_WIDESCREEN, V_SPRITES, V_VOLUME, V_FF, V_LANG,
  V_SHOWLAUNCHER, V_FASTTEXT, V_DAYLEN, V_PAUSE, V_ENDLESS, V_MONEY, V_STAMINA,
  V_CLOCK, V_STOCK, V_BAGS, V_WEATHER, V_PADSEL, V_CROPS, V_SEEDS, V_MOUSE, V_BAG, V_TOUCH, V_SECOND, V_WIFE, V_CLOTHES, V_FILTER, V_GODDESS, V_SUITORS, V_HANDFEED, V_ZOOM, V_ZOOMIN, V_BYPLACE, V_TEXTSIZE,
  V_PLACE = 900,          /* + the place outside (PLACE_..., config.h) */
  V_PACK = 1000,          /* + the mod's place (modpack.c) */
};

typedef struct {
  int kind, id;
  const char *label, *desc;
  const char *choices[12];
  int n;                  /* choices; a slider's top */
  char value[96];         /* the right-hand text (keys, buttons, games) */
  bool lit, dim;
  uint32_t mark;          /* a coloured dot before the label (games), 0 none */
} Item;

typedef struct {
  char path[1024], file[256], title[24];
  uint32_t size, crc;
  int verdict;            /* 2 / 3 / 4 the known ROMs (USA / Europe / Japan), 1 another Harvest Moon, 0 another game, -1 unreadable,
                             -2 a compressed file (.zip, .7z, .rar, .gz): to extract first */
} Game;

static struct {
  bool in_game;
  int page, tab[NPAGES], sel[NPAGES], scroll[NPAGES];
  int wait;               /* 1 a key, 2 a pad button, for button wait_i */
  int wait_i;
  uint32_t wait_frames;
  int confirm, confirm_sel;   /* an A_* asking yes / no */
  int confirm_arg;
  Game games[40];
  int ngames;
  bool no_rom;            /* the ROM page is open because there is none yet: Quit on it, and nothing to go back to */
  int slot;
  uint32_t frame;
  Item items[48];
  int nitems;
  struct Hit { int x, y, w, h, i; } hits[48];
  int nhits;
  struct Hit tabhits[4];  /* the header's tabs (a click or a tap there) */
  int ntabhits;
  struct { int x, y, w, h, v; } chits[2];
  /* a newer release (update.c), and "what's new" after updating */
  bool has_update;
  bool update_dismissed;           /* "Later": hidden until the program opens again */
  bool banner_focus;               /* the pad / keys are on the banner, not the menu */
  int banner_sel;                  /* 0 Update, 1 Later */
  char update_ver[32], update_url[256];
  struct Hit banner_hits[2];
  bool updating;                   /* the window of an update over everything: how it goes, or why it did not */
  bool news;                       /* the window with what a version brought: after an update, or from Options */
  int news_i, news_top;            /* the version, and the first line in view */
  struct Hit news_hits[5];         /* NEWS_* */
} L;

/* ── The ROMs ────────────────────────────────────────────────────────── */
static uint32_t crc32(const uint8_t *d, size_t n)
{
  static uint32_t t[256];
  if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; }
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}
enum { KNOWN_CRC = 0xF829129Eu,          /* Harvest Moon (USA), 2 MB */
       KNOWN_CRC_EUROPE = 0xD54E1452u,    /* Harvest Moon (Europe), 2 MB: played through src/romver.c */
       KNOWN_CRC_JAPAN = 0xD10C3CFAu };   /* Bokujou Monogatari (Japan), 2 MB: the same, its title in kana */

static void inspect(Game *g)
{
  const char *b = strrchr(g->path, '/'), *b2 = strrchr(g->path, '\\');
  if (b2 > b) b = b2;
  snprintf(g->file, sizeof g->file, "%s", b ? b + 1 : g->path);
  g->verdict = -1; g->title[0] = 0; g->size = 0; g->crc = 0;
  FILE *f = fopen(g->path, "rb");
  if (!f) return;
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  if (n < 8 || n > 64 << 20) { fclose(f); g->verdict = 0; return; }
  uint8_t *d = malloc((size_t)n);
  if (!d) { fclose(f); return; }
  size_t got = fread(d, 1, (size_t)n, f);
  fclose(f);
  if (got != (size_t)n) { free(d); return; }
  /* a ROM still in its download's archive: say so instead of "not Harvest Moon" */
  if ((d[0] == 'P' && d[1] == 'K' && d[2] == 3 && d[3] == 4) || !memcmp(d, "7z\xBC\xAF\x27\x1C", 6) ||
      !memcmp(d, "Rar!", 4) || (d[0] == 0x1F && d[1] == 0x8B)) {
    g->verdict = -2; g->size = (uint32_t)n; free(d); return;
  }
  if (n < 0x8000 || n > 8 << 20) { free(d); g->verdict = 0; return; }
  long skip = (n % 1024) == 512 ? 512 : 0;
  const uint8_t *rom = d + skip;
  g->size = (uint32_t)(n - skip);
  g->crc = crc32(rom, g->size);
  int k = 0;
  for (int i = 0; i < 21; i++) { uint8_t c = rom[0x7FC0 + i]; g->title[k++] = (c >= 32 && c < 127) ? (char)c : ' '; }
  while (k && g->title[k - 1] == ' ') k--;
  g->title[k] = 0;
  if (g->crc == KNOWN_CRC_JAPAN) snprintf(g->title, sizeof g->title, "BOKUJOU MONOGATARI");   /* (its own is in kana) */
  g->verdict = g->crc == KNOWN_CRC ? 2 : g->crc == KNOWN_CRC_EUROPE ? 3 : g->crc == KNOWN_CRC_JAPAN ? 4 : !strncmp(g->title, "HARVEST MOON", 12) ? 1 : 0;
  free(d);
}
static const char *verdict_text(int v)
{
  return v == 2 ? T("Harvest Moon (USA): checked, ready to play.")
       : v == 3 ? T("Harvest Moon (Europe): checked, ready to play.")
       : v == 4 ? T("Bokujou Monogatari (Japan): checked, ready to play.")
       : v == 1 ? T("Another version of Harvest Moon: it may work (the program follows the USA one).")
       : v == 0 ? T("Not Harvest Moon: this program only plays Harvest Moon (SNES).")
       : v == -2 ? T("A compressed file (.zip / .7z): extract it first and choose the .sfc or .smc inside.")
       : T("The file could not be read.");
}
bool launcher_rom_ok(const char *path, char *out, size_t n)
{
  static Game g;
  snprintf(g.path, sizeof g.path, "%s", path);
  inspect(&g);
  if (out) snprintf(out, n, "%s", verdict_text(g.verdict));
  return g.verdict >= 1;
}
static bool have_rom(void) { return g_cfg.rom[0] && launcher_rom_ok(g_cfg.rom, NULL, 0); }
static void add_game(const char *path)
{
  if (L.ngames == (int)(sizeof L.games / sizeof L.games[0])) return;
  for (int i = 0; i < L.ngames; i++) if (!strcmp(L.games[i].path, path)) return;
  Game *g = &L.games[L.ngames];
  snprintf(g->path, sizeof g->path, "%s", path);
  inspect(g);
  if (g->verdict == -1) return;
  for (int i = 0; i < L.ngames; i++)             /* the same file reached two ways */
    if (L.games[i].crc == g->crc && !strcmp(L.games[i].file, g->file)) return;
  L.ngames++;
}
static void scan_dir(const char *dir)
{
  static const char *pats[] = { "*.sfc", "*.smc", "*.zip", "*.7z" };
  for (int p = 0; p < 4; p++) {
    int n = 0;
    char **list = SDL_GlobDirectory(*dir ? dir : ".", pats[p], SDL_GLOB_CASEINSENSITIVE, &n);
    if (!list) continue;
    for (int i = 0; i < n; i++) {
      char full[1200];
      size_t dl = strlen(dir);
      snprintf(full, sizeof full, "%s%s%s", dir, (dl && dir[dl - 1] != '/' && dir[dl - 1] != '\\') ? "/" : "", list[i]);
      add_game(full);
    }
    SDL_free(list);
  }
}
static void scan_games(void)
{
  L.ngames = 0;
  if (g_cfg.rom[0]) add_game(g_cfg.rom);
  for (int i = 0; i < g_cfg.ngames; i++) add_game(g_cfg.games[i]);
  const char *base = config_dir();
  scan_dir(base);
  char roms[1100]; snprintf(roms, sizeof roms, "%sroms", base);
  scan_dir(roms);
  char *cwd = SDL_GetCurrentDirectory();          /* and where it was started from */
  if (cwd && strcmp(cwd, base)) scan_dir("");
  SDL_free(cwd);
}
/* ── Values ──────────────────────────────────────────────────────────── */
static const int kFF[4] = { 2, 3, 4, 6 };
static const char *kLangs[3] = { "en", "es", "it" };
static int place_of(int v, const int *list, int n) { for (int i = 0; i < n; i++) if (list[i] == v) return i; return -1; }
/* a zoom that may have none of its own (0, the first choice): indoors, a place's */
static int own_zoom_at(int zoom) { int i = place_of(zoom, kZooms, ZOOMS); return !zoom ? 0 : i < 0 ? -1 : i + 1; }
static int get_value(int id)
{
  const Config *c = &g_cfg;
  switch (id) {
  case V_FULLSCREEN: return c->fullscreen;
  case V_SCALE: return c->scale - 1;
  case V_PICTURE: return c->smooth ? 2 : c->exact_pixels;
  case V_VSYNC: return c->vsync;
  case V_WIDESCREEN: return c->widescreen;
  case V_ZOOM: return place_of(c->zoom, kZooms, ZOOMS);
  case V_ZOOMIN: return own_zoom_at(c->zoom_indoors);
  case V_BYPLACE: return c->zoom_by_place;
  case V_TEXTSIZE: return place_of(c->text_size, kTextSizes, TEXT_SIZES);
  case V_SPRITES: return c->sprite_limits;
  case V_VOLUME: return c->volume / 10;
  case V_FF: for (int i = 0; i < 4; i++) if (kFF[i] == c->ff_speed) return i; return 1;
  case V_LANG: for (int i = 0; i < 3; i++) if (!strcmp(kLangs[i], c->language)) return i; return 0;
  case V_SHOWLAUNCHER: return c->show_launcher;
  case V_FASTTEXT: return c->fast_text;
  case V_DAYLEN: return c->day_length;
  case V_PAUSE: return c->pause_menu;
  case V_ENDLESS: return c->endless;
  case V_CROPS: return c->walk_crops;
  case V_SEEDS: return c->single_seed;
  case V_MOUSE: return c->mouse;
  case V_BAG: return c->crop_bag;
  case V_HANDFEED: return c->hand_feed;
  case V_MONEY: return c->money;
  case V_STAMINA: return c->stamina;
  case V_CLOCK: return c->freeze_clock;
  case V_STOCK: return c->stock;
  case V_BAGS: return c->bags;
  case V_WEATHER: return c->weather;
  case V_PADSEL: return host_gamepad_current();
  case V_TOUCH: return c->touch;
  case V_WIFE: return c->wife_help;
  case V_CLOTHES: return c->wife_clothes;
  case V_FILTER: return c->filter;
  case V_GODDESS: return c->goddess;
  case V_SUITORS: return c->male_suitors;
  case V_SECOND: return c->second_screen;
  }
  if (id >= V_PACK) { const ModPack *m = modpack_get(id - V_PACK); return m && m->on; }
  if (id >= V_PLACE) return own_zoom_at(c->place_zoom[id - V_PLACE]);
  return 0;
}
static void set_value(int id, int v)
{
  Config *c = &g_cfg;
  switch (id) {
  case V_FULLSCREEN: c->fullscreen = v; break;
  case V_SCALE: c->scale = v + 1; break;
  case V_PICTURE: c->exact_pixels = v == 1; c->smooth = v == 2; break;
  case V_VSYNC: c->vsync = v; break;
  case V_WIDESCREEN: c->widescreen = v; break;
  case V_ZOOM: c->zoom = kZooms[v]; break;
  case V_ZOOMIN: c->zoom_indoors = v ? kZooms[v - 1] : 0; break;
  case V_BYPLACE: c->zoom_by_place = v; break;
  case V_TEXTSIZE: c->text_size = kTextSizes[v]; break;
  case V_SPRITES: c->sprite_limits = v; break;
  case V_VOLUME: c->volume = v * 10; break;
  case V_FF: c->ff_speed = kFF[v]; break;
  case V_LANG: snprintf(c->language, sizeof c->language, "%s", kLangs[v]); host_apply_language(); break;
  case V_SHOWLAUNCHER: c->show_launcher = v; break;
  case V_FASTTEXT: c->fast_text = v; break;
  case V_DAYLEN: c->day_length = v; break;
  case V_PAUSE: c->pause_menu = v; break;
  case V_ENDLESS: c->endless = v; break;
  case V_CROPS: c->walk_crops = v; break;
  case V_SEEDS: c->single_seed = v; break;
  case V_MOUSE: c->mouse = v; break;
  case V_BAG: c->crop_bag = v; break;
  case V_HANDFEED: c->hand_feed = v; break;
  case V_MONEY: c->money = v; break;
  case V_STAMINA: c->stamina = v; break;
  case V_CLOCK: c->freeze_clock = v; break;
  case V_STOCK: c->stock = v; break;
  case V_BAGS: c->bags = v; break;
  case V_WEATHER: c->weather = v; break;
  case V_PADSEL: host_gamepad_select(v); return;
  case V_TOUCH: c->touch = v; break;
  case V_WIFE: c->wife_help = v; break;
  case V_CLOTHES: c->wife_clothes = v; break;
  case V_FILTER: c->filter = v; break;
  case V_GODDESS: c->goddess = v; break;
  case V_SUITORS: c->male_suitors = v; break;
  case V_SECOND: c->second_screen = v; second_apply(); break;
  }
  if (id >= V_PACK) {
    modpack_set(id - V_PACK, v);
    if (L.in_game) host_toast(modpack_changed() ? T("Restart the game to apply the mods.") : T("The mods are as the game started with."));
    return;
  }
  if (id >= V_PLACE) c->place_zoom[id - V_PLACE] = v ? kZooms[v - 1] : 0;
  host_apply_video();
  host_apply_sound();
  config_save();
}

/* ── The pages' rows ─────────────────────────────────────────────────── */
static Item *add(int kind, int id, const char *label, const char *desc)
{
  Item *it = &L.items[L.nitems++];
  memset(it, 0, sizeof *it);
  it->kind = kind; it->id = id; it->label = label; it->desc = desc;
  return it;
}
static void toggle(int id, const char *label, const char *desc) { add(K_TOGGLE, id, T(label), T(desc)); }
static Item *choice(int id, const char *label, const char *desc, int n, ...)
{
  Item *it = add(K_CHOICE, id, T(label), T(desc));
  va_list ap; va_start(ap, n);
  for (int i = 0; i < n && i < 12; i++) it->choices[i] = va_arg(ap, const char *);
  va_end(ap);
  it->n = n;
  return it;
}

/* the picture's shape, in Options and in Improvements */
static void widescreen_choice(void)
{
  choice(V_WIDESCREEN, "Widescreen", "Shows more of the map at the sides instead of black bars, in the shape you choose: your screen's or another one. Small rooms keep their size, in the middle.",
         WIDE_COUNT, T("Off"), T("As the screen"), "16:10", "16:9", "21:9", "32:9");
}

/* the camera's zoom and the dialogues' size */
static void size_choices(void)
{
  Item *it = choice(V_ZOOM, "Camera zoom", "How near the map is seen. Less than 100%: more of it on every side; more than 100%: larger. Also with the - and + keys, or Ctrl and the mouse's wheel, while you play.",
                    ZOOMS, "50%", "60%", "70%", "80%", "90%", "100%", "110%", "125%", "150%", "175%", "200%");
  snprintf(it->value, sizeof it->value, "%d%%", g_cfg.zoom);
  it = choice(V_ZOOMIN, "Indoor zoom", "The zoom inside houses, shops, the barn, the coop and the caves. As outside: Camera zoom is used everywhere. With one of its own, the - and + keys change this one while you are inside.",
              ZOOMS + 1, T("As outside"), "50%", "60%", "70%", "80%", "90%", "100%", "110%", "125%", "150%", "175%", "200%");
  snprintf(it->value, sizeof it->value, "%d%%", g_cfg.zoom_indoors);
  toggle(V_BYPLACE, "Remember zoom per place", "Each place outside keeps a zoom of its own: choose them here, or change it with the - and + keys while you are there. It is back whenever you are, in every season.");
  int here = L.in_game ? mods_zoom_place() : -1;
  for (int i = 0; g_cfg.zoom_by_place && i < PLACES; i++) {
    if (i != here && (i == PLACE_SPRING || i == PLACE_SKY || i == PLACE_WEDDING)) continue;   /* those of one night or one scene: only then */
    it = choice(V_PLACE + i, kPlaceZooms[i], "This place's zoom, the same in every season. As the camera: it follows Camera zoom. The dot marks where you are now.",
                ZOOMS + 1, T("As the camera"), "50%", "60%", "70%", "80%", "90%", "100%", "110%", "125%", "150%", "175%", "200%");
    snprintf(it->value, sizeof it->value, "%d%%", g_cfg.place_zoom[i]);
    if (i == here) it->mark = C_GREEN;
  }
  it = choice(V_TEXTSIZE, "Dialogue size", "The size of the text boxes, whatever the camera's zoom; under 100%, the pause menu's too. Larger than 100% needs a wide picture (Widescreen).",
              TEXT_SIZES, "50%", "60%", "70%", "80%", "90%", "100%", "110%", "125%", "150%");
  snprintf(it->value, sizeof it->value, "%d%%", g_cfg.text_size);
}

static const char *key_name(SDL_Scancode k)
{
  switch (k) {
  case SDL_SCANCODE_UNKNOWN: return T("(none)");
  case SDL_SCANCODE_UP: return T("Up");
  case SDL_SCANCODE_DOWN: return T("Down");
  case SDL_SCANCODE_LEFT: return T("Left");
  case SDL_SCANCODE_RIGHT: return T("Right");
  case SDL_SCANCODE_RETURN: return "Enter";
  case SDL_SCANCODE_RSHIFT: return T("Right Shift");
  case SDL_SCANCODE_LSHIFT: return T("Left Shift");
  case SDL_SCANCODE_RCTRL: return T("Right Ctrl");
  case SDL_SCANCODE_LCTRL: return T("Left Ctrl");
  case SDL_SCANCODE_SPACE: return T("Space");
  default: break;
  }
  const char *n = SDL_GetScancodeName(k);
  return n && *n ? n : "?";
}

/* what a mod does, for its line in the list (host_mod_report: its code,
 * the improvements, the other mods that change the same bytes); kept per
 * mod folder and ROM, worked out once */
static bool s_mod_fits[MAX_PACKS];
static bool mod_fits(int i) { return i < 0 || i >= MAX_PACKS || s_mod_fits[i]; }
static void mod_what(int i, char *out, size_t n)
{
  static struct { char folder[128], rom[1024]; ModReport r; bool ok; } cache[MAX_PACKS];
  const ModPack *m = modpack_get(i);
  const char *rom = host_running() ? host_rom() : g_cfg.rom;
  if (!m || i >= MAX_PACKS) { out[0] = 0; return; }
  if (strcmp(cache[i].folder, m->folder) || strcmp(cache[i].rom, rom)) {
    snprintf(cache[i].folder, sizeof cache[i].folder, "%s", m->folder);
    snprintf(cache[i].rom, sizeof cache[i].rom, "%s", rom);
    cache[i].ok = host_mod_report(i, &cache[i].r);
  }
  out[0] = 0;
  s_mod_fits[i] = !cache[i].ok || cache[i].r.fits;
  if (!cache[i].ok) return;
  const ModReport *r = &cache[i].r;
  const RomcodeReport *c = &r->code;
  size_t at = 0;
#define ADD(...) do { if (at < n) at += (size_t)snprintf(out + at, n - at, __VA_ARGS__); } while (0)
  /* the ROM it is for (mod.ini ROM =; USA when it says nothing) */
  static const char *const kRom[] = { "USA", "Europe", "Japan" };
  char roms[120] = "";
  int nroms = 0, last = 0;
  for (int v = 0; v < 3; v++) if (m->roms >> v & 1) { nroms++; last = v; }
  for (int v = 0, k = 0; v < 3; v++)
    if (m->roms >> v & 1) {
      snprintf(roms + strlen(roms), sizeof roms - strlen(roms), "%s%s", k == 0 ? "" : v == last ? T(" and ") : ", ", T(kRom[v]));
      k++;
    }
  if (c->routines) ADD(T("Only for the %s ROM."), T(kRom[0]));   /* a code mod: the routines are the USA ROM's */
  else ADD(T(nroms > 1 ? "For the %s ROMs." : m->roms_stated ? "For the %s ROM." : "For the %s ROM (assumed)."), roms);
  if (!r->fits) {
    ADD(" ");
    ADD(T("Not applied: this ROM is %s."), r->version >= 0 && r->version < 3 ? T(kRom[r->version]) : T("another one"));
    return;
  }
  if (r->version != 0) return;                       /* what it does: worked out on the USA ROM only */
  ADD(" ");
  if (!c->routines) ADD("%s", T("Changes only data (text, pictures, maps): the improvements are not affected."));
  else {
    ADD("%s", T("Changes the code."));
    const char *ok[3], *lost[3]; int nok = 0, nlost = 0;
#define PUT(works, name) do { if (works) ok[nok++] = (name); else lost[nlost++] = (name); } while (0)
    if (c->bag) { PUT(c->bag_ok, T("crop bag")); PUT(c->bag_ok, T("walking through crops")); }
    if (c->seeds) PUT(c->seeds_ok, T("one seed at a time"));
#undef PUT
    if (!nok && !nlost) ADD(" %s", T("The improvements are not affected."));
    else if (!nlost && c->known) { ADD(" "); ADD(T("Improvements adapted only to %s: all work."), ROMCODE_ADAPTED_TO); }
    else for (int pass = 0; pass < 2; pass++) {
      const char **list = pass ? lost : ok; int k = pass ? nlost : nok;
      if (!k) continue;
      char names[200] = "";
      for (int j = 0; j < k; j++)
        snprintf(names + strlen(names), sizeof names - strlen(names), "%s%s", j == 0 ? "" : j == k - 1 ? T(" and ") : ", ", list[j]);
      ADD(" ");
      ADD(pass ? T("Improvements adapted only to %s: %s do not work with this mod or version.") : T("Improvements adapted only to %s: %s work."), ROMCODE_ADAPTED_TO, names);
    }
  }
  for (int k = 0; k < r->n; k++) {
    const ModPack *o = modpack_get(r->with[k]);   /* only the ones turned on matter */
    if (o && o->on && m->on) { ADD(" "); ADD(T("Overlaps %s: the last one on wins."), o->name); }
  }
#undef ADD
}

static void build(void)
{
  L.nitems = 0;
  Config *c = &g_cfg;
  switch (L.page) {
  case P_MAIN:
    if (L.in_game) {
      add(K_ACTION, A_PLAY, T("Back to the game"), T("Close this menu and go on playing."));
      add(K_ACTION, A_STATES, T("Save states"), T("Ten slots that keep the game exactly as it is, apart from the diaries. Also F1-F10 to load and Shift+F1-F10 to save."));
      add(K_ACTION, A_RESET, T("Restart"), T("Start the game again from its first screen (as the console's RESET button). Diaries saved in the game are kept."));
    } else {
      add(K_ACTION, A_PLAY, T("Play"), T("Start Harvest Moon with your ROM."));
    }
    add(K_ACTION, A_GAMES, T("Change ROM"), T("Play another ROM (USA, Europe or Japan), next to the program or in another folder. Each one has its own diaries."));
    add(K_ACTION, A_OPTIONS, T("Options"), T("Window, full screen, the picture, widescreen, sound, fast forward and language."));
    add(K_ACTION, A_CONTROLS, T("Controls"), T("The keys and the gamepad's buttons. Connect a gamepad (USB or Bluetooth) at any time: it appears here."));
    add(K_ACTION, A_MODS, T("Improvements"), T("Fast text, longer days, a pause menu with a crop bag, walking through crops, your wife's help, an endless game and cheats."));
    add(K_ACTION, A_PACKS, T("Mods"), T("The community's mods: new pictures, text, maps and more for the game, from the mods folder. Turn on the ones you want."));
    add(K_ACTION, A_QUIT, L.in_game ? T("Quit the game") : T("Quit"), T("Close the program. The game saves only in its diaries (when you sleep)."));
    break;
  case P_GAMES:
    for (int i = 0; i < L.ngames; i++) {
      Game *g = &L.games[i];
      Item *it = add(K_ACTION, A_GAME + i, g->file, NULL);
      it->mark = g->verdict >= 2 ? C_GREEN : g->verdict == 1 ? C_GOLD : C_RED;
      bool cur = !strcmp(g->path, c->rom);
      snprintf(it->value, sizeof it->value, "%s", cur ? T("chosen") : "");
      it->dim = g->verdict <= 0;
    }
    add(K_ACTION, A_BROWSE, T("Look for another file..."), T("Open the system's file window to pick a ROM (.sfc or .smc) anywhere on this computer."));
    if (L.no_rom) add(K_ACTION, A_QUIT, T("Quit"), T("Close the program."));
    break;
  case P_OPTIONS:
    if (L.tab[P_OPTIONS] == 0) {         /* Screen */
#ifndef SDL_PLATFORM_ANDROID
      toggle(V_FULLSCREEN, "Full screen", "The game over the whole screen (also F11 or Alt+Enter).");
      choice(V_SCALE, "Window size", "How many times the console's picture the window is (when it is not full screen).",
             6, "×1", "×2", "×3", "×4", "×5", "×6");
#endif
      widescreen_choice();
      size_choices();
      choice(V_PICTURE, "Picture", "Sharp: as large as the window allows, with no uneven pixels. Exact: whole multiples only, with a border. Smooth: the pixels' edges rounded, for a softer picture (it goes with any filter).",
             3, T("Sharp"), T("Exact pixels"), T("Smooth"));
      choice(V_FILTER, "Filter", "The look of an old TV. Scanlines: dark lines between the picture's rows. CRT: the lines plus the screen's red, green and blue stripes and its rounded glow. Green: four shades of green, as on the first handheld screens.",
             4, T("Off"), T("Scanlines"), T("CRT"), T("Green"));
      toggle(V_VSYNC, "Vertical sync", "Frames follow the screen's refresh (smoothest on 60 Hz screens). Turned off by itself if the screen cannot keep up.");
      choice(V_SPRITES, "Sprites", "Without limit: no flicker when many things share a line. Console: its limit of 32 sprites a line, as on the SNES.",
             2, T("Without limit"), T("As the console"));
    } else {                             /* General */
      add(K_SLIDER, V_VOLUME, T("Volume"), T("The sound's volume."))->n = 10;
      choice(V_FF, "Fast forward (Tab)", "How fast the game goes while Tab (or the gamepad's right trigger) is held. The music speeds up with it.",
             4, "×2", "×3", "×4", "×6");
      choice(V_LANG, "Language", "The language of these menus and of the pause menu (the game's own text is the ROM's).",
             3, "English", "Español", "Italiano");
      toggle(V_SHOWLAUNCHER, "Show this menu at start", "Off: the game starts at once with the chosen ROM (this menu is still on Escape).");
      if (news_versions())
        add(K_ACTION, A_NEWS, T("What each version brought"), T("What was added, changed and fixed in each version, from the first one. < > goes from one version to another; up and down, through its text."));
      add(K_ACTION, A_DEFAULT_OPTIONS, T("Default options"), T("Put the options of both tabs back as they first were (the language stays)."));
      add(K_ACTION, A_DEFAULT_ALL, T("Reset everything"), T("Options, improvements, cheats, keys and gamepad buttons, all as they first were. Your language, ROMs, mods, diaries and save states stay. It asks first."));
    }
    break;
  case P_CONTROLS:
    if (L.tab[P_CONTROLS] == 0) {
      for (int i = 0; i < NBUTTONS; i++) {
        Item *it = add(K_KEY, i, T(kButtons[i].label), T("Enter: press the new key (Escape keeps the old one, Delete leaves it empty)."));
        snprintf(it->value, sizeof it->value, "%s", key_name(c->keys[i]));
      }
      add(K_ACTION, A_DEFAULT_KEYS, T("Default keys"), T("X = A, Z = B, S = X, A = Y, C = L, V = R, Enter = Start, Right Shift = Select, arrows."));
      add(K_ACTION, A_HOTKEYS, T("Other keys"), T("Tab: fast forward · M: pause menu · Esc: this menu · F11 / Alt+Enter: full screen · - / +: camera zoom · F1-F10: load a state · Shift+F1-F10: save one."));
      toggle(V_MOUSE, "Mouse controls", "Left click next to you uses the tool there, left click farther walks there, right click talks or picks up. The keyboard and the pad still work.");
    } else if (L.tab[P_CONTROLS] == 1) {
      int n = host_gamepad_count();
      Item *it = add(K_CHOICE, V_PADSEL, T("Gamepad"), n ? T("The gamepad that plays. Left / right: another one, when more are connected.")
                                                          : T("No gamepad connected. Plug one in (USB) or pair it (Bluetooth): it appears here at once."));
      it->n = n;
      for (int i = 0; i < n && i < 8; i++) it->choices[i] = host_gamepad_name(i);
      if (!n) snprintf(it->value, sizeof it->value, "%s", T("(none)"));
      for (int i = 0; i < NBUTTONS; i++) {
        Item *b = add(K_PAD, i, T(kButtons[i].label), T("A / Enter: press the new button on the gamepad (Escape keeps the old one, Delete leaves it empty)."));
        snprintf(b->value, sizeof b->value, "%s", c->pad[i] == SDL_GAMEPAD_BUTTON_INVALID ? T("(none)") : host_gamepad_label(c->pad[i]));
        b->lit = c->pad[i] != SDL_GAMEPAD_BUTTON_INVALID && host_gamepad_down(c->pad[i]);
        b->dim = !n;
      }
      add(K_ACTION, A_DEFAULT_PAD, T("Default buttons"), T("The SNES layout: A on the right, B below, X above, Y on the left; shoulders L / R."));
      add(K_ACTION, A_PADHELP, T("Other buttons"), T("Left stick: moves too · R3: pause menu · L3 or Guide: this menu · right trigger: fast forward."));
    } else {
      choice(V_TOUCH, "On-screen controls", "Buttons on a touch screen, in the look of the game's menus. Auto: they show when you touch the screen and hide when you use keys or a gamepad.",
             3, T("Auto"), T("Always"), T("Off"));
#ifdef SDL_PLATFORM_ANDROID
      if (second_available())
      toggle(V_SECOND, "Second screen", "On devices with two screens (the AYN Thor): the pause menu stays on the lower screen while you play, live, and is used by touch.");
#endif
      toggle(V_MOUSE, "Mouse controls", "Left click next to you uses the tool there, left click farther walks there, right click talks or picks up. The keyboard and the pad still work.");
    }
    break;
  case P_MODS:
    /* by theme, each tab short enough to show whole (page_rows()) */
    if (L.tab[P_MODS] == 0) {            /* General */
      toggle(V_FASTTEXT, "Fast text", "Dialogue is written 4 times faster, as if you held A all the time.");
      choice(V_DAYLEN, "Longer days", "The game clock runs slower. Normally a day (6:00 to 18:00) lasts 3 real minutes.",
             5, T("Off"), T("1.5x (4.5 minutes)"), T("2x (6 minutes)"), T("3x (9 minutes)"), T("4x (12 minutes)"));
      toggle(V_ENDLESS, "Endless game", "The game no longer stops after Year 3: you watch the ending, then wake up on Summer 30 and keep farming through Year 4, 5 and beyond.");
      toggle(V_PAUSE, "Pause menu (Harvest Moon 64 style)", "M key or right-stick click (R3): tools, the girls' hearts and your farm's status. The game is paused while it is open.");
      { Item *bag = add(K_TOGGLE, V_BAG, T("Crop bag"), c->pause_menu
          ? T("Part of the pause menu. Q (left trigger, middle mouse button): what you carry goes into the bag, 9 places of up to 10 of a kind; with free hands, one comes out of the place marked in the menu's Inventory tab (the last one if none). Held a second at the shipping box, it ships that place, all of it, one by one (X in the menu does too).")
          : T("Part of the pause menu: turn the pause menu on first."));
        bag->dim = !c->pause_menu; }
    } else if (L.tab[P_MODS] == 1) {     /* Farm */
      toggle(V_CROPS, "Walk through crops", "Crops on the farm no longer block your way, so you can reach the middle of a 3x3 patch to water it. They sway as you pass.");
      toggle(V_SEEDS, "One seed at a time", "A seed bag is 9 seeds: each use sows only the tile in front of you, in any order you like. The bag and the stamina go at the 9th seed.");
      toggle(V_HANDFEED, "Hand feeding", "In the barn, with fodder from the silo in your hands, press A facing a grown cow: she eats it from your hand and is fed for the day; her trough stays empty.");
    } else if (L.tab[P_MODS] == 2) {     /* Love and family */
      toggle(V_WIFE, "Your wife helps", "Married, with her ten hearts: talk to her twice in a day and she offers to help on the farm for a day, three or a week. Mornings, she feeds the animals and waters the crops (half of the work at most), then goes to her own midday chores.");
      toggle(V_CLOTHES, "Her old clothes some days", "Married: some days (one in two) your wife wears the clothes she wore before the wedding, wherever she is.");
      toggle(V_GODDESS, "The Goddess of Spring", "Throw something into her small pond on the mountain: the first offering each day raises her hearts by what it is worth, and her favourites, the dear things, much more. With her ten hearts and the house built up, a Golden Feather (sold for 5,000 G by the Blue Feather's seller, on Sundays in town) shown at her pond may get a yes, and a week later the wedding is in front of the church, with the Harvest Sprites as guests. Her hearts are in the pause menu.");
      toggle(V_SUITORS, "Male suitors", "Five men of the town can be courted as the girls are: Eve's fan, a carpenter, Ann's father and the two shipping workers. Talk to them and give them things; at five hearts someone comes to the farm with his heart event; ask him to dance at the festivals; at ten hearts show him the Blue Feather. Then the wedding, his days on the farm, a baby brought by the Harvest Sprites, and the ending with him.");
    } else {                             /* Cheats */
      toggle(V_MONEY, "Infinite money", "Keeps your money at the most the game allows: 9,999,990 G.");
      toggle(V_STAMINA, "Infinite stamina", "Your stamina is always topped up: you never get tired.");
      toggle(V_CLOCK, "Stop the clock", "Time does not pass during the day. Going to bed still moves on to the next day.");
      toggle(V_STOCK, "Infinite lumber and fodder", "Keeps the lumber and the fodder in the silo at 999 (the game's maximum).");
      toggle(V_BAGS, "Infinite seeds and feed", "Seed and feed bags you already have are refilled to 99.");
      choice(V_WEATHER, "Weather", "Choose the weather of ordinary days. Festivals are left alone.",
             4, T("As the game"), T("Always sunny"), T("Always rain (waters your crops; snow in winter)"), T("No hurricanes or storms"));
    }
    break;
  case P_PACKS: {
    static char descs[MAX_PACKS][1200];
    for (int i = 0; i < modpack_count() && L.nitems < 44; i++) {
      const ModPack *m = modpack_get(i);
      char who[160] = "";
      if (m->author[0] && m->version[0]) snprintf(who, sizeof who, "%s %s · %s %s", T("By"), m->author, T("version"), m->version);
      else if (m->author[0]) snprintf(who, sizeof who, "%s %s", T("By"), m->author);
      else if (m->version[0]) snprintf(who, sizeof who, "%s %s", T("Version"), m->version);
      char what[700] = "";
      if (m->patches) mod_what(i, what, sizeof what);
      snprintf(descs[i], sizeof descs[i], "%s%s%s%s%s%s", who, who[0] ? "\n" : "",
               m->desc[0] ? m->desc : what[0] ? "" : T("(no description)"),
               m->patches ? "" : T(" — it has no .ips or .bps patch, so it changes nothing."),
               what[0] && (m->desc[0] || who[0]) ? "\n" : "", what);
      Item *it = add(K_TOGGLE, V_PACK + i, m->name, descs[i]);
      it->dim = !m->patches || !mod_fits(i);
      static const char *const kRegion[] = { "USA", "EUR", "JPN" };   /* the ROM column */
      for (int v = 0; v < 3; v++)
        if (m->roms >> v & 1)
          snprintf(it->value + strlen(it->value), sizeof it->value - strlen(it->value), "%s%s", it->value[0] ? " " : "", kRegion[v]);
    }
    static char where[1300];
    snprintf(where, sizeof where, "%s\n%s", T("Each mod is a folder in here, with its .ips or .bps patches and a mod.ini (its name, author and description)."), modpack_dir());
#ifdef SDL_PLATFORM_ANDROID
    add(K_ACTION, A_PACKHELP, T("The mods folder"), where);
#else
    add(K_ACTION, A_PACKDIR, T("Open the mods folder"), where);
#endif
    add(K_ACTION, A_PACKHELP, T("About mods"), T("A mod changes the game's pictures, text, maps, music or tables (ROM patches, as ROM hackers make them). Your ROM file is never changed: mods are applied in memory when the game starts, in the order you turned them on."));
    break;
  }
  case P_STATES:
    for (int i = 1; i <= 10; i++) {
      char when[64];
      bool have = host_state_info(i, when, sizeof when);
      Item *it = add(K_ACTION, A_SLOT + i, NULL, NULL);
      snprintf(it->value, sizeof it->value, "%s", have ? when : T("(empty)"));
      it->dim = L.tab[P_STATES] == 1 && !have;
      it->desc = L.tab[P_STATES] == 0 ? T("Keep the game as it is now in this slot (what was in it is replaced).")
                                      : T("Go back to the moment kept in this slot.");
    }
    break;
  }
}

static const char *kSlotLabels[11] = { "", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };

/* ── Acting ──────────────────────────────────────────────────────────── */
static int act_result;
static void news_open(int i);
static void go(int page)
{
  L.page = page;
  if (page == P_GAMES) scan_games();
  if (L.sel[page] < 0) L.sel[page] = 0;
  if (page == P_GAMES) {          /* the chosen one under the cursor */
    for (int i = 0; i < L.ngames; i++) if (!strcmp(L.games[i].path, g_cfg.rom)) L.sel[page] = i;
    L.no_rom = !have_rom();
  }
}
static void confirm(int what, int arg) { L.confirm = what; L.confirm_arg = arg; L.confirm_sel = 1; }

/* every setting as it first was; what is the player's own (the ROMs, the
 * mods, the language) stays, and so do the diaries and the save states */
static void reset_all(void)
{
  static Config was;
  Config *c = &g_cfg;
  was = *c;
  config_defaults(c);
  memcpy(c->rom, was.rom, sizeof c->rom);
  memcpy(c->games, was.games, sizeof c->games);
  c->ngames = was.ngames;
  memcpy(c->mods_on, was.mods_on, sizeof c->mods_on);
  memcpy(c->language, was.language, sizeof c->language);
  memcpy(c->last_seen_version, was.last_seen_version, sizeof c->last_seen_version);
  second_apply(); host_apply_video(); host_apply_sound(); config_save();
  host_toast(T("Everything as it first was."));
}

static void choose_game(int i)
{
  Game *g = &L.games[i];
  if (g->verdict < 1) { host_toast(verdict_text(g->verdict)); return; }
  if (L.in_game && strcmp(g->path, host_rom())) { confirm(A_GAME, i); return; }   /* not the one playing: it starts again */
  snprintf(g_cfg.rom, sizeof g_cfg.rom, "%s", g->path);
  config_save();
  L.no_rom = false;
  L.page = P_MAIN;
  if (!L.in_game) L.sel[P_MAIN] = 0;   /* on Play */
}

static void activate(Item *it, int dir)
{
  switch (it->kind) {
  case K_TOGGLE: set_value(it->id, !get_value(it->id)); return;
  case K_CHOICE: {
    if (it->n <= 1 && it->id != V_PADSEL) return;
    if (it->n == 0) return;
    int v = get_value(it->id);
    if (v < 0) v = 0;
    set_value(it->id, (v + it->n + (dir ? dir : 1)) % it->n);
    return;
  }
  case K_SLIDER: {
    int v = get_value(it->id) + (dir ? dir : 1);
    if (!dir && v > it->n) v = 0;
    if (v < 0) v = 0;
    if (v > it->n) v = it->n;
    set_value(it->id, v);
    return;
  }
  case K_KEY: if (!dir) { L.wait = 1; L.wait_i = it->id; L.wait_frames = 0; } return;
  case K_PAD: if (!dir && host_gamepad_count()) { L.wait = 2; L.wait_i = it->id; L.wait_frames = 0; } return;
  }
  if (dir) return;
  int id = it->id;
  if (id >= A_SLOT) {
    L.slot = id - A_SLOT;
    if (L.tab[P_STATES] == 0) act_result = LA_SAVE_STATE;
    else if (host_state_info(L.slot, NULL, 0)) act_result = LA_LOAD_STATE;
    return;
  }
  if (id >= A_GAME) { choose_game(id - A_GAME); return; }
  switch (id) {
  case A_PLAY: {
    if (!L.in_game) {
      char why[160];
      if (!g_cfg.rom[0] || !launcher_rom_ok(g_cfg.rom, why, sizeof why)) {
        host_toast(T("First choose a Harvest Moon ROM."));
        go(P_GAMES);
        return;
      }
    }
    act_result = LA_PLAY;
    return;
  }
  case A_GAMES: go(P_GAMES); return;
  case A_OPTIONS: go(P_OPTIONS); return;
  case A_CONTROLS: go(P_CONTROLS); return;
  case A_MODS: go(P_MODS); return;
  case A_PACKS: modpack_scan(); go(P_PACKS); return;
  case A_PACKDIR: {
    SDL_CreateDirectory(modpack_dir());
    char url[1300];
    snprintf(url, sizeof url, "file:///%s", modpack_dir()[0] == '/' ? modpack_dir() + 1 : modpack_dir());
    for (char *q = url; *q; q++) if (*q == '\\') *q = '/';
    if (!SDL_OpenURL(url)) host_toast(T("The folder could not be opened."));
    return;
  }
  case A_PACKHELP: return;
  case A_STATES: go(P_STATES); return;
  case A_RESET: confirm(A_RESET, 0); return;
  case A_QUIT: if (L.in_game) confirm(A_QUIT, 0); else act_result = LA_QUIT; return;
  case A_BROWSE: host_rom_dialog(); return;
  case A_DEFAULT_OPTIONS: {
    Config d; config_defaults(&d);
    Config *c = &g_cfg;
    c->fullscreen = d.fullscreen; c->scale = d.scale; c->exact_pixels = d.exact_pixels; c->smooth = d.smooth; c->filter = d.filter; c->vsync = d.vsync;
    c->widescreen = d.widescreen; c->zoom = d.zoom; c->zoom_indoors = d.zoom_indoors; c->zoom_by_place = d.zoom_by_place; memcpy(c->place_zoom, d.place_zoom, sizeof c->place_zoom); c->text_size = d.text_size; c->sprite_limits = d.sprite_limits; c->volume = d.volume; c->ff_speed = d.ff_speed;
    c->show_launcher = d.show_launcher;
    host_apply_video(); host_apply_sound(); config_save();
    host_toast(T("Options back to their defaults."));
    return;
  }
  case A_DEFAULT_ALL: confirm(A_DEFAULT_ALL, 0); return;
  case A_NEWS: news_open(0); return;
  case A_DEFAULT_KEYS: config_default_keys(&g_cfg); config_save(); host_toast(T("Keys back to their defaults.")); return;
  case A_DEFAULT_PAD: config_default_pad(&g_cfg); config_save(); host_toast(T("Buttons back to their defaults.")); return;
  }
}

static void move_sel(int d)
{
  int n = L.nitems;
  if (!n) return;
  int *s = &L.sel[L.page];
  *s = (*s + n + d) % n;
}

/* ── What a version brought (update.c), cut in the window's lines ─────── */
enum { NEWS_NEWER, NEWS_OLDER, NEWS_UP, NEWS_DOWN, NEWS_OK };
enum { NEWS_W = 228, NEWS_COLUMN = NEWS_W - 28, NEWS_ROWS = 13 };
typedef struct { int from, len, indent; bool part; } NewsLine;
static char *s_news;
static NewsLine *s_news_line;
static int s_news_n, s_news_room;

static void news_line(int from, int len, int indent, bool part)
{
  if (s_news_n == s_news_room) {
    int room = s_news_room ? s_news_room * 2 : 128;
    NewsLine *more = realloc(s_news_line, (size_t)room * sizeof *more);
    if (!more) return;
    s_news_line = more; s_news_room = room;
  }
  s_news_line[s_news_n++] = (NewsLine){ from, len, indent, part };
}
static void news_open(int i)
{
  free(s_news);
  s_news = news_text(i, !strcmp(g_cfg.language, "es"));
  s_news_n = 0;
  L.news = s_news != NULL; L.news_i = i; L.news_top = 0;
  if (!L.news) return;
  for (const char *p = s_news; *p; ) {
    bool part = *p == NEWS_PART;
    int indent = 0, hang = 0;                    /* an item's next lines go under its words, not its dash */
    if (part) { p++; if (s_news_n) news_line(0, 0, 0, false); }
    else {
      if (!strncmp(p, "  - ", 4)) { p += 2; indent = 7; }
      if (!strncmp(p, "- ", 2)) hang = ui_text_w(UI_SMALL, "- ");
    }
    const char *from = p, *space = NULL;
    int w = indent;
    while (*p && *p != '\n') {
      const char *q = p;
      ui_utf8_next(&q);
      char one[8] = { 0 }; memcpy(one, p, (size_t)(q - p));
      w += ui_text_w(UI_SMALL, one);
      if (w > NEWS_COLUMN && p > from) {         /* cut at the last space, or here in a word that long */
        const char *cut = space ? space : p;
        news_line((int)(from - s_news), (int)(cut - from), indent, part);
        from = p = space ? space + 1 : p;
        space = NULL; indent += hang; hang = 0; w = indent;
        continue;
      }
      if (*p == ' ') space = p;
      p = q;
    }
    news_line((int)(from - s_news), (int)(p - from), indent, part);
    if (*p) p++;
  }
}
static void news_scroll(int d)
{
  int last = s_news_n - NEWS_ROWS;
  L.news_top += d;
  if (L.news_top > last) L.news_top = last;
  if (L.news_top < 0) L.news_top = 0;
}
static void news_update(const UiInput *in)
{
  int k = -1;
  for (int i = 0; i < 5 && in->click; i++)
    if (in->mouse_x >= L.news_hits[i].x && in->mouse_x < L.news_hits[i].x + L.news_hits[i].w &&
        in->mouse_y >= L.news_hits[i].y && in->mouse_y < L.news_hits[i].y + L.news_hits[i].h) k = i;
  if (in->accept || in->back || in->rclick || k == NEWS_OK) { L.news = false; whatsnew_dismiss(); return; }
  if ((k == NEWS_NEWER || (in->pressed & (B_LEFT | B_L))) && L.news_i > 0) news_open(L.news_i - 1);
  else if ((k == NEWS_OLDER || (in->pressed & (B_RIGHT | B_R))) && L.news_i < news_versions() - 1) news_open(L.news_i + 1);
  else if (k == NEWS_UP || k == NEWS_DOWN) news_scroll(k == NEWS_UP ? 1 - NEWS_ROWS : NEWS_ROWS - 1);
  else if (in->wheel) news_scroll(in->wheel > 0 ? -3 : 3);
  else if (in->pressed & (B_UP | B_DOWN)) news_scroll(in->pressed & B_UP ? -2 : 2);
}

void launcher_open(bool in_game)
{
  L.in_game = in_game;
  L.page = P_MAIN;
  L.sel[P_MAIN] = 0;
  L.wait = 0; L.confirm = 0;
  L.banner_focus = false;
  update_check_start();   /* launcher_update() polls update_available() each frame until it lands */
  L.news = false;
  int fresh = whatsnew_pending();
  if (fresh >= 0) news_open(fresh);
  if (!in_game && (!g_cfg.rom[0] || !launcher_rom_ok(g_cfg.rom, NULL, 0))) {
    /* no ROM yet: one of the ones found, if any */
    scan_games();
    for (int i = 0; i < L.ngames; i++)
      if (L.games[i].verdict >= 1) { snprintf(g_cfg.rom, sizeof g_cfg.rom, "%s", L.games[i].path); config_save(); break; }
    /* none at all: the first time, choose it */
    if (!have_rom()) go(P_GAMES);
  }
}
int launcher_slot(void) { return L.slot; }

static void capture(const UiInput *in)
{
  L.wait_frames++;
  Config *c = &g_cfg;
  if (L.wait == 1) {
    if (in->key == SDL_SCANCODE_UNKNOWN) return;
    if (in->key == SDL_SCANCODE_ESCAPE) { L.wait = 0; return; }
    SDL_Scancode k = (in->key == SDL_SCANCODE_DELETE || in->key == SDL_SCANCODE_BACKSPACE) ? SDL_SCANCODE_UNKNOWN : in->key;
    for (int i = 0; i < NBUTTONS; i++)           /* a key on two buttons: they swap */
      if (i != L.wait_i && k != SDL_SCANCODE_UNKNOWN && c->keys[i] == k) c->keys[i] = c->keys[L.wait_i];
    c->keys[L.wait_i] = k;
    L.wait = 0;
    config_save();
  } else {
    if (in->key == SDL_SCANCODE_ESCAPE || L.wait_frames > 60 * 8) { L.wait = 0; return; }
    if (in->key == SDL_SCANCODE_DELETE || in->key == SDL_SCANCODE_BACKSPACE) {
      c->pad[L.wait_i] = SDL_GAMEPAD_BUTTON_INVALID; L.wait = 0; config_save(); return;
    }
    if (in->pad_button < 0) return;
    SDL_GamepadButton b = (SDL_GamepadButton)in->pad_button;
    for (int i = 0; i < NBUTTONS; i++)
      if (i != L.wait_i && c->pad[i] == b) c->pad[i] = c->pad[L.wait_i];
    c->pad[L.wait_i] = b;
    L.wait = 0;
    config_save();
  }
}

static int page_tabs(int page)
{
  return page == P_MODS ? 4 : page == P_CONTROLS ? 3 : page == P_OPTIONS || page == P_STATES ? 2 : 0;
}

/* the rows a page's list shows: as many as its longest tab has (Options >
 * Screen has two more, and scrolls), so that its text box gets the rest of
 * the screen (the improvements' texts are long);
 * 0, all that fit (the lists that scroll: ROMs, controls, mods, states) */
static int page_rows(int page) { return page == P_MODS ? 6 : page == P_OPTIONS ? 7 : 0; }

/* the new-version banner: only on the start screen's main page (where the
 * free space under the menu is; in the game the menu is longer), and not
 * once "Later" was chosen this run */
static bool banner_on(void)
{
  return L.has_update && !L.update_dismissed && !L.in_game && L.page == P_MAIN;
}
static void banner_choose(int k)
{
  if (k == 1) { L.update_dismissed = true; L.banner_focus = false; }
  else if (update_can_install()) { L.updating = true; L.confirm_sel = 0; update_install(); }
  else SDL_OpenURL(L.update_url);
}

/* the update's window: its buttons (draw_updating puts them in L.chits) */
static int updating_buttons(int state, const char *opt[2])
{
  switch (state) {
  case UPDATE_DOWNLOADING: opt[0] = T("Cancel"); return update_cancelling() ? 0 : 1;
  case UPDATE_FAILED: opt[0] = T("Open its page"); opt[1] = T("Close"); return 2;
#ifdef SDL_PLATFORM_ANDROID
  case UPDATE_DONE: opt[0] = T("Ask again"); opt[1] = T("Close"); return 2;
#endif
  default: return 0;
  }
}
static int updating_update(const UiInput *in)
{
  int state = update_state(NULL);
  const char *opt[2];
  int n = updating_buttons(state, opt), chosen = -1;
#ifndef SDL_PLATFORM_ANDROID
  if (state == UPDATE_DONE) return LA_UPDATED;
#endif
  if (state == UPDATE_IDLE) { L.updating = false; return LA_NONE; }      /* cancelled */
  if (L.confirm_sel >= n) L.confirm_sel = 0;
  if (n == 2 && (in->pressed & (B_LEFT | B_RIGHT | B_UP | B_DOWN))) L.confirm_sel ^= 1;
  for (int k = 0; k < n; k++)
    if (in->mouse_x >= L.chits[k].x && in->mouse_x < L.chits[k].x + L.chits[k].w &&
        in->mouse_y >= L.chits[k].y && in->mouse_y < L.chits[k].y + L.chits[k].h) {
      if (in->mouse_moved) L.confirm_sel = k;
      if (in->click) chosen = k;
    }
  if (in->accept) chosen = L.confirm_sel;
  if (in->back || in->rclick) chosen = n - 1;      /* Cancel, or Close */
  if (chosen < 0 || chosen >= n) return LA_NONE;
  if (state == UPDATE_DOWNLOADING) update_cancel();
  else if (chosen == 1) L.updating = false;
  else if (state == UPDATE_FAILED) { SDL_OpenURL(L.update_url); L.updating = false; }
  else update_install();
  return LA_NONE;
}

int launcher_update(const UiInput *in)
{
  L.frame++;
  act_result = LA_NONE;
  /* the GitHub check runs on its own thread; keep asking until it lands
   * (or never does) instead of the one try at launcher_open() time, which
   * almost always loses the race against the network */
  /* no pop-up on its own: just the banner (draw_main), which the player
   * presses when they feel like it to see this dialog */
  if (!L.has_update) L.has_update = update_available(L.update_ver, sizeof L.update_ver, L.update_url, sizeof L.update_url);
  char picked[1024];
  if (host_rom_dialog_result(picked, sizeof picked)) {
    config_add_game(picked);
    config_save();
    scan_games();
    for (int i = 0; i < L.ngames; i++) if (!strcmp(L.games[i].path, picked)) { L.sel[P_GAMES] = i; choose_game(i); }
    char why[160];
    if (!launcher_rom_ok(picked, why, sizeof why)) host_toast(why);
  }
  if (L.wait) { capture(in); return LA_NONE; }
  if (L.updating) return updating_update(in);
  if (L.news) { news_update(in); return LA_NONE; }
  if (L.confirm) {
    int yes = -1;
    if (in->pressed & (B_LEFT | B_RIGHT | B_UP | B_DOWN)) L.confirm_sel ^= 1;
    for (int k = 0; k < 2; k++)
      if (in->mouse_x >= L.chits[k].x && in->mouse_x < L.chits[k].x + L.chits[k].w &&
          in->mouse_y >= L.chits[k].y && in->mouse_y < L.chits[k].y + L.chits[k].h) {
        if (in->mouse_moved) L.confirm_sel = L.chits[k].v;
        if (in->click) yes = L.chits[k].v == 0;
      }
    if (in->accept) yes = L.confirm_sel == 0;
    if (in->back || in->rclick) yes = 0;
    if (yes < 0) return LA_NONE;
    int what = L.confirm;
    L.confirm = 0;
    if (!yes) return LA_NONE;
    if (what == A_RESET) return LA_RESET;
    if (what == A_QUIT) return LA_QUIT;
    if (what == A_DEFAULT_ALL) { reset_all(); return LA_NONE; }
    if (what == A_GAME) {
      snprintf(g_cfg.rom, sizeof g_cfg.rom, "%s", L.games[L.confirm_arg].path);
      config_save();
      return LA_SWITCH_ROM;
    }
    return LA_NONE;
  }
  build();
  int *sel = &L.sel[L.page];
  if (*sel >= L.nitems) *sel = L.nitems ? L.nitems - 1 : 0;
  /* the mouse (or a finger) on the tabs */
  for (int t = 0; t < L.ntabhits && in->click; t++)
    if (in->mouse_x >= L.tabhits[t].x && in->mouse_x < L.tabhits[t].x + L.tabhits[t].w &&
        in->mouse_y >= L.tabhits[t].y && in->mouse_y < L.tabhits[t].y + L.tabhits[t].h && L.tab[L.page] != t) {
      L.tab[L.page] = t; L.sel[L.page] = 0; L.scroll[L.page] = 0;
      build();
      return LA_NONE;
    }
  /* the new-version banner under the main menu: its two buttons are right
   * there in it (no window over the screen). The mouse picks one directly;
   * with keys or a pad, Down past the last item (or Up past the first)
   * steps onto it, Left / Right choose, and Up / Down step back off */
  if (banner_on()) {
    for (int k = 0; k < 2; k++)
      if (in->mouse_x >= L.banner_hits[k].x && in->mouse_x < L.banner_hits[k].x + L.banner_hits[k].w &&
          in->mouse_y >= L.banner_hits[k].y && in->mouse_y < L.banner_hits[k].y + L.banner_hits[k].h) {
        if (in->mouse_moved || in->click) { L.banner_focus = true; L.banner_sel = k; }
        if (in->click) { banner_choose(k); return LA_NONE; }
      }
    if (L.banner_focus) {
      for (int h = 0; h < L.nhits; h++)
        if (in->mouse_moved && in->mouse_x >= L.hits[h].x && in->mouse_x < L.hits[h].x + L.hits[h].w &&
            in->mouse_y >= L.hits[h].y && in->mouse_y < L.hits[h].y + L.hits[h].h) {
          L.banner_focus = false; *sel = L.hits[h].i;
          return LA_NONE;
        }
      if (in->pressed & (B_LEFT | B_RIGHT)) L.banner_sel ^= 1;
      else if (in->pressed & B_UP) { L.banner_focus = false; *sel = L.nitems - 1; }
      else if (in->pressed & B_DOWN) { L.banner_focus = false; *sel = 0; }
      else if (in->accept) banner_choose(L.banner_sel);
      else if (in->back || in->rclick) L.banner_focus = false;
      return LA_NONE;
    }
    if (((in->pressed & B_DOWN) && *sel == L.nitems - 1) || ((in->pressed & B_UP) && *sel == 0)) {
      L.banner_focus = true; L.banner_sel = 0;
      return LA_NONE;
    }
  }
  /* the mouse */
  for (int h = 0; h < L.nhits; h++)
    if (in->mouse_x >= L.hits[h].x && in->mouse_x < L.hits[h].x + L.hits[h].w &&
        in->mouse_y >= L.hits[h].y && in->mouse_y < L.hits[h].y + L.hits[h].h) {
      if (in->mouse_moved || in->click) *sel = L.hits[h].i;
      if (in->click && L.hits[h].i < L.nitems) activate(&L.items[L.hits[h].i], 0);
    }
  if (in->wheel) move_sel(in->wheel > 0 ? -1 : 1);
  if (in->pressed & B_UP) move_sel(-1);
  if (in->pressed & B_DOWN) move_sel(1);
  int tabs = page_tabs(L.page);
  if (tabs && (in->pressed & (B_L | B_R))) {
    L.tab[L.page] = (L.tab[L.page] + tabs + ((in->pressed & B_R) ? 1 : -1)) % tabs;
    L.sel[L.page] = 0; L.scroll[L.page] = 0;
    build();
  }
  if (L.nitems && *sel < L.nitems) {
    Item *it = &L.items[*sel];
    if (in->pressed & B_LEFT) {
      if (it->kind == K_TOGGLE || it->kind == K_CHOICE || it->kind == K_SLIDER) activate(it, -1);
      else if (tabs) { L.tab[L.page] = (L.tab[L.page] + tabs - 1) % tabs; L.sel[L.page] = 0; }
    }
    if (in->pressed & B_RIGHT) {
      if (it->kind == K_TOGGLE || it->kind == K_CHOICE || it->kind == K_SLIDER) activate(it, 1);
      else if (tabs) { L.tab[L.page] = (L.tab[L.page] + 1) % tabs; L.sel[L.page] = 0; }
    }
    if (in->accept && !it->dim) activate(it, 0);
  }
  if (act_result) return act_result;
  if (in->back || in->rclick) {
    if (L.page == P_GAMES && L.no_rom) { /* there is nothing to go back to yet */ }
    else if (L.page != P_MAIN) { L.page = P_MAIN; }
    else if (L.in_game) return LA_PLAY;
  }
  return LA_NONE;
}

/* ── Drawing ─────────────────────────────────────────────────────────── */
static int s_ox;   /* where the 256 columns start */

static void hit(int x, int y, int w, int h, int i)
{
  if (L.nhits < (int)(sizeof L.hits / sizeof L.hits[0])) L.hits[L.nhits++] = (struct Hit){ x, y, w, h, i };
}

/* the line at the bottom: with a gamepad in use, its own names for the
 * buttons that choose and go back (the SNES A and B, wherever they are on
 * that pad), so a player who came with only a controller (RecompLauncher,
 * a TV) knows which ones; long generic names keep the plain line */
static const char *nav_hint(void)
{
  static char line[160];
  SDL_GamepadButton choose = g_cfg.pad[0], back = g_cfg.pad[1];   /* kButtons: A, then B */
  if (host_gamepad_current() < 0 || choose == SDL_GAMEPAD_BUTTON_INVALID || back == SDL_GAMEPAD_BUTTON_INVALID)
    return T("A / Enter: choose  ·  B / Esc: back  ·  < >: change");
  const char *c = host_gamepad_label(choose), *b = host_gamepad_label(back);
  if (strlen(c) > 8 || strlen(b) > 8) return T("A / Enter: choose  ·  B / Esc: back  ·  < >: change");
  snprintf(line, sizeof line, T("%s: choose  ·  %s: back  ·  < >: change"), c, b);
  return line;
}

/* where the list of a page with tabs ends; the text box starts below it */
static int list_bottom(void)
{
  int rows = page_rows(L.page);
  return rows ? 38 + 10 + rows * 14 : 174;
}

static void textbox(const char *desc, const char *hint)
{
  int x = s_ox + 4, y = list_bottom() + 2, h = 220 - y;
  ui_frame(x, y, 248, h, C_PAPER);
  if (desc) ui_text_wrap(UI_SMALL, x + 9, y + 12, 230, 9, (h - 17) / 9, desc, C_INK);
  if (hint) ui_text(UI_SMALL, x + 9, 215, hint, C_INK_SOFT);
  for (int j = 0; j < 3; j++) ui_hline(x + 237 + j, 211 + j, 5 - 2 * j, C_WOOD_DARK);
}

static void draw_main(void)
{
  int cx = s_ox + 128;
  const char *title = "Harvest Moon";
  ui_text_sh(UI_SMALL, 3, 9, "v" HM_NATIVE_VERSION, C_CREAM);
  ui_text_big(cx - ui_text_big_w(title) / 2, 34, title, C_CREAM, C_WOOD_EDGE);
  const char *sub = T("NATIVE EDITION");
  ui_text_sh(UI_SMALL, cx - ui_text_w(UI_SMALL, sub) / 2, 47, sub, C_AMBER);
  int bw = 0;
  for (int i = 0; i < L.nitems; i++) { int w = ui_text_w(UI_BODY, L.items[i].label); if (w > bw) bw = w; }
  bw += 34;
  /* between the title (down to 47) and the text box (from 176): the rows 13
   * pixels apart, or closer when the game's longer list, or the new-version
   * sign under it (5 pixels down, 22 tall), would not fit */
  int rows = L.nitems, under = banner_on() ? 27 : 0;
  int rh = 13, by = 54;
  if (by + 12 + rows * rh + under > 173) by = 52;
  while (rh > 11 && by + 12 + rows * rh + under > 173) rh--;
  int bh = 12 + rows * rh;
  int bx = cx - bw / 2;
  ui_frame(bx, by, bw, bh, C_PAPER);
  int sel = L.sel[P_MAIN];
  bool on_banner = banner_on() && L.banner_focus;   /* the hand is down on the banner instead */
  for (int i = 0; i < rows; i++) {
    int ry = by + 6 + i * rh;
    bool s = i == sel && !on_banner;
    if (s) ui_rect(bx + 5, ry, bw - 10, rh, C_SELECT);
    ui_text(UI_BODY, bx + 20, ry + 10, L.items[i].label, s ? C_INK : C_INK_SOFT);
    if (s) ui_hand(bx + 7 + (int)((L.frame / 10) & 1), ry + 3);
    hit(bx, ry, bw, rh, i);
  }
  /* a newer release: a small sign of its own in the free strip between the
   * menu and the text box, with its two choices right in it */
  if (banner_on()) {
    char msg[48]; snprintf(msg, sizeof msg, T("New version v%s!"), L.update_ver);
    const char *opt[2] = { T("Update"), T("Later") };
    int mw = ui_text_w(UI_SMALL, msg), ow[2], gap = 6;
    for (int k = 0; k < 2; k++) ow[k] = ui_text_w(UI_SMALL, opt[k]) + 20;
    int w = 10 + mw + 10 + ow[0] + gap + ow[1] + 8, h = 22;
    int x0 = cx - w / 2, y0 = by + bh + 5;
    ui_frame(x0, y0, w, h, C_PAPER);
    ui_text(UI_SMALL, x0 + 10, y0 + 14, msg, C_INK);
    int x = x0 + 10 + mw + 10;
    for (int k = 0; k < 2; k++) {
      bool s = on_banner && L.banner_sel == k;
      ui_rect(x, y0 + 5, ow[k], 12, s ? C_SELECT : C_PAPER_DARK);
      if (s) ui_hand(x + 2 + (int)((L.frame / 10) & 1), y0 + 7);
      ui_text(UI_SMALL, x + 14, y0 + 14, opt[k], s ? C_INK : C_INK_SOFT);
      L.banner_hits[k] = (struct Hit){ x, y0 + 5, ow[k], 12, k };
      x += ow[k] + gap;
    }
  }
  /* the ROM in use, in the text box */
  char line[200];
  const char *rom = L.in_game ? host_rom() : g_cfg.rom;
  const char *b = strrchr(rom, '/'), *b2 = strrchr(rom, '\\');
  if (b2 > b) b = b2;
  snprintf(line, sizeof line, "%s %s", T("ROM:"), *rom ? (b ? b + 1 : rom) : T("(none chosen)"));
  const char *desc = !L.nitems ? ""
                   : !on_banner ? L.items[sel].desc
                   : L.banner_sel == 0 ? !update_can_install() ? T("Opens the page of the new version in your browser, to download it.")
#ifdef SDL_PLATFORM_ANDROID
                                       : T("Downloads the new version and asks Android to install it over this one. Your diaries, save states and options stay.")
#else
                                       : T("Downloads the new version, puts it in place of this one and opens it. Your diaries, save states, mods and options stay.")
#endif
                   : T("Hides this notice until the next time you open the program.");
  textbox(desc, line);
}

static void draw_header(const char *title, int tabs, const char *const *names)
{
  int x = s_ox + 4;
  ui_frame(x, 2, 248, 24, C_WOOD);
  ui_text_sh(UI_BODY, x + 124 - ui_text_w(UI_BODY, title) / 2, 18, title, C_CREAM);
  L.ntabhits = 0;
  if (!tabs) return;
  int tx = x + 4;
  for (int t = 0; t < tabs; t++) {
    const char *name = names[t];
    int w = ui_text_w(UI_SMALL, name) + 12;
    if (t < 4) { L.tabhits[t] = (struct Hit){ tx, 26, w, 12, t }; L.ntabhits = t + 1; }
    bool on = t == L.tab[L.page];
    int y = on ? 26 : 28;
    ui_rect(tx + 1, y, w - 2, 38 - y, C_WOOD_EDGE);
    ui_rect(tx, y + 1, w, 37 - y, C_WOOD_EDGE);
    ui_rect(tx + 1, y + 1, w - 2, 37 - y, on ? C_PAPER : C_WOOD);
    ui_hline(tx + 2, y + 1, w - 4, on ? C_CREAM : C_WOOD_LIGHT);
    if (on) ui_text(UI_SMALL, tx + 6, y + 9, name, C_INK);
    else ui_text_sh(UI_SMALL, tx + 6, y + 9, name, C_CREAM);
    tx += w + 2;
  }
  const char *h = T("L / R  tabs");
  int hx = x + 244 - ui_text_w(UI_SMALL, h);
  if (hx > tx) ui_text_sh(UI_SMALL, hx, 35, h, C_CREAM);
}

static void draw_value(const Item *it, int rx, int ry, bool sel)
{
  uint32_t ink = it->dim ? C_INK_SOFT : C_INK;
  switch (it->kind) {
  case K_TOGGLE:
    if (it->value[0]) ui_text_r(UI_SMALL, rx - 26, ry + 10, it->value, ink);   /* the mods' ROM */
    ui_switch(rx - 20, ry + 3, get_value(it->id));
    return;
  case K_SLIDER: {
    int v = get_value(it->id);
    char t[16]; snprintf(t, sizeof t, "%d%%", v * 10);
    ui_text_r(UI_SMALL, rx, ry + 10, t, ink);
    ui_bar(rx - 74, ry + 5, 52, v, it->n);
    return;
  }
  case K_CHOICE: {
    int v = get_value(it->id);
    const char *t = it->n && v >= 0 && v < it->n ? it->choices[v] : it->value;
    int f = ui_text_w(UI_BODY, t) > 104 ? UI_SMALL : UI_BODY;
    if (f == UI_SMALL && ui_text_w(UI_SMALL, t) > 112) {
      /* too long even small: the start, with an ellipsis */
      static char cut[64];
      const char *p = t; int w = 0; size_t n = 0;
      while (*p) { const char *q = p; ui_utf8_next(&q); char tmp[8] = { 0 }; memcpy(tmp, p, (size_t)(q - p));
                   int a = ui_text_w(UI_SMALL, tmp); if (w + a > 104) break; w += a; n = (size_t)(q - t); p = q; }
      if (n > sizeof cut - 4) n = sizeof cut - 4;
      memcpy(cut, t, n); strcpy(cut + n, "...");
      t = cut;
    }
    int w = ui_text_w(f, t);
    ui_text(f, rx - 6 - w, ry + 10, t, ink);
    if (sel && it->n > 1) {
      /* the arrows either side */
      int ax = rx - 12 - w;
      for (int j = 0; j < 3; j++) ui_vline(ax - j, ry + 5 + j, 5 - 2 * j, C_WOOD_DARK);
      for (int j = 0; j < 3; j++) ui_vline(rx - 4 + j, ry + 5 + j, 5 - 2 * j, C_WOOD_DARK);
    }
    return;
  }
  default: {
    if (!it->value[0]) return;
    int f = ui_text_w(UI_BODY, it->value) > 110 ? UI_SMALL : UI_BODY;
    if (it->lit) ui_rect(rx - ui_text_w(f, it->value) - 3, ry + 1, ui_text_w(f, it->value) + 5, 12, C_GOLD);
    ui_text_r(f, rx, ry + 10, it->value, it->kind == K_ACTION && L.page == P_GAMES ? C_GREEN_DARK : ink);
  }
  }
}

static void draw_list(int top)
{
  int x = s_ox + 4, w = 248, h = list_bottom() - top;
  ui_frame(x, top, w, h, C_PAPER);
  int rh = 14, vis = (h - 10) / rh;
  int *sel = &L.sel[L.page], *scroll = &L.scroll[L.page];
  if (*sel < *scroll) *scroll = *sel;
  if (*sel >= *scroll + vis) *scroll = *sel - vis + 1;
  if (*scroll > L.nitems - vis) *scroll = L.nitems - vis;
  if (*scroll < 0) *scroll = 0;
  for (int k = 0; k < vis && *scroll + k < L.nitems; k++) {
    int i = *scroll + k;
    Item *it = &L.items[i];
    int ry = top + 5 + k * rh;
    bool s = i == *sel;
    if (s) ui_rect(x + 5, ry, w - 10, rh, C_SELECT);
    if (s) ui_hand(x + 7 + (int)((L.frame / 10) & 1), ry + 4);
    int lx = x + 19;
    if (it->mark) {
      ui_rect(lx, ry + 4, 6, 6, C_WOOD_EDGE);
      ui_rect(lx + 1, ry + 5, 4, 4, it->mark);
      lx += 9;
    }
    const char *label = it->label;
    char buf[64];
    if (!label && L.page == P_STATES) { snprintf(buf, sizeof buf, "%s %s", T("Slot"), kSlotLabels[i + 1]); label = buf; }
    int lf = UI_BODY;
    int room = 236 - (lx - x) - (it->kind == K_TOGGLE ? 26 + (it->value[0] ? ui_text_w(UI_SMALL, it->value) + 4 : 0) : it->kind == K_ACTION && !it->value[0] ? 0 : 70);
    if (ui_text_w(UI_BODY, label) > room) lf = UI_SMALL;
    ui_text(lf, lx, ry + 10 + (lf == UI_SMALL ? -1 : 0), label, it->dim ? C_INK_SOFT : C_INK);
    draw_value(it, x + 238, ry, s);
    hit(x, ry, w, rh, i);
  }
  /* more above / below */
  if (*scroll > 0) for (int j = 0; j < 3; j++) ui_hline(x + 122 - j, top + 3 + j, 1 + 2 * j, C_WOOD_DARK);
  if (*scroll + vis < L.nitems) for (int j = 0; j < 3; j++) ui_hline(x + 122 - j, top + h - 4 - j, 1 + 2 * j, C_WOOD_DARK);
}

static void draw_wait(void)
{
  int x = s_ox + 24, y = 78, w = 208, h = 52;
  ui_dim(0, 0, g_ui_w, 176, 1);
  ui_frame(x, y, w, h, C_PAPER);
  char t[128];
  snprintf(t, sizeof t, L.wait == 1 ? T("Press a key for %s") : T("Press a gamepad button for %s"), T(kButtons[L.wait_i].label));
  ui_text_c(UI_BODY, x + w / 2, y + 22, t, C_INK);
  ui_text_c(UI_SMALL, x + w / 2, y + 36, T("Escape: keep it as it was  ·  Delete: none"), C_INK_SOFT);
  if (L.wait == 2) { char s[32]; snprintf(s, sizeof s, "%u", (unsigned)(8 - L.wait_frames / 60)); ui_text_c(UI_SMALL, x + w / 2, y + 46, s, C_INK_SOFT); }
}

static void draw_confirm(void)
{
  int x = s_ox + 28, y = 70, w = 200, h = 66;
  ui_dim(0, 0, g_ui_w, g_ui_h, 1);
  ui_frame(x, y, w, h, C_PAPER);
  const char *q = L.confirm == A_RESET ? T("Restart the game?")
                : L.confirm == A_QUIT ? T("Quit the game?")
                : L.confirm == A_DEFAULT_ALL ? T("Put everything back as it first was?")
                : T("Play this other ROM? The game starts again.");
  const char *note = L.confirm == A_DEFAULT_ALL ? T("Your diaries and save states stay.") : T("What was not saved in a diary is lost.");
  ui_text_wrap(UI_BODY, x + 10, y + 18, w - 20, 13, 2, q, C_INK);
  ui_text(UI_SMALL, x + 10, y + 42, note, C_INK_SOFT);
  const char *opt[2] = { T("Yes"), T("No") };
  for (int k = 0; k < 2; k++) {
    int ox = x + 50 + k * 70, oy = y + 46;
    bool s = L.confirm_sel == k;
    if (s) { ui_rect(ox - 4, oy, 50, 14, C_SELECT); ui_hand(ox - 2 + (int)((L.frame / 10) & 1), oy + 4); }
    ui_text(UI_BODY, ox + 10, oy + 11, opt[k], C_INK);
    L.chits[k].x = ox - 4; L.chits[k].y = oy; L.chits[k].w = 50; L.chits[k].h = 14; L.chits[k].v = k;
  }
}

/* an update: how much has arrived, or why it could not be done */
static void draw_updating(void)
{
  int percent = 0, state = update_state(&percent);
  int x = s_ox + 28, y = 66, w = 200, h = 78;
  char line[200];
  ui_dim(0, 0, g_ui_w, g_ui_h, 1);
  ui_frame(x, y, w, h, C_PAPER);
  snprintf(line, sizeof line, T("Update to v%s"), L.update_ver);
  ui_text(UI_BODY, x + 10, y + 18, line, C_INK);
  if (state == UPDATE_FAILED) {
    snprintf(line, sizeof line, "%s %s", T(update_error()), T("You still have the version you had."));
    ui_text_wrap(UI_SMALL, x + 10, y + 31, w - 20, 9, 3, line, C_INK_SOFT);
#ifdef SDL_PLATFORM_ANDROID
  } else if (state == UPDATE_DONE) {
    ui_text_wrap(UI_SMALL, x + 10, y + 31, w - 20, 9, 3,
                 T("Android is asking you to install it. When it has finished, open the game again."), C_INK_SOFT);
#endif
  } else {
    if (update_cancelling()) snprintf(line, sizeof line, "%s", T("Cancelling..."));
    else if (state == UPDATE_DOWNLOADING) snprintf(line, sizeof line, T("Downloading... %d%%"), percent);
    else snprintf(line, sizeof line, "%s", T("Putting it in place..."));
    ui_text(UI_SMALL, x + 10, y + 32, line, C_INK_SOFT);
    ui_bar(x + 10, y + 39, w - 20, state == UPDATE_DOWNLOADING ? percent : 100, 100);
  }
  const char *opt[2];
  int n = updating_buttons(state, opt), ow[2] = { 0, 0 }, all = 0;
  for (int k = 0; k < n; k++) { ow[k] = ui_text_w(UI_BODY, opt[k]) + 24; all += ow[k] + (k ? 8 : 0); }
  int ox = x + w / 2 - all / 2, oy = y + 58;
  for (int k = 0; k < n; k++) {
    if (L.confirm_sel == k) { ui_rect(ox, oy, ow[k], 14, C_SELECT); ui_hand(ox + 2 + (int)((L.frame / 10) & 1), oy + 4); }
    ui_text(UI_BODY, ox + 16, oy + 11, opt[k], C_INK);
    L.chits[k].x = ox; L.chits[k].y = oy; L.chits[k].w = ow[k]; L.chits[k].h = 14; L.chits[k].v = k;
    ox += ow[k] + 8;
  }
}

/* what a version brought: its lines, the versions on either side of it at
 * the bottom, and a bar when there is more than fits */
static void draw_news(void)
{
  int x = s_ox + 14, y = 20, w = NEWS_W, h = 184, top = y + 24, tall = NEWS_ROWS * 10;
  ui_dim(0, 0, g_ui_w, g_ui_h, 1);
  ui_frame(x, y, w, h, C_PAPER);
  char t[256]; snprintf(t, sizeof t, T("What's new in v%s"), news_version(L.news_i));
  ui_text_c(UI_BODY, x + w / 2, y + 16, t, C_INK);
  for (int k = 0; k < NEWS_ROWS && L.news_top + k < s_news_n; k++) {
    const NewsLine *l = &s_news_line[L.news_top + k];
    snprintf(t, sizeof t, "%.*s", l->len, s_news + l->from);
    ui_text(UI_SMALL, x + 10 + l->indent, top + 8 + k * 10, t, l->part ? C_GREEN_DARK : C_INK);
  }
  if (s_news_n > NEWS_ROWS) {
    int bx = x + w - 11, by = top + 6, bh = tall - 12, size = bh * NEWS_ROWS / s_news_n;
    if (size < 8) size = 8;
    ui_rect(bx, by, 3, bh, C_PAPER_DARK);
    ui_rect(bx, by + (bh - size) * L.news_top / (s_news_n - NEWS_ROWS), 3, size, C_WOOD);
    if (L.news_top) for (int j = 0; j < 3; j++) ui_hline(bx + 1 - j, by - 5 + j, 1 + 2 * j, C_WOOD_DARK);
    if (L.news_top + NEWS_ROWS < s_news_n) for (int j = 0; j < 3; j++) ui_hline(bx + 1 - j, by + bh + 4 - j, 1 + 2 * j, C_WOOD_DARK);
  }
  L.news_hits[NEWS_UP] = (struct Hit){ x, top, w, tall / 2, 0 };
  L.news_hits[NEWS_DOWN] = (struct Hit){ x, top + tall / 2, w, tall / 2, 0 };
  const char *ok = T("OK");
  int bw = ui_text_w(UI_BODY, ok) + 34;         /* wide enough for the hand and a translated label ("Aceptar", not just "OK") */
  int ox = x + w / 2 - bw / 2, oy = y + h - 20;
  ui_rect(ox, oy, bw, 14, C_SELECT);
  ui_hand(ox + 7 + (int)((L.frame / 10) & 1), oy + 4);
  ui_text_c(UI_BODY, ox + bw / 2 + 5, oy + 11, ok, C_INK);
  L.news_hits[NEWS_OK] = (struct Hit){ ox, oy, bw, 14, 0 };
  for (int k = NEWS_NEWER; k <= NEWS_OLDER; k++) {
    int i = k == NEWS_NEWER ? L.news_i - 1 : L.news_i + 1, side = ox - x - 4;
    L.news_hits[k] = (struct Hit){ 0 };
    if (i < 0 || i >= news_versions()) continue;
    snprintf(t, sizeof t, "v%s", news_version(i));
    if (k == NEWS_NEWER) {
      for (int j = 0; j < 4; j++) ui_vline(x + 13 - j, oy + 4 + j, 7 - 2 * j, C_WOOD_DARK);
      ui_text(UI_SMALL, x + 18, oy + 10, t, C_INK_SOFT);
      L.news_hits[k] = (struct Hit){ x, oy - 2, side, 20, 0 };
    } else {
      for (int j = 0; j < 4; j++) ui_vline(x + w - 14 + j, oy + 4 + j, 7 - 2 * j, C_WOOD_DARK);
      ui_text_r(UI_SMALL, x + w - 18, oy + 10, t, C_INK_SOFT);
      L.news_hits[k] = (struct Hit){ x + w - side, oy - 2, side, 20, 0 };
    }
  }
}

void launcher_draw(uint32_t *dst, int w, int h, const uint32_t *game, uint32_t frame)
{
  ui_target(dst, w, h);
  s_ox = (w - 256) / 2;
  if (game) {
    memcpy(dst, game, (size_t)w * h * 4);
    ui_dim(0, 0, w, h, 1);
  } else {
    ui_scene(frame);
  }
  L.nhits = 0; L.ntabhits = 0;
  build();
  if (L.sel[L.page] >= L.nitems) L.sel[L.page] = L.nitems ? L.nitems - 1 : 0;
  const char *hint = nav_hint();
  switch (L.page) {
  case P_MAIN: draw_main(); break;
  case P_GAMES: {
    draw_header(T("Choose your ROM"), 0, NULL);
    draw_list(28);
    const Item *it = L.nitems ? &L.items[L.sel[P_GAMES]] : NULL;
    if (it && it->id >= A_GAME) {
      Game *g = &L.games[it->id - A_GAME];
      char d[1400];
      if (g->verdict == -2) snprintf(d, sizeof d, "%s\n%s", verdict_text(g->verdict), g->path);
      else snprintf(d, sizeof d, "%s\n\"%s\"  ·  %u KB  ·  CRC %08X\n%s", verdict_text(g->verdict), g->title,
                    (unsigned)(g->size / 1024), (unsigned)g->crc, g->path);
      textbox(d, hint);
    } else textbox(it && (it->id == A_QUIT || !L.no_rom) ? it->desc
                   : T("First time: choose your own copy of Harvest Moon (USA, Europe or Japan). It is checked and remembered; next time the game opens with it."), hint);
    break;
  }
  case P_OPTIONS: {
    const char *tabs[2] = { T("Screen"), T("General") };
    draw_header(T("Options"), 2, tabs);
    draw_list(38);
    break;
  }
  case P_CONTROLS: {
    const char *tabs[3] = { T("Keyboard"), T("Gamepad"), T("Touch") };
    draw_header(T("Controls"), 3, tabs);
    draw_list(38);
    break;
  }
  case P_MODS: {
    const char *tabs[4] = { T("General"), T("Farm"), T("Love and family"), T("Cheats") };
    draw_header(T("Improvements"), 4, tabs);
    draw_list(38);
    break;
  }
  case P_PACKS:
    draw_header(T("Mods"), 0, NULL);
    draw_list(28);
    break;
  case P_STATES: {
    const char *tabs[2] = { T("Save"), T("Load") };
    draw_header(T("Save states"), 2, tabs);
    draw_list(38);
    break;
  }
  }
  if (L.page != P_MAIN && L.page != P_GAMES) {
    const Item *it = L.nitems ? &L.items[L.sel[L.page]] : NULL;
    textbox(it ? it->desc : "", hint);
  }
  if (L.wait) draw_wait();
  if (L.confirm) draw_confirm();
  if (L.updating) draw_updating();
  if (L.news) draw_news();
}
