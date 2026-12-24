/* mods.h — the recompilation's improvements, for the native build:
 * cheats, fast text, longer days, OPTIONS on the title screen, widescreen
 * and the endless game. Which are on is g_cfg (config.h). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* At every frame's end, before it is drawn. */
void mods_frame(uint8_t *ram);
/* The pads the game will read next frame (the title's OPTIONS entry moves
 * its cursor through them); true in *open_launcher when A was pressed on
 * OPTIONS. */
uint16_t mods_pad(uint16_t pad, bool *open_launcher);

/* Widescreen: the width of the picture (256, or the screen's shape while it is on) and the
 * margins to draw this frame (0 on screens that are not a map). */
int mods_field_width(void);
/* the improvements' own marks over the picture (the seeds left; px NULL:
 * only whether there are any); false: none */
bool mods_hud(uint32_t *px, int w, int h);
/* mouse controls: the pointer on the field (-1: outside), a button (0 none,
 * 1 left, 2 right) going down or up; the buttons it presses this frame */
void mods_mouse(int fx, int fy, int button, bool down);   /* with layers (mods_view): on the map's picture */
uint16_t mods_mouse_pad(uint16_t pad);
/* the crop bag: key = its key is down (Q, left trigger, middle button) */
uint16_t mods_bag_pad(uint16_t pad, bool key);
/* for the pause menu's Bag tab: the items of the places (0 = empty), how
 * many of each (counts: NULL, or 1-10 each) and how many places are used;
 * one of place i out when the game goes on; its 12x12 picture */
int mods_bag_items(uint8_t out[9], uint8_t counts[9]);
bool mods_bag_choose(int i);
/* the place the bag key works on: chosen with the menu's cursor (-1 none);
 * the one it takes out of now (the chosen one, else the last; -1 empty) */
void mods_bag_select(int i);
int mods_bag_selected(void);
/* all that place i holds into the shipping box, when the game goes on
 * (as the bag key held there): OK, or why not */
enum { BAG_SHIP_OK, BAG_SHIP_EMPTY, BAG_SHIP_NO_PRICE, BAG_SHIP_NOT_HERE };
int mods_bag_ship(int i);
bool mods_bag_add(uint8_t it);         /* tests: one into the bag, as Q would */
/* hand feeding: A with fodder in hand, facing a grown cow in the barn */
uint16_t mods_feed_pad(uint16_t pad);
/* the barn troughs' bits (as $0932) of the cows fed by hand today: they
 * count as fed at night, their troughs stay empty */
uint16_t mods_hand_fed(void);
void mods_bag_icon(int x, int y, uint8_t it);
/* an item's own sprite (case: GetItemSprite's, 1 = carried), 16 x 16, colours
 * from the game's palettes (0 = see-through); false if it has none */
bool mods_item_sprite(uint8_t it, int kase, uint32_t out[256]);
/* any sprite of the game (its first frame), centred in w x h */
bool mods_sprite(uint16_t sprite, bool flip, uint32_t *out, int w, int h);
void mods_ws_margins(int *left, int *right);
/* the background layers kept in the 256 (a mask: 1 BG1, 2 BG2, 4 BG3, 8 BG4) */
unsigned mods_ws_clamp(void);
/* the background layers whose margins reflect the picture */
unsigned mods_ws_mirror(void);
/* the intro's farm: the range BG1's camera is drawn within (false: as it is) */
bool mods_ws_bg1_camera(int *lo, int *hi);
/* the drawing's camera, in pixels to the right of the game's (the wide view
 * stops at the map's edges); *bg2: BG2 moves with it */
int mods_ws_shift(bool *bg2);
/* the whole map's tiles (a word each, *cols a row), for the columns of the
 * margins that video memory has not got; NULL: not needed */
const uint8_t *mods_ws_map(int *cols, int *rows);
/* The camera's zoom and the dialogues' size (Options): on a map, with one of
 * them not at 100%, the picture is made of layers: the map seen through
 * `ModsView`, and the text (BG3) over it, each at its own scale. `on` false:
 * the one picture of always (mods_ws_margins). */
typedef struct {
  bool on;
  int w, h;        /* the picture of the map, in its pixels: as much of it as the zoom shows, centred on the window */
  int l, r;        /* columns past the game's 256 (moved by mods_ws_shift) that are map; the rest, black */
  int top, bottom; /* the rows [top, bottom) that are map */
  int y0;          /* the game's screen line its first row is (0: the first one) */
  int bg2_y;       /* how far down BG2's picture moves with it */
} ModsView;
const ModsView *mods_view(void);
/* how much of the map the window shows, in its pixels (256 x 224 at 100% on
 * 4:3); the host's, before mods_frame */
void mods_view_size(float w, float h);
/* the camera's zoom on the map being seen, percent (indoors it can have its
 * own, Options > Indoor zoom), and whether it is that one */
int mods_zoom(void);
bool mods_zoom_is_indoors(void);
/* the screen line just under what the window shows (224 at 100%) */
int mods_screen_bottom(void);
/* worked out again for the frame already made (an option changed in a menu) */
void mods_view_again(void);
/* the widest margins a side (256 + 2 x 272 = 800: a little over 32:9) and
 * those of 16:9; the margins of the screen's shape: mods_ws_budget(). The
 * widest and highest picture of the map with the camera's zoom: a map of four
 * screens (as wide as the picture chip draws, kPpuExtraLeftRight), and 50%. */
enum { WS_BUDGET = 272, WS_16_9 = 71, VIEW_W_MAX = 1024, VIEW_H_MAX = 452 };
enum { ZOOM_MIN = 50, ZOOM_MAX = 200, TEXT_MIN = 50, TEXT_MAX = 150 };   /* percent */
int mods_ws_budget(void);
/* the screen's width / height (the widescreen follows it) */
void mods_screen_aspect(float a);

/* The endless game. The host keeps a copy of the whole machine at the
 * start of each GameLoop frame while mods_endless_keep() says so, and
 * loads it back when mods_endless_restore() does (once: it then returns
 * false until the next time). */
bool mods_endless_keep(void);
bool mods_endless_restore(void);
void mods_endless_kept(bool ok);       /* the copy was (or could not be) made */
void mods_endless_restored(void);      /* it was loaded back */
void mods_reset(void);                 /* a new game / ROM: forget everything */
typedef struct SaveLoadInfo SaveLoadInfo;
void mods_saveload(SaveLoadInfo *i);   /* their part of a save state (native/hw.c) */
void mods_bag_saveload(SaveLoadInfo *i);   /* the crop bag's part, after theirs */
void mods_bag_counts_saveload(SaveLoadInfo *i);   /* how many of each in the bag, after it */
void mods_feed_saveload(SaveLoadInfo *i);          /* the cows fed by hand today, after it */
/* a state was loaded; kept: it had their part; bag: the bag's; counts: the
 * bag's counts; fed: the cows fed by hand */
void mods_state_loaded(bool kept, bool bag, bool counts, bool fed);
