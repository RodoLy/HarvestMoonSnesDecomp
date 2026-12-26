/* config.h — the native build's settings (config.ini next to the program)
 * and the keys (keybinds.ini, the recompilation's own file and format). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include <SDL3/SDL.h>

enum { NBUTTONS = 12, MAX_GAMES = 16 };
/* the pads' bits as $4218/$4219 read them */
enum { B_B = 0x8000, B_Y = 0x4000, B_SELECT = 0x2000, B_START = 0x1000, B_UP = 0x0800,
       B_DOWN = 0x0400, B_LEFT = 0x0200, B_RIGHT = 0x0100, B_A = 0x0080, B_X = 0x0040,
       B_L = 0x0020, B_R = 0x0010 };
/* the buttons in the order the controls page lists them */
typedef struct { const char *ini, *label; uint16_t mask; } ButtonInfo;
extern const ButtonInfo kButtons[NBUTTONS];

enum { WEATHER_STOCK, WEATHER_SUNNY, WEATHER_RAIN, WEATHER_NO_STORMS };

/* the camera's zoom and the dialogues' size (Options), percent: what the menu
 * and the keys go through */
enum { ZOOMS = 11, TEXT_SIZES = 9 };
extern const int kZooms[ZOOMS], kTextSizes[TEXT_SIZES];

/* the picture's shape (Options > Widescreen); the numbers are config.ini's */
enum { WIDE_OFF, WIDE_SCREEN /* the screen's own */, WIDE_16_10, WIDE_16_9, WIDE_21_9, WIDE_32_9, WIDE_COUNT };
/* the places outside, each in every season, that can keep a zoom of their own (mods_zoom_place) */
enum { PLACE_FARM, PLACE_TOWN, PLACE_SQUARE, PLACE_ROAD, PLACE_MOUNTAIN, PLACE_SPRING, PLACE_SUMMIT, PLACE_SKY, PLACE_WEDDING, PLACES };
extern const char *const kPlaceZooms[PLACES];   /* "Farm zoom"... (for T()) */
typedef struct {
  /* games */
  char rom[1024];                    /* the one to play */
  char games[MAX_GAMES][1024];       /* more ROM files picked by hand */
  int ngames;
  /* video and sound */
  bool fullscreen, vsync, sprite_limits, exact_pixels, smooth;
  int widescreen;                    /* WIDE_...: the picture's shape */
  int zoom;                          /* the camera's, on the maps: percent (100: the console's), ZOOM_MIN to ZOOM_MAX (mods.h) */
  int zoom_indoors;                  /* the same inside houses, shops, barns and caves; 0: as `zoom` */
  bool zoom_by_place;                /* a zoom changed by hand is the place's, and comes back with it: */
  int place_zoom[PLACES];            /* each one's; 0: as `zoom` */
  int text_size;                     /* the dialogues', on the maps: percent, TEXT_MIN to TEXT_MAX */
  int scale;                         /* window: 1..6 times the picture */
  int filter;                        /* the picture's look: 0 plain, 1 scanlines, 2 CRT, 3 green (smooth pixels: `smooth`) */
  int volume;                        /* 0..100 */
  int ff_speed;                      /* fast forward: 2, 3, 4, 6 */
  char language[8];                  /* "es", "en", "it" */
  bool show_launcher;                /* the launcher first, at start */
  char last_seen_version[16];        /* update.c: "what's new" shows once past this */
  /* improvements (the recompilation's quality-of-life package) */
  bool fast_text, pause_menu, endless, walk_crops, single_seed, mouse, crop_bag, hand_feed, wife_help, wife_clothes, goddess, male_suitors;
  int day_length;                    /* 0 off; 1 1.5x, 2 2x, 3 3x, 4 4x */
  /* cheats */
  bool money, stamina, freeze_clock, stock, bags;
  int weather;                       /* WEATHER_* */
  /* controls */
  int touch;                         /* on-screen controls: TOUCH_AUTO, _ALWAYS, _OFF (touch.h) */
  bool second_screen;                /* a second screen (the AYN Thor's): the pause menu, live */
  /* the community's mods turned on (mods/<folder>): their folders, ';' between */
  char mods_on[2048];
  SDL_Scancode keys[NBUTTONS];
  SDL_GamepadButton pad[NBUTTONS];
} Config;

extern Config g_cfg;
void config_defaults(Config *c);
void config_default_keys(Config *c);
void config_default_pad(Config *c);
void config_load(void);
void config_save(void);
const char *config_dir(void);        /* the program's folder ("" when unknown); on Android the
                                        app's own folder in the shared storage */
void config_add_game(const char *path);
