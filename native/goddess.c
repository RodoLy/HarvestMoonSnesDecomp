/*
 * goddess.c — the Goddess of Spring (an improvement, off by default): her
 * hearts, her lines and the proposal. She is the game's own (event group
 * $17, the small pond on the mountain that the winter quake opens, where
 * using the axe brings her out once).
 *
 * Offerings. Whatever the player throws into her small pond (tile $F4 on
 * the mountain, src/items.c) is an offering; the game's own scene with the
 * axe is left as it is. The first one each day counts: it raises (or
 * lowers) her hearts by what the thing is worth, read from the game's own
 * sale table ($81:A094, the money a sale pays), and her favourites — the
 * dear ones — count much more. Later offerings that day only get a line.
 * Each time she comes out of the water to say it, in her scene at the pond
 * (as for the feather: see The proposal, below).
 *
 *   favourites  Fullmoon Berry, Large Milk, Cake
 *   disliked    Poison Mushroom
 *   the rest    their sale money (10 to 30)
 *
 * At ten hearts, a feather proposes, shown at her pond (see The proposal,
 * below): not the Blue Feather the girls are shown, but the Golden
 * Feather, sold by the same woman for more (see The Golden Feather).
 *
 * Hearts go from 0 to 1000 (ten hearts, 100 each, as the girls' in the
 * pause menu) and are kept in the diary (src/save.c, +26 to +2B).
 *
 * The wedding. A week after the proposal, the next time the player is on
 * the farm and free to move, the game's own wedding plays: the scene in
 * front of the church (map $2D, event group $1E) that a girl's yes leads
 * to. Its first script picks the bride by the wife's bit ($7F1F66 bits
 * 0-4), so Maria's bit is lent for that moment and taken back as soon as
 * the scene is on (nothing later in it reads the bit, and the night that
 * follows the scene must not find a wife). While it plays, the slots are
 * dressed through g_hm_slot_picture (UpdateSlotSprite, src/events.c):
 *   - the bride (slot 1, Maria's wedding sprites $330-$333) is the
 *     Goddess ($315 / $316, the frames of her scene at the pond);
 *   - slot 3 and the six guests (slots 4-9) are the seven Harvest Sprites
 *     (the elves: $309-$30E, front, back and side), facing the couple and
 *     stepping in place now and then;
 *   - the pastor (slot 2) and the groom (slot $0A) stay as they are.
 * Her frames use OBJ palette 0, the elves' palette 5. Palettes 4-7 take
 * the town's colour math (they come out washed), so the elves are moved
 * to palette 0 too: the slot's flip word is XORed into each piece's OAM
 * attributes (DrawGameObject, src/objects.c), and $0A there turns 5 into
 * 0. In the town palette 0 holds a townsman's colours; no one left on
 * screen needs them, so it is given hers ($A9:E000, the OBJ table's last,
 * which is the elves' too) every frame of the scene.
 *
 * Married life. From then on she is seen, as herself: the game's event
 * slot $13 (the one it gives a wife) holds her picture ($315 / $316, now
 * and then the other, as if breathing) running an idle script of the
 * game's own ($B3:8DED: wait a frame, again). Where:
 *   - at home in the morning, until 9:00, and again from 18:00;
 *   - by the barn's door from 9:00 until 18:00 (at home all day when it
 *     rains or snows);
 *   - and, out on the farm, at midday (11:00 to 15:00, when the wives go to
 *     their chores: Maria sweeps), she has her own: she floats over the
 *     field and blesses it, with the sparkles of her scene at the pond
 *     ($317, in slot $14, a child's: she has none). Only then.
 * She is a goddess: she does not walk, she floats. She bobs up and down
 * (a pixel or two, slowly) and glides from one of a few places to another
 * (around the barn's door), resting a while at each; at home she keeps to
 * one place, by the table (in the house extended twice, the wives' own,
 * and she comes out of the bedroom to it, as they would). She keeps still
 * while the player is close, so she can be talked to.
 * Her pictures use OBJ palette 0 and her sparkles palette 3; with her as
 * the wife there is no other wife or child to need palette 3, so both are
 * drawn with it (the flip word's palette bits, $06 for her) and it is given
 * her colours while she is on the map.
 *
 * The town's days. The game only leaves the wife out of its festivals
 * (each girl's script there skips the one married); the Goddess is never
 * at them, so nothing changes there. On each of those days her first line
 * is about it, and on Thanksgiving (winter 10) she gives the player a cake,
 * as the wives do (text $292: in his hands, and 10 happiness more).
 *
 * Under 200 hearts (a poisoned offering or a few) she goes back to her
 * spring, as a wife to her parents' house: she is not at home nor on the
 * farm until offerings bring her back to 200.
 *
 * Everything she says, at the pond too (offerings, the hint, the
 * proposal), is in the game's own text box with its letter sound.
 *
 * Talking to her: A in front of her opens the game's own text box
 * (textbox.c: its frame and font, the letters one by one with the game's
 * letter sound), with her line for the place and the day; talking again
 * that day brings the next line. Her words are in English, as the game's;
 * in Japanese with the Japanese ROM (japanese.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppu.h"
#include "hm_decomp.h"
#include "hm_ram.h"
#include "hm_vars.h"
#include "native.h"
#include "config.h"
#include "i18n.h"
#include "suitors.h"
#include "wife.h"
#include "host.h"
#include "goddess.h"

extern Ppu *g_ppu;
#include "textbox.h"
#include "ui.h"

enum { LEAST_LOVE = 200 };            /* married, under it she goes back to her spring (as a wife to her parents) */
#define SALE_TABLE 0x81A094            /* per item 3 bytes: its text, then the money */
/* GODDESS_HINTED/ENGAGED/MARRIED: goddess.h. Engaged: the wedding is a week
 * after the proposal (the day of the last offering). */
enum {
  IT_POISON_MUSHROOM = 0x02, IT_FULLMOON_BERRY = 0x05, IT_CAKE = 0x06,
  IT_LARGE_MILK = 0x17,
};

static int today(void) { return g_ram[HM_YEAR] * 120 + (g_ram[HM_SEASON] & 3) * 30 + g_ram[HM_DAY]; }

static unsigned sale_money(uint8_t item)
{
  uint32_t a = HM_ROM(SALE_TABLE) + 3u * item + 2u;
  return g_rom[(a >> 16 & 0x3F) << 15 | (a & 0x7FFF)];
}

static void add_hearts(int d)
{
  int v = (int)g_hm_goddess_hearts + d;
  if (v < 0) v = 0;
  if (v > 1000) v = 1000;
  g_hm_goddess_hearts = (uint16_t)v;
}

/* her line for an offering, by how much she likes you now (0-3: up to 299,
 * 599, 899, more) and how much she liked the thing (0 disliked, 1 plain,
 * 2 fine, 3 a favourite) */
static const char *const kLines[4][4] = {
  { "...Poison? Please don't.",
    "Oh, an offering. Thank you, traveler.",
    "That's a fine thing to give. Thank you.",
    "Oh! This is one of my favourites. How did you know?" },
  { "That's not something I can accept.",
    "You come here often. The pond is glad.",
    "You always bring such nice things.",
    "My favourite! You remembered!" },
  { "...I thought you liked me.",
    "I was hoping you'd come today.",
    "Thank you. I think about your farm a lot.",
    "You spoil me... I'll treasure it." },
  { "Why would you bring me this?",
    "Seeing you is the best part of my day.",
    "Every time you come, the water shines brighter.",
    "I love it... and I think I love you, too." },
};

/* What she says goes in the game's own text box (textbox.c), as the
 * game's people talk: each say() is wrapped to the box's width and starts
 * a page of its own; the box opens at the end of the frame
 * (goddess_dialog_wanted). */
enum { PAGES = 6 };   /* as many as the box takes (textbox.h) */
static char s_said[PAGES * TEXTBOX_LINES][TEXTBOX_BYTES];   /* the pages' lines */
static int s_said_pages;
static void say(const char *words)
{
  int n = textbox_wrap(textbox_words(words), s_said + s_said_pages * TEXTBOX_LINES, (PAGES - s_said_pages) * TEXTBOX_LINES);
  s_said_pages += (n + TEXTBOX_LINES - 1) / TEXTBOX_LINES;
}
/* the box's pages: what she said */
static void said_pages(TextboxTalk *t)
{
  t->pages = s_said_pages;
  for (int p = 0; p < s_said_pages; p++)
    for (int i = 0; i < TEXTBOX_LINES; i++) {
      const char *line = s_said[p * TEXTBOX_LINES + i];
      t->lines[p][i] = line[0] ? line : NULL;
    }
}

static bool s_offered;                               /* she comes out to answer (goddess_frame) */
static void offer(uint8_t *ram, uint8_t item)
{
  (void)ram;
  if (!g_cfg.goddess || item == 0) return;
  s_offered = true;
  if (g_hm_goddess_flags & GODDESS_ENGAGED) {
    say("I'm getting ready for our wedding. See you soon!");
    return;
  }
  int d, like;
  switch (item) {
  case IT_FULLMOON_BERRY: d = 160; like = 3; break;
  case IT_LARGE_MILK:     d = 120; like = 3; break;
  case IT_CAKE:           d = 120; like = 3; break;
  case IT_POISON_MUSHROOM: d = -60; like = 0; break;
  default: {
    unsigned m = sale_money(item);
    d = m ? (int)m : 5;
    like = m >= 30 ? 2 : 1;
  }
  }
  if (g_hm_goddess_day == (uint16_t)today()) {
    say("You already brought me something today. Come back tomorrow!");
    return;
  }
  int tier = g_hm_goddess_hearts < 300 ? 0 : g_hm_goddess_hearts < 600 ? 1 : g_hm_goddess_hearts < 900 ? 2 : 3;
  bool was_away = g_hm_goddess_hearts < LEAST_LOVE;
  g_hm_goddess_day = (uint16_t)today();
  add_hearts(d);
  say(kLines[tier][like]);
  if (g_hm_goddess_flags & GODDESS_MARRIED) {          /* married: under 200 she keeps to her spring */
    bool away = g_hm_goddess_hearts < LEAST_LOVE;
    if (away && !was_away) say("I need some time at my spring... I won't be home for a while.");
    else if (away) say("I'm not ready to come home yet.");
    else if (was_away) say("...I've missed our home. I'll be waiting there for you.");
  }
  if (g_hm_goddess_hearts >= 1000 && !(g_hm_goddess_flags & GODDESS_HINTED)) {
    g_hm_goddess_flags |= GODDESS_HINTED;
    say("...If you ever showed me a Golden Feather here, I might say something important.");
  }
}

/* ── The proposal ───────────────────────────────────────────────────────
 * The Blue Feather is a tool, not a thing to throw: it is shown (used),
 * as to the girls. Shown facing her small pond (tile type $F4 in front, on
 * the mountain), with her ten hearts, the house built up once and no other
 * wife, it is a yes; the day is kept, the wedding is a week later.
 * ToolUsedBlueFeather calls feather_used during the game's frame; the
 * pond is looked at once the frame is over.
 *
 * She comes out to answer, in the game's own scene: the one the axe calls
 * at her pond (event group $17, script 0, slot 0). Its helper (slot 1)
 * rises out of the water as her ($315), with her sparkles (slot 2), waits
 * half a second and starts its text ($31E: her greeting and the gold axe's
 * question); then the answer picks what follows (0 / 1, texts $31F /
 * $320), and either way she goes back ($316) and the scene ends. Here that
 * text is not opened (g_hm_script_text): her answer to the feather is said
 * in its place, in the game's text box, and the answer is left as neither
 * 0 nor 1, so the scene goes straight to her leaving. The gold axe that
 * floats up and down to the player meanwhile (slot 2, $B4:8E94 / 8EAE) is
 * her sparkles instead ($317, moved to her palette 0 by the flip word),
 * in this scene only: the axe's own is left as it is. */
enum { POND_SCENE_GROUP = 0x17, POND_SCENE_TEXT = 0x31E, NO_ANSWER = 0xFF, POND_SPARKLES = 0x317 };
static int slot16(uint32_t at, int field);          /* below, with the wedding */
static void dress(uint32_t at, int sprite, bool flip, int palette_xor);
/* a slot's script, by its address in the USA ROM (as it is named here:
 * another version has it where src/romver.c says), and one put in a slot */
static uint32_t script_of(uint32_t at) { return hm_rom_usa((uint32_t)g_ram[at + SLOT_SCRIPT_BANK] << 16 | (uint32_t)slot16(at, SLOT_SCRIPT)); }
static void set_script(uint32_t at, uint32_t usa)
{
  uint32_t a = hm_rom_at(usa);
  g_ram[at + SLOT_SCRIPT] = (uint8_t)a; g_ram[at + SLOT_SCRIPT + 1] = (uint8_t)(a >> 8);
  g_ram[at + SLOT_SCRIPT_BANK] = (uint8_t)(a >> 16);
}
static enum { NO_SCENE, SCENE_STARTED, SCENE_TALKING } s_scene;

static bool shop_text(uint8_t *ram, uint16_t text);   /* The Golden Feather, below */
static void seller_sunday(void);
static void golden_shown(void);
static void bride_lift(void);                         /* the wedding, below */
static void night_wife(uint8_t *ram, bool done);   /* Children, below */
static void lend_for_ending(uint8_t *ram);
static void map_events(uint8_t *ram, bool done);
static uint16_t ending_words(uint8_t *ram, uint16_t text);   /* The ending, below */
static bool scene_text(uint8_t *ram, uint16_t text)
{
  if (shop_text(ram, text)) return true;
  if (s_scene != SCENE_STARTED || text != POND_SCENE_TEXT) return false;
  ram[HM_ANSWER] = NO_ANSWER;
  s_scene = SCENE_TALKING;                           /* her words, held until now, may show */
  return true;
}
static int s_scene_frames;                           /* the scene's frames: its sparkles, while it lasts */
static void scene_picture(uint8_t *ram, uint32_t at)
{
  (void)ram;
  if (!s_scene_frames) return;
  uint32_t pc = script_of(at);
  if (pc >= 0xB48E94 && pc < 0xB48EC5) dress(at, POND_SPARKLES, false, 3);   /* the gold axe's scripts */
}
static void call_her_out(void)
{
  HmRegs r;
  memset(&r, 0, sizeof r);
  r.db = 0x7E;
  r.a = 0; r.x = POND_SCENE_GROUP; r.y = 0;          /* slot 0, as the axe starts it */
  hm_StartEventScriptLong(g_ram, &r);
  s_scene = SCENE_STARTED;
  s_scene_frames = 1;
  g_hm_slot_picture = scene_picture;
}
static bool s_feather_used;
/* Promised to her (or wed), the feather is hers: the girls are not to see
 * it. The game marks it shown ($7F1F5E bit $0040) for the girls' scripts
 * of this frame (Event_FacePlayerIfSpokenTo) and clears it once they ran;
 * taken back here, at once, they never do. */
static void feather_used(void)
{
  s_feather_used = true;
  if (g_cfg.goddess && (g_hm_goddess_flags & (GODDESS_ENGAGED | GODDESS_MARRIED)))
    hm_wr16(g_ram, HM_FLAGS_5E, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_5E) & ~0x0040));
}

static bool facing_her_pond(void)
{
  int map = g_ram[HM_MAP_ID];
  if (map < 0x10 || map > 0x13) return false;      /* the mountain, each season */
  static const int ahead[4][2] = { { 0, 16 }, { 0, -16 }, { 16, 0 }, { -16, 0 } };
  int f = hm_rd16(g_ram, 0xDA) & 3;                  /* the way the player faces */
  HmRegs r;
  memset(&r, 0, sizeof r);
  r.db = 0x7E;
  r.a = 2;
  r.x = (uint16_t)(hm_rd16(g_ram, HM_PLAYER_X) + ahead[f][0]);
  r.y = (uint16_t)(hm_rd16(g_ram, HM_PLAYER_Y) + ahead[f][1]);
  hm_GetTileProperty(g_ram, &r);                     /* X = the tile's type */
  return r.x == 0xF4;
}

static void propose(void)
{
  if (g_hm_goddess_flags & GODDESS_MARRIED) { say("I still have your feather, dear. It's by the pond."); return; }
  if (g_hm_goddess_flags & GODDESS_ENGAGED) { say("I'm getting ready for our wedding. See you soon!"); return; }
  if (hm_rd16(g_ram, HM_FLAGS_66) & 0x001F) { say("A feather...? You already gave your heart to someone. Be good to her."); return; }
  if (suitors_taken()) { say("A feather...? You already gave your heart to someone. Be good to him."); return; }   /* (male suitors, suitors.c) */
  if (g_hm_goddess_hearts < 1000) { say("A feather...? How pretty. But we hardly know each other yet."); return; }
  if (!(g_hm_goddess_flags & GODDESS_GOLDEN_FEATHER)) {
    say("A Blue Feather...? It's lovely, but it's for the girls in town. A goddess's feather shines like gold.");
    return;
  }
  if (!(hm_rd16(g_ram, HM_FLAGS_64) & 0x0040)) { say("A Golden Feather... for me? Oh... But where would we live? Your house is so small."); return; }
  g_hm_goddess_day = (uint16_t)today();
  g_hm_goddess_flags |= GODDESS_ENGAGED;
  say("A Golden Feather... for me? Yes. Yes, I'll marry you! In a week, at the church.");
}

static void wedding_pose(void);
static void married_pose(void);
static void ending_pose(void);
void goddess_frame(void)
{
  g_hm_goddess_on = g_cfg.goddess;
  g_hm_spring_offer = g_cfg.goddess ? offer : NULL;
  g_hm_feather_used = g_cfg.goddess ? feather_used : NULL;
  g_hm_script_text = g_cfg.goddess ? scene_text : NULL;
  g_hm_auto_text = g_cfg.goddess ? ending_words : NULL;
  g_hm_night_wife = g_cfg.goddess ? night_wife : NULL;
  g_hm_map_events = g_cfg.goddess ? map_events : NULL;
  if (g_cfg.goddess && hm_diary_loaded(g_ram)) { seller_sunday(); golden_shown(); lend_for_ending(g_ram); }
  if (g_cfg.goddess) { bride_lift(); wedding_pose(); married_pose(); ending_pose(); }
  if (s_offered) {                                   /* an offering: she comes out of her pond to answer */
    s_offered = false;
    if (g_cfg.goddess && hm_diary_loaded(g_ram) && s_scene == NO_SCENE) call_her_out();
  }
  if (s_feather_used) {
    s_feather_used = false;
    if (g_cfg.goddess && hm_diary_loaded(g_ram) && facing_her_pond() && s_scene == NO_SCENE) {
      propose();                                     /* her words, said when she is out */
      call_her_out();
    }
  }
  if (s_scene_frames && ++s_scene_frames > 900) {   /* the scene is long over (15 s): the axe's is the game's again */
    s_scene_frames = 0;
    if (g_hm_slot_picture == scene_picture) g_hm_slot_picture = NULL;
  }
  static int waited;                                 /* her text never came (the scene cut short): give up */
  if (s_scene == SCENE_STARTED) { if (++waited > 600) s_scene = NO_SCENE; } else waited = 0;
}

/* ── The wedding ──────────────────────────────────────────────────────── */
enum {
  WEDDING_MAP = 0x2D,                  /* the transition's map: the town, set for the wedding */
  LENT_WIFE = 0x0001,                  /* Maria's bit: her branch of the scene is the one dressed */
  SLOT_BRIDE = 1, SLOT_FIRST_GUEST = 3, SLOT_LAST_GUEST = 9,
  BRIDE_SPRITES = 0x330,               /* $330-$333: Maria in her wedding dress */
  GODDESS_SPRITE = 0x315,              /* and $316: the Goddess, her hands together */
  ELF_FRONT = 0x309, ELF_BACK = 0x30B, ELF_SIDE = 0x30D,   /* each and its step frame (+1) */
  COUPLE_X = 368,                      /* between the groom and the bride, at the door */
  GROUP_1E_FROM = 0xB4967A, GROUP_1E_TO = 0xB49A3F,   /* the scene's scripts, $B4:967A-$B4:9A3E */
};
#define GODDESS_PALETTE 0xA9E000       /* file 0x14E000: green hair, white dress (the elves' too) */
static enum { NO_WEDDING, WEDDING_ASKED, WEDDING_ON } s_wedding;
static unsigned s_wedding_frames;

static bool player_free(void)          /* as the pause menu's (native/pause.c) */
{
  uint16_t act = hm_rd16(g_ram, HM_PLAYER_ACTION);
  return hm_diary_loaded(g_ram) && g_ram[HM_INPUT_STATE] == 1 &&
         (act == 0 || act == 1 || act == 2 || act == 9) && g_ram[HM_ITEM_ON_HAND] == 0;
}
static int slot16(uint32_t at, int field) { return g_ram[at + field] | g_ram[at + field + 1] << 8; }
/* the slot's picture: a sprite, the flip ($40) and a palette change XORed
 * into its pieces' palettes (bits 1-3 of the flip word: $0A turns 5 into 0) */
static void dress(uint32_t at, int sprite, bool flip, int palette_xor)
{
  int anim = (flip ? 0x40 : 0) | palette_xor << 1;
  if (slot16(at, SLOT_SPRITE) == sprite && (g_ram[at + SLOT_ANIMATION] & 0x4E) == anim) return;
  g_ram[at + SLOT_SPRITE] = (uint8_t)sprite; g_ram[at + SLOT_SPRITE + 1] = (uint8_t)(sprite >> 8);
  g_ram[at + SLOT_ANIMATION] = (uint8_t)((g_ram[at + SLOT_ANIMATION] & ~0x4E) | anim);
  g_ram[at + SLOT_FLAGS] |= 0x04;                     /* the picture changed */
}
/* g_hm_slot_picture during the scene: the bride and the guests */
static void wedding_picture(uint8_t *ram, uint32_t at)
{
  (void)ram;
  if (s_wedding == NO_WEDDING) return;
  uint32_t script = script_of(at);
  if (script < GROUP_1E_FROM || script >= GROUP_1E_TO) return;
  int n = g_ram[at + SLOT_NUMBER], sprite = slot16(at, SLOT_SPRITE);
  if (n == SLOT_BRIDE && sprite >= BRIDE_SPRITES && sprite < BRIDE_SPRITES + 4) {
    dress(at, GODDESS_SPRITE + (sprite >= BRIDE_SPRITES + 2), false, 0);   /* the last two: her second frame */
  } else if (n >= SLOT_FIRST_GUEST && n <= SLOT_LAST_GUEST) {
    int dx = slot16(at, SLOT_X) - COUPLE_X;
    bool step = ((s_wedding_frames + (unsigned)n * 13u) / 20u) % 4u == 0;   /* a hop now and then */
    if (dx > -24 && dx < 24) dress(at, ELF_BACK + step, false, 5);   /* right in front: looking up at them */
    else dress(at, ELF_SIDE + step, dx < 0, 5);                      /* the side frame looks left; flipped, right */
  }
}
static void wedding_colours(void)              /* OBJ palette 0: hers */
{
  uint32_t from = HM_ROM(GODDESS_PALETTE);             /* in another version, where it has them (src/romver.c) */
  for (int i = 0; i < 32; i++) g_ram[HM_CGRAM_SHADOW + 256 + i] = hm_bus_rd8(g_ram, from + (uint32_t)i);
}
/* Her figure stands 4 pixels lower in its frame than the bride's she
 * replaces: next to the groom her head and feet were under his. Lifted in
 * the picture chip's object list, after the game made it and before the
 * frame is drawn: the bride's own pieces only (around her slot, palette 0;
 * the elves stand farther off, the Water Imp beside her on the right). */
enum { BRIDE_LIFT = 4 };
static void bride_lift(void)
{
  if (s_wedding != WEDDING_ON || !g_ppu) return;
  uint32_t bride = 0xB586u + 64u * SLOT_BRIDE;
  int sprite = slot16(bride, SLOT_SPRITE);
  if (!g_ram[bride] || (sprite != GODDESS_SPRITE && sprite != GODDESS_SPRITE + 1)) return;
  int sx = slot16(bride, SLOT_X) - hm_rd16(g_ram, HM_CAM_X), sy = slot16(bride, SLOT_Y) - hm_rd16(g_ram, HM_CAM_Y);
  for (int i = 0; i < 128; i++) {
    uint16_t pos = g_ppu->oam[2 * i], attr = g_ppu->oam[2 * i + 1];
    int x = PpuOamX(g_ppu, i), y = PpuOamY(g_ppu, i);
    if (((attr >> 9) & 7) != 0) continue;
    if (x < sx - 16 || x > sx + 8 || y < sy - 40 || y > sy + 8) continue;
    g_ppu->oam[2 * i] = (uint16_t)((pos & 0xFF) | (y - BRIDE_LIFT) << 8);
  }
}
/* Her poses, drawn for the native build: the game has her only from the
 * front, her hands together ($315). From the side (looking left; the
 * object's flip looks right; her pointed ear over her hair, as from the front), from the back, and her eyes
 * as the others': at home open, now and then shut (a blink); out on the
 * farm her own, as the game draws her. Her object keeps the
 * game's picture, two pieces of 16x16; its pieces' tiles in the picture
 * chip's memory are written with the pose every frame (the front: the
 * game's own, written back), and the flip set in its object list, after
 * the game made it and before the frame is drawn (as bride_lift). One
 * letter a pixel: the colour in her palette, '.' none; the rows from 14
 * pixels over her feet' line (-14) down to 9 under it. */
enum { POSE_FRONT, POSE_BLINK, POSE_OPEN, POSE_SIDE, POSE_SIDE_OPEN, POSE_BACK, POSES, POSE_TOP = -14 };
static const char *const kPose[POSES][24] = {
  { /* the game's own */
    "......eeeee.....",
    "....ee76667ee...",
    "...e766363367e..",
    "..e76366766367e.",
    "..e63667776636e.",
    ".e76367ccc76367e",
    ".e7667cbabc7667e",
    ".e677cbaaabc776e",
    ".e6eebeeaeebee6e",
    ".eebbcababacbbee",
    ".e7eecbbebbcee7e",
    ".e667ecbebce766e",
    ".e67eeedddeee66e",
    ".e7eff1ebe1ffe6e",
    ".ee1ffebebeff1ee",
    ".ee1febbebbef1ee",
    ".e6eebbefebbee6e",
    ".e6ebbe111ebbe6e",
    ".e77ee1fff1ee77e",
    "..ee11fffff11ee.",
    "...e1fffffff1e..",
    "..e11fffffff11e.",
    "...ee11fff11ee..",
    ".....eeeeeee....",
  },
  { /* her eyes shut as the others' */
    "......eeeee.....",
    "....ee76667ee...",
    "...e766363367e..",
    "..e76366766367e.",
    "..e63667776636e.",
    ".e76367ccc76367e",
    ".e7667cbabc7667e",
    ".e677cbaaabc776e",
    ".e6ebbeeaeebbe6e",
    ".eebbcabaabcbbee",
    ".e7eecbbabbcee7e",
    ".e667ecbcbce766e",
    ".e67eeedddeee66e",
    ".e7eff1ebe1ffe6e",
    ".ee1ffebebeff1ee",
    ".ee1febbebbef1ee",
    ".e6eebbefebbee6e",
    ".e6ebbe111ebbe6e",
    ".e77ee1fff1ee77e",
    "..ee11fffff11ee.",
    "...e1fffffff1e..",
    "..e11fffffff11e.",
    "...ee11fff11ee..",
    ".....eeeeeee....",
  },
  { /* her eyes open */
    "......eeeee.....",
    "....ee76667ee...",
    "...e766363367e..",
    "..e76366766367e.",
    "..e63667776636e.",
    ".e76367ccc76367e",
    ".e7667cbabc7667e",
    ".e677cbaaabc776e",
    ".e6ebbebabebbe6e",
    ".eebbcebabecbbee",
    ".e7eecbbabbcee7e",
    ".e667ecbcbce766e",
    ".e67eeedddeee66e",
    ".e7eff1ebe1ffe6e",
    ".ee1ffebebeff1ee",
    ".ee1febbebbef1ee",
    ".e6eebbefebbee6e",
    ".e6ebbe111ebbe6e",
    ".e77ee1fff1ee77e",
    "..ee11fffff11ee.",
    "...e1fffffff1e..",
    "..e11fffffff11e.",
    "...ee11fff11ee..",
    ".....eeeeeee....",
  },
  { /* from the side, looking left, her eye shut */
    "......eeeee.....",
    "....ee66666ee...",
    "...e666677666e..",
    "..e66667666767e.",
    "..e66676667667e.",
    "..ebbb76676667e.",
    "..ebab76676767e.",
    "..eaab7ee76767e.",
    "..eeebbbbe6767e.",
    "..eaabbbe76767e.",
    "..eaabce676767e.",
    "..ecbbe6676677e.",
    "...eeb76676677e.",
    "..ebbe76676767e.",
    ".ebbaee6676767e.",
    ".ebbbe1e676677e.",
    "..eee1ffe67677e.",
    "...e1fffe6677e..",
    "...e1ffffe77e...",
    "..e1ffffff1e....",
    "..e1fffffff1e...",
    ".e11ffffff11e...",
    "..ee11fff11ee...",
    "....eeeeeee.....",
  },
  { /* from the side, her eye open */
    "......eeeee.....",
    "....ee66666ee...",
    "...e666677666e..",
    "..e66667666767e.",
    "..e66676667667e.",
    "..ebbb76676667e.",
    "..ebab76676767e.",
    "..eeab7ee76767e.",
    "..eaebbbbe6767e.",
    "..eaabbbe76767e.",
    "..eaabce676767e.",
    "..ecbbe6676677e.",
    "...eeb76676677e.",
    "..ebbe76676767e.",
    ".ebbaee6676767e.",
    ".ebbbe1e676677e.",
    "..eee1ffe67677e.",
    "...e1fffe6677e..",
    "...e1ffffe77e...",
    "..e1ffffff1e....",
    "..e1fffffff1e...",
    ".e11ffffff11e...",
    "..ee11fff11ee...",
    "....eeeeeee.....",
  },
  { /* from the back */
    "......eeeee.....",
    "....ee66666ee...",
    "...e6666666666e.",
    "..e66666666666e.",
    "..e66676667666e.",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7666766676667e",
    ".e7766766676677e",
    ".ee776766676677e",
    ".e1e76766676e1ee",
    ".e1fe7766677ef1e",
    ".e1fe7766677ef1e",
    "..e1fe76667ef1e.",
    "...e1fe777ef1e..",
    "..e1fffeeefff1e.",
    "...e1fffffff1e..",
    "..e11fffffff11e.",
    "...ee11fff11ee..",
    ".....eeeeeee....",
  },
};
static void pose_tiles(uint16_t attr, int pose, int piece_y)   /* piece_y: -16 the upper piece, 0 the lower */
{
  int tile = attr & 0xFF, name = (attr >> 8) & 1;
  uint32_t base = name ? PPU_objTileAdr2(g_ppu) : PPU_objTileAdr1(g_ppu);
  for (int ty = 0; ty < 2; ty++)
    for (int tx = 0; tx < 2; tx++) {
      int t = ((tile + 16 * ty) & 0xF0) | ((tile + tx) & 0x0F);
      uint32_t a = (base + (uint32_t)t * 16) & 0x7FFF;
      for (int y = 0; y < 8; y++) {
        int row = piece_y + 8 * ty + y - POSE_TOP;
        uint8_t p[4] = { 0 };
        for (int x = 0; x < 8; x++) {
          char ch = row >= 0 && row < 24 ? kPose[pose][row][8 * tx + x] : '.';
          int c = ch == '.' ? 0 : ch <= '9' ? ch - '0' : ch - 'a' + 10;
          for (int b = 0; b < 4; b++) if (c >> b & 1) p[b] |= (uint8_t)(0x80 >> x);
        }
        g_ppu->vram[(a + y) & 0x7FFF] = (uint16_t)(p[0] | p[1] << 8);
        g_ppu->vram[(a + 8 + y) & 0x7FFF] = (uint16_t)(p[2] | p[3] << 8);
      }
    }
}
/* her slot's two pieces (in her palette, around the slot) drawn in a pose */
static void draw_pose(uint32_t slot, int palette, int pose, bool right)
{
  if (!g_ppu || !g_ram[slot]) return;
  int sprite = slot16(slot, SLOT_SPRITE);
  if (sprite != GODDESS_SPRITE && sprite != GODDESS_SPRITE + 1) return;
  int sx = slot16(slot, SLOT_X) - hm_rd16(g_ram, HM_CAM_X), sy = slot16(slot, SLOT_Y) - hm_rd16(g_ram, HM_CAM_Y);
  int found[2], n = 0;
  for (int i = 0; i < 128 && n < 2; i++) {
    uint16_t attr = g_ppu->oam[2 * i + 1];
    int x = PpuOamX(g_ppu, i), y = PpuOamY(g_ppu, i);
    if (((attr >> 9) & 7) != palette) continue;
    if (abs(x - (sx - 8)) > 2 || y < sy - 40 || y > sy + 8) continue;
    found[n++] = i;
  }
  if (n != 2) return;
  int y0 = PpuOamY(g_ppu, found[0]), y1 = PpuOamY(g_ppu, found[1]);
  int upper = y0 <= y1 ? found[0] : found[1], lower = y0 <= y1 ? found[1] : found[0];
  pose_tiles(g_ppu->oam[2 * upper + 1], pose, -16);
  pose_tiles(g_ppu->oam[2 * lower + 1], pose, 0);
  for (int k = 0; k < 2; k++) {
    int i = k ? lower : upper;
    g_ppu->oam[2 * i + 1] = (uint16_t)((g_ppu->oam[2 * i + 1] & ~0x4000) | (right ? 0x4000 : 0));
  }
}
static int s_pose = POSE_FRONT;
static bool s_pose_right;
static void wedding_pose(void)                 /* the bride's: turned to the groom (on her left) as the scene turns her */
{
  if (s_wedding != WEDDING_ON) return;
  uint32_t bride = 0xB586u + 64u * SLOT_BRIDE;
  draw_pose(bride, 0, slot16(bride, SLOT_SPRITE) == GODDESS_SPRITE + 1 ? POSE_SIDE : POSE_FRONT, false);
}
/* every frame; true while the wedding is being started or played */
static bool wedding(uint8_t *ram)
{
  int map = ram[HM_MAP_ID];
  if (s_wedding == NO_WEDDING) {
    if (!(g_hm_goddess_flags & GODDESS_ENGAGED) || (g_hm_goddess_flags & GODDESS_MARRIED)) return false;
    if (today() < g_hm_goddess_day + 7 || map > 3 || !player_free()) return false;
    if (ram[HM_HOUR] < 6 || ram[HM_HOUR] >= 18 || (hm_rd16(ram, HM_TIME_RUNNING) & 0x0002)) return false;   /* not as the day ends */
    if (hm_rd16(ram, HM_FLAGS_66) & 0x001F) return false;   /* married to a girl since: no wedding */
    /* as the girls' yes does it: her bit, then Event_TransitionToMap $2D */
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) | LENT_WIFE));
    ram[HM_TRANSITION_MAP] = WEDDING_MAP;
    hm_wr16(ram, HM_WEATHER_FLAGS, (uint16_t)(hm_rd16(ram, HM_WEATHER_FLAGS) | 0x4000));
    s_wedding = WEDDING_ASKED;
    s_wedding_frames = 0;
    g_hm_slot_picture = wedding_picture;
    return true;
  }
  s_wedding_frames++;
  bool town = map >= 4 && map <= 7;
  if (town) wedding_colours();
  if (s_wedding == WEDDING_ASKED) {
    /* the scene is on once the bride's slot runs its script (group $1E) */
    uint32_t bride = 0xB586u + 64u * SLOT_BRIDE;
    uint32_t script = script_of(bride);
    if (town && ram[bride] && script >= GROUP_1E_FROM && script < GROUP_1E_TO) {
      hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));   /* given back */
      g_hm_goddess_flags = (uint8_t)((g_hm_goddess_flags & ~GODDESS_ENGAGED) | GODDESS_MARRIED);
      s_wedding = WEDDING_ON;
    } else if (s_wedding_frames > 600) {               /* it never came: give the bit back, try again later */
      hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));
      s_wedding = NO_WEDDING;
      g_hm_slot_picture = NULL;
      return false;
    }
  }
  if (s_wedding == WEDDING_ON) {
    static unsigned home_frames;
    if (town) { home_frames = 0; return true; }
    bool dark = !g_ppu || PPU_forcedBlank(g_ppu) || PPU_brightness(g_ppu) < 15;
    if (!player_free() || dark) home_frames = 0;
    if (++home_frames < 30) return true;               /* the screen lit and the player free a moment first */
    /* the scene is over (the next morning at home) */
    s_wedding = NO_WEDDING;
    g_hm_slot_picture = NULL;
    say("I'm yours now, for as long as the spring returns.");
  }
  return true;
}

/* ── The Golden Feather ─────────────────────────────────────────────────
 * Sold by the woman who sells the Blue Feather: on Sundays in town, until
 * 17:00 (event slot 6, script $B3:BAC5, started by the town's Sunday
 * script, group $03, once the house is built up and a girl has 250
 * hearts, while the Blue Feather is not bought, $7F1F6C bit 6). Once the
 * Goddess has her ten hearts, the woman is there on Sundays all the same
 * (put in her slot here if the town's script did not), and her offer
 * (text $1C3, the Blue Feather for 1,000 G, yes / no) becomes a choice in
 * the game's text box: the Blue Feather (her own sale goes on: answer 0),
 * the Golden Feather for 5,000 G (paid here; then answer 1, her "no" text
 * $1C5 kept closed), or no (answer 1, her "no"). (Her answer 0 goes on to
 * the money check, $2FF when it is short, and her sale.)
 *
 * The Golden Feather is the feather tool ($18) in its shed place
 * ($7F1F02 bit 7), golden (GODDESS_GOLDEN_FEATHER, kept in the diary): in
 * the pause menu it is named so and drawn gold, and when it is shown, the
 * piece the player holds up (tiles $80-$91, the tool's, in the player's
 * palette 4) takes a copy of palette 4 with the feather's two blues made
 * gold (OBJ palette 3, in the picture chip, for those frames only). The
 * pieces are known by their picture: the feather's four tiles in the ROM
 * (file 0x64800, 0x64820, 0x64A00, 0x64A20), compared with each piece's
 * tile in the picture chip's memory. The girls take it as the Blue
 * Feather it is underneath. */
enum {
  FEATHER_TOOL = 0x18,
  SELLER_SLOT = 6, SELLER_SCRIPT = 0xB3BAC5,
  SELLER_OFFER = 0x1C3, SELLER_NO = 0x1C5,
  SELLER_UNTIL = 17,
  BLUE_BOUGHT = 0x0040,                       /* $7F1F6C */
  GOLDEN_PRICE = 500,                         /* in tens of G: 5,000 G */
  FEATHER_PLACE = 2, FEATHER_BIT = 0x80,      /* $7F1F00 + 2, its shed place */
  GOLD_PALETTE = 3,
};
static enum { NO_SHOP, SHOP_ASKED, SHOP_OPEN } s_shop;
static bool s_keep_no_text;                  /* her "no" after a golden sale: not said */
static int s_shop_sel;
static TextboxPrinter s_shop_printer;
static const char *const kShopLines[2] = { "A feather for your love?", "Blue 1000G, golden 5000G." };
static const char *const kShopOpts[3] = { "Blue", "Golden", "No" };
static const char *s_shop_lines[2];          /* as shown (textbox_lines) */
static char s_shop_room[2][TEXTBOX_BYTES];

bool goddess_golden_feather(void) { return g_cfg.goddess && (g_hm_goddess_flags & GODDESS_GOLDEN_FEATHER); }
static bool blue_bought(void) { return hm_rd16(g_ram, HM_FLAGS_6C) & BLUE_BOUGHT; }
static bool offers_gold(void)
{
  return g_cfg.goddess && g_hm_goddess_hearts >= 1000 && !(g_hm_goddess_flags & GODDESS_GOLDEN_FEATHER);
}

static bool shop_text(uint8_t *ram, uint16_t text)
{
  if (text == SELLER_NO && s_keep_no_text) { s_keep_no_text = false; return true; }
  if (text != SELLER_OFFER || !offers_gold()) return false;
  ram[HM_ANSWER] = 1;                                /* "no", unless chosen otherwise */
  s_shop = SHOP_ASKED;
  return true;
}

static void sell_golden(void)
{
  uint32_t money = hm_rd24(g_ram, HM_MONEY);
  if (money < GOLDEN_PRICE) { say("Oh, dear. You don't have enough money for it."); return; }
  money -= GOLDEN_PRICE;
  g_ram[HM_MONEY] = (uint8_t)money; g_ram[HM_MONEY + 1] = (uint8_t)(money >> 8); g_ram[HM_MONEY + 2] = (uint8_t)(money >> 16);
  g_hm_goddess_flags |= GODDESS_GOLDEN_FEATHER;
  /* the feather tool in the shed, unless it is already in hand or in the backpack */
  if (g_ram[HM_TOOL_SELECTED] != FEATHER_TOOL && g_ram[HM_TOOL_BACKPACK] != FEATHER_TOOL)
    g_ram[HM_SHED_ITEMS + FEATHER_PLACE] |= FEATHER_BIT;
  s_keep_no_text = true;
  say("Here you are. A Golden Feather, it shines like spring water. It's in your tool shed.");
}

/* her choice, drawn as the wife's offer is: two lines, the choices on the third */
static int shop_opt_x(int i) { return textbox_choice_x(kShopOpts, i); }
static bool shop_opt_ok(int i) { return i != 0 || !blue_bought(); }
static int shop_letters(void)
{
  int n = textbox_letters(s_shop_lines[0]) + textbox_letters(s_shop_lines[1]);
  for (int i = 0; i < 3; i++) if (shop_opt_ok(i)) n += textbox_letters(textbox_words(kShopOpts[i]));
  return n;
}
static void shop_open(void)
{
  textbox_lines(kShopLines, 2, s_shop_lines, s_shop_room);
  s_shop = SHOP_OPEN;
  s_shop_sel = 1;                                    /* the golden one */
  s_shop_printer.shown = s_shop_printer.tick = 0;
}
static bool shop_update(const UiInput *in)
{
  if (!textbox_print(&s_shop_printer, shop_letters(), in)) return false;
  if (in->pressed & (B_LEFT | B_UP)) do s_shop_sel = (s_shop_sel + 2) % 3; while (!shop_opt_ok(s_shop_sel));
  if (in->pressed & (B_RIGHT | B_DOWN)) do s_shop_sel = (s_shop_sel + 1) % 3; while (!shop_opt_ok(s_shop_sel));
  if (in->back || in->rclick) s_shop_sel = 2;
  else if (!(in->accept || in->click)) return false;
  s_shop = NO_SHOP;
  if (s_shop_sel == 0) g_ram[HM_ANSWER] = 0;         /* her own sale of the Blue Feather goes on */
  else if (s_shop_sel == 1) sell_golden();           /* answer 1: her "no" path, kept quiet */
  return true;
}
static void shop_draw(uint32_t *dst, int w)
{
  ui_target(dst, w, 224);
  int ox = (w - 256) / 2;
  textbox_frame(ox);
  int left = s_shop_printer.shown;
  for (int i = 0; i < 2; i++) textbox_line(ox, i, s_shop_lines[i], &left);
  for (int i = 0; i < 3; i++) {
    if (!shop_opt_ok(i)) continue;
    textbox_text(ox + shop_opt_x(i), 191, textbox_words(kShopOpts[i]), &left);
    if (i == s_shop_sel && s_shop_printer.shown >= shop_letters()) {   /* the arrow, once all is printed */
      int ax = ox + shop_opt_x(i) - 7, ay = 191 + 6;
      for (int k = 0; k < 4; k++) ui_vline(ax + k, ay + k, 7 - 2 * k, UI_RGB(0xFFFFFF));
    }
  }
}

/* Sundays in town: she is there for the Goddess too */
static void seller_sunday(void)
{
  /* once a visit: half a second after the town comes in (a transition,
   * $0196 bit $4000, starts each visit), so its own Sunday script has
   * placed everyone first */
  static int since = -1;
  int map = g_ram[HM_MAP_ID];
  if (map < 4 || map > 7 || (hm_rd16(g_ram, HM_WEATHER_FLAGS) & 0x4000)) { since = 0; return; }
  if (since < 0 || ++since < 30) return;
  since = -1;
  if (!offers_gold() || g_ram[HM_WEEKDAY] != 0 || g_ram[HM_HOUR] >= SELLER_UNTIL) return;
  uint32_t at = 0xB586u + 64u * SELLER_SLOT;
  if (g_ram[at]) return;                             /* there already (or the slot is taken) */
  memset(&g_ram[at], 0, 0x40);
  g_ram[at + SLOT_IN_USE] = 1;
  g_ram[at + SLOT_FRAMES] = 1;
  set_script(at, SELLER_SCRIPT);
  g_ram[at + SLOT_NUMBER] = SELLER_SLOT;
}

/* the feather held up, golden: the tool's piece in a golden copy of the
 * player's palette, in the picture chip, while it is shown */
static void golden_shown(void)
{
  static bool was;
  bool now = g_ppu && goddess_golden_feather() && g_ram[HM_TOOL_SELECTED] == FEATHER_TOOL &&
             hm_rd16(g_ram, HM_PLAYER_ACTION) == 0x0A;        /* using the tool in hand */
  if (!g_ppu) return;
  uint16_t *cg = &g_ppu->cgram[128 + GOLD_PALETTE * 16];
  if (!now) {
    if (was)                                         /* palette 3 back as the game has it */
      for (int i = 0; i < 16; i++)
        cg[i] = (uint16_t)(g_ram[HM_CGRAM_SHADOW + 256 + GOLD_PALETTE * 32 + 2 * i] | g_ram[HM_CGRAM_SHADOW + 256 + GOLD_PALETTE * 32 + 2 * i + 1] << 8);
    was = false;
    return;
  }
  was = true;
  const uint16_t *p4 = &g_ppu->cgram[128 + 4 * 16];
  for (int i = 0; i < 16; i++) cg[i] = p4[i];
  cg[6] = 0x237F;                                    /* the light blue: gold (248, 216, 64) */
  cg[7] = 0x0E38;                                    /* the dark blue: dark gold (192, 136, 24) */
  static const uint32_t feather[4] = { 0x64800, 0x64820, 0x64A00, 0x64A20 };   /* its tiles, in the ROM */
  /* only the player's: the first such piece near him on screen (the
   * player is drawn first; the one on the seller's stall, the Blue
   * Feather for sale, comes after) */
  int sx = hm_rd16(g_ram, HM_PLAYER_X) - hm_rd16(g_ram, HM_CAM_X), sy = hm_rd16(g_ram, HM_PLAYER_Y) - hm_rd16(g_ram, HM_CAM_Y);
  for (int i = 0; i < 128; i++) {
    uint16_t w = g_ppu->oam[2 * i + 1];
    int tile = (w & 0xFF) | (w >> 8 & 1) << 8, pal = (w >> 9) & 7;
    if (pal != 4) continue;
    int ox = PpuOamX(g_ppu, i), oy = PpuOamY(g_ppu, i);
    if (abs(ox - sx) > 32 || abs(oy - sy) > 32) continue;
    uint32_t at = (tile < 256 ? PPU_objTileAdr1(g_ppu) : PPU_objTileAdr2(g_ppu)) + (uint32_t)(tile & 0xFF) * 16;
    const uint16_t *vram = &g_ppu->vram[at & 0x7FFF];
    bool is_feather = false;
    for (int k = 0; k < 4 && !is_feather; k++) {
      const uint8_t *t = &g_rom[hm_rom_file(feather[k])];
      is_feather = true;
      for (int j = 0; j < 16 && is_feather; j++) is_feather = vram[j] == (uint16_t)(t[2 * j] | t[2 * j + 1] << 8);
    }
    if (is_feather) { g_ppu->oam[2 * i + 1] = (uint16_t)((w & ~0x0E00) | GOLD_PALETTE << 9); break; }
  }
}

/* ── Married life ─────────────────────────────────────────────────────── */
#define HER_SLOT      0x0BA46u     /* event slot $13: $7E:B586 + $40 x $13 (fields: SLOT_*) */
#define SPARKLE_SLOT  0x0BB86u     /* event slot $18 ($14 and $15 are the children's) */
enum {
  IDLE_SCRIPT = 0xB38DED,          /* $B3:8DED: WaitFrames 1, JumpToInstruction $8DED */
  SPARKLE_SPRITE = 0x317,
  HER_PALETTE = 3,                 /* OBJ palette 3: hers while she is on the map */
  GLIDE_SUBPIXELS = 16,            /* positions are kept in 1/16 pixels */
  GLIDE_SPEED = 6,                 /* 6/16 of a pixel a frame: slow */
  REST_FRAMES = 300,               /* 5 seconds at each place, more or less */
  BOB_PERIOD = 96,                 /* up and down every 1.6 s */
  NEAR_PLAYER = 40,                /* closer than this, she keeps still */
  HOBBY_FROM = 11, HOBBY_TO = 15,  /* her midday blessing of the field */
  OUT_FROM = 9,                    /* at home in the morning, as the wives; out at 9:00 */
  AWAY_FROM = 18,                  /* and home again from 18:00 (all day when it rains or snows) */
};

/* ── Children ─────────────────────────────────────────────────────────
 * The game's own way. Each night WifePregnancyAndChildren (src/people.c)
 * counts the days married and, with the wife's love at 450 (650 for the
 * second), 20 days married and the house's second extension, a child is on
 * the way; 60 days later it is born. The routine finds the wife by her bit
 * in $7F1F66 and her love among the girls'; for that routine only, Maria's
 * bit and love are lent to the Goddess, and given back as soon as it is
 * done.
 *
 * The birth's days ($7F1F6E bit $10, group $1F in the house) show the wife
 * in bed, in OBJ palette 3, the wife's; her lines there are the same for
 * every wife. Without a girl's bit the game leaves her family out and keeps
 * the colours it has: the hair (colours 8-10) is made the Goddess's green. */
enum {
  MOST_LOVE = 999,                     /* the girls' love goes no higher */
  BIRTH_DAYS = 0x0010,                 /* $7F1F6E: the wife in bed (group $1F) */
  BORN_AT = 60,                        /* days from the child's start ($7F1F37 / $7F1F39) */
  BED_HAIR = 8,                        /* the wife in bed: her hair, colours 8-10 */
};
static bool s_lent_for_night;
static uint16_t s_marias_love;

static bool goddess_wife(uint8_t *ram)
{
  return (g_hm_goddess_flags & GODDESS_MARRIED) && !(hm_rd16(ram, HM_FLAGS_66) & 0x1F);
}
static void night_wife(uint8_t *ram, bool done)
{
  if (!done) {
    s_lent_for_night = goddess_wife(ram);
    if (!s_lent_for_night) return;
    s_marias_love = hm_rd16(ram, HM_HEARTS_BASE);
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) | LENT_WIFE));
    hm_wr16(ram, HM_HEARTS_BASE, g_hm_goddess_hearts < MOST_LOVE ? g_hm_goddess_hearts : MOST_LOVE);
  } else if (s_lent_for_night) {
    s_lent_for_night = false;
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));
    hm_wr16(ram, HM_HEARTS_BASE, s_marias_love);
  }
}
/* The ending (summer 30 of the third year, from the morning: StartEnding,
 * src/animals.c, event group $2E) walks the wife and her family through
 * the farm and the town by the wife's bit. For the Goddess, Eve's bit is
 * lent for the whole last day (the ending ends the game), once the night
 * is over: the night writes the diary, and in a diary the bit would be
 * Eve's own, the wife when it is opened again. Wherever the ending's
 * scenes show the wife (her pictures $2E2-$2EF: front, back, side, two
 * each, then her gestures as the front, her chores as the side, her back;
 * and her turned poses $233, $258-$259) they show the Goddess: her own
 * picture ($315, through g_hm_slot_picture), drawn in the pose the wife's
 * picture had (ending_pose, as the married poses: front, side as she
 * faces, back), in her colours. */
static bool s_lent_for_ending;
static bool last_day(uint8_t *ram)
{
  return ram[HM_YEAR] == 2 && ram[HM_SEASON] == 1 && ram[HM_DAY] == 30;
}
static bool ending_day(uint8_t *ram) { return last_day(ram) && !g_hm_no_ending; }   /* (the endless game: past it, a day like any other) */
static void ending_picture(uint8_t *ram, uint32_t at);
enum { SLOTS = 0x20, WIFE_TURNED = 0x233, WIFE_TURNED_2 = 0x258,
       ENDING_WIFE = 0x0010 };                 /* Eve's bit: her walk ends in the mountain's woods */
static int8_t s_end_pose[SLOTS];          /* per slot: the pose of the wife's picture it shows, -1 none */
static bool s_end_right[SLOTS];
static bool s_end_elf[SLOTS];             /* per slot: one of her family (an elf) */
static void ending_begins(void)
{
  s_lent_for_ending = true;
  memset(s_end_pose, -1, sizeof s_end_pose);
  memset(s_end_elf, 0, sizeof s_end_elf);
  g_hm_slot_picture = ending_picture;
}
/* Eve's bit in the RAM is the one lent: the last day's, with the Goddess for a wife (any other day, it is Eve's own) */
static bool lent_there(uint8_t *ram)
{
  return last_day(ram) && (g_hm_goddess_flags & GODDESS_MARRIED) && (hm_rd16(ram, HM_FLAGS_66) & 0x1F) == ENDING_WIFE;
}
static void lend_for_ending(uint8_t *ram)
{
  if (!s_lent_for_ending && lent_there(ram)) ending_begins();   /* a diary that night's by a version before 1.7.2 */
  if (s_lent_for_ending && !ending_day(ram)) {       /* the game goes on: given back, or Eve would be the wife too */
    s_lent_for_ending = false;
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~ENDING_WIFE));
    if (g_hm_slot_picture == ending_picture) g_hm_slot_picture = NULL;
  }
  if (s_lent_for_ending || !ending_day(ram) || !goddess_wife(ram) || (ram[HM_TIME_RUNNING] & 2)) return;   /* (& 2: the night, the diary not written yet) */
  hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) | ENDING_WIFE));
  ending_begins();
}
/* (g_hm_map_events) the ending starts as the house comes in, the night over */
static void map_events(uint8_t *ram, bool done)
{
  if (!done && hm_diary_loaded(ram)) lend_for_ending(ram);
}
/* A state was loaded, or the endless game went back to the evening before the
 * ending: the RAM is that moment's, and tells whether Eve's bit is lent. */
void goddess_state_loaded(void)
{
  bool lent = g_cfg.goddess && lent_there(g_ram);
  if (lent && !s_lent_for_ending) ending_begins();
  s_lent_for_ending = lent;
}
/* (g_hm_auto_text) her last words, by her love: the game asks the girl whose
 * bit is lent */
static uint16_t ending_words(uint8_t *ram, uint16_t text)
{
  (void)ram;
  return s_lent_for_ending ? wife_last_words(text, g_hm_goddess_hearts) : text;
}
/* Her family in the ending is the Harvest Sprites: where Maria's people
 * come (her parents at the house in the morning, $2DB-$2DE and $2E0-$2E1;
 * and with two more, $293-$295 and $2C5-$2C9, waiting at their house in
 * the town) the elves are, as at the wedding: front, back or side as they
 * move (side flipped going right), standing still face front with a hop
 * now and then; in her colours (OBJ palette 3: the elves' palette 5 XOR
 * 6), which are theirs too. */
static bool marias_people(int sprite)
{
  return (sprite >= 0x293 && sprite <= 0x295) || (sprite >= 0x2C5 && sprite <= 0x2C9) ||
         (sprite >= 0x2DB && sprite <= 0x2DE) || (sprite >= 0x2E0 && sprite <= 0x2E1) ||
         (sprite >= 0x27C && sprite <= 0x281) || (sprite >= 0x25C && sprite <= 0x25F);   /* (the woods': the old man, the carpenter) */
}
static int s_elf_x[SLOTS], s_elf_y[SLOTS];
static unsigned s_end_frames;
static void ending_elf(uint32_t at, unsigned n)
{
  int x = slot16(at, SLOT_X), y = slot16(at, SLOT_Y), dx = x - s_elf_x[n], dy = y - s_elf_y[n];
  bool fresh = !s_end_elf[n];
  s_end_elf[n] = true; s_elf_x[n] = x; s_elf_y[n] = y;
  bool moving = !fresh && (dx || dy) && abs(dx) < 8 && abs(dy) < 8;
  bool step = moving ? (s_end_frames / 8u) % 2u : ((s_end_frames + n * 13u) / 20u) % 4u == 0;
  if (moving && abs(dx) >= abs(dy)) dress(at, ELF_SIDE + step, dx > 0, 6);
  else if (moving && dy < 0) dress(at, ELF_BACK + step, false, 6);
  else dress(at, ELF_FRONT + step, false, 6);
}
static void ending_picture(uint8_t *ram, uint32_t at)
{
  if (!s_lent_for_ending) return;
  unsigned n = (at - 0xB586u) / 64u;
  if (n >= SLOTS) return;
  int sprite = slot16(at, SLOT_SPRITE), pose;
  if (marias_people(sprite) || (s_end_elf[n] && sprite >= ELF_FRONT && sprite <= ELF_SIDE + 1)) { ending_elf(at, n); return; }
  s_end_elf[n] = false;
  if (sprite == WIFE_TURNED || sprite == WIFE_TURNED_2 || sprite == WIFE_TURNED_2 + 1) pose = POSE_SIDE;
  else if (sprite >= 0x2E2 && sprite <= 0x2EF) {
    int k = sprite - 0x2E2;
    pose = k < 2 || (k >= 6 && k < 10) ? POSE_FRONT : k < 4 || k >= 14 ? POSE_BACK : POSE_SIDE;
  } else {
    if (sprite != GODDESS_SPRITE) s_end_pose[n] = -1;   /* someone else's now */
    return;
  }
  s_end_pose[n] = (int8_t)pose;
  s_end_right[n] = ram[at + SLOT_ANIMATION] & 0x40;      /* the side picture, flipped: facing right */
  ram[at + SLOT_SPRITE] = (uint8_t)GODDESS_SPRITE; ram[at + SLOT_SPRITE + 1] = (uint8_t)(GODDESS_SPRITE >> 8);
  ram[at + SLOT_FLAGS] |= 0x04;                          /* the picture changed */
}
static void ending_elves(void);
/* every frame of the last day: her pieces drawn in their poses */
static void ending_pose(void)
{
  ending_elves();
  if (!s_lent_for_ending) return;
  s_end_frames++;
  for (unsigned n = 0; n < SLOTS; n++) {
    uint32_t at = 0xB586u + 64u * n;
    if (s_end_pose[n] < 0 || !g_ram[at] || slot16(at, SLOT_SPRITE) != GODDESS_SPRITE) continue;
    for (int pal = 0; pal < 8; pal += HER_PALETTE)   /* her picture's own palette 0, or the wife's 3 */
      draw_pose(at, pal, s_end_pose[n], s_end_pose[n] == POSE_SIDE && s_end_right[n]);
  }
}
static bool expecting(uint8_t *ram)
{
  uint16_t kids = hm_rd16(ram, HM_FLAGS_6E);
  return ((kids & 0x0004) && hm_rd16(ram, HM_KID1_AGE) < BORN_AT) ||
         ((kids & 0x0008) && hm_rd16(ram, HM_KID2_AGE) < BORN_AT);
}
static bool a_mother(uint8_t *ram)
{
  return (hm_rd16(ram, HM_FLAGS_6E) & 0x0004) && hm_rd16(ram, HM_KID1_AGE) >= BORN_AT;
}
static bool in_childbed(uint8_t *ram)
{
  return goddess_wife(ram) && (hm_rd16(ram, HM_FLAGS_6E) & BIRTH_DAYS);
}
/* her hair on the wife in bed: the Goddess's greens (her colours 6, 7, 5,
 * light to dark) in the wife's palette, in the buffers and the chip */
static void childbed_colours(void)
{
  static const uint32_t to[3] = { 0x10D00, 0x10B00, HM_CGRAM_SHADOW };
  static const int hers[3] = { 6, 7, 5 };
  for (int c = 0; c < 3; c++) {
    uint16_t colour = (uint16_t)hm_bus_rd16(g_ram, HM_ROM(GODDESS_PALETTE) + 2u * (uint32_t)hers[c]);
    int at = 256 + HER_PALETTE * 32 + 2 * (BED_HAIR + c);
    for (int k = 0; k < 3; k++) { g_ram[to[k] + at] = (uint8_t)colour; g_ram[to[k] + at + 1] = (uint8_t)(colour >> 8); }
    if (g_ppu) g_ppu->cgram[128 + HER_PALETTE * 16 + BED_HAIR + c] = colour;
  }
}

static bool slot_runs_idle(uint32_t at)
{
  uint32_t pc = script_of(at);                       /* somewhere in its two commands (6 bytes) */
  return g_ram[at] && pc >= IDLE_SCRIPT && pc < IDLE_SCRIPT + 6;
}
/* the slot as one of hers: a picture standing still, its object made by the
 * game on its next frame (flag $02) */
static void put(uint32_t at, int number, int sprite, int palette_xor, int x, int y)
{
  memset(&g_ram[at], 0, 0x40);
  g_ram[at + SLOT_IN_USE] = 1;
  g_ram[at + SLOT_FLAGS] = 0x03;                    /* a picture; make its game object */
  g_ram[at + SLOT_FRAMES] = 1;
  g_ram[at + SLOT_SPRITE] = (uint8_t)sprite; g_ram[at + SLOT_SPRITE + 1] = (uint8_t)(sprite >> 8);
  g_ram[at + SLOT_LAST_SPRITE] = g_ram[at + SLOT_SPRITE]; g_ram[at + SLOT_LAST_SPRITE + 1] = g_ram[at + SLOT_SPRITE + 1];
  g_ram[at + SLOT_ANIMATION] = (uint8_t)(palette_xor << 1);
  g_ram[at + SLOT_X] = (uint8_t)x; g_ram[at + SLOT_X + 1] = (uint8_t)(x >> 8);
  g_ram[at + SLOT_Y] = (uint8_t)y; g_ram[at + SLOT_Y + 1] = (uint8_t)(y >> 8);
  memcpy(&g_ram[at + SLOT_HOME_X], &g_ram[at + SLOT_X], 4);
  set_script(at, IDLE_SCRIPT);
  g_ram[at + SLOT_NUMBER] = (uint8_t)number;
}
/* gone: the game drops its object (flag $40), and the slot is freed once
 * it has (UpdateSlotSprite writes the last sprite, +18, when it runs the
 * slot: it is marked $FFFF meanwhile). Freed before that, the object would
 * stay on the map with nobody to drop it (frames the game runs no slots:
 * a text box, a menu, the day's end). suitors.c frees its own (the same
 * idle script) the same way, so neither frees the other's too soon. */
enum { DROPPING = 0xFFFF };
static void take_away(uint32_t at)
{
  if (!slot_runs_idle(at)) return;
  if (g_ram[at + SLOT_FLAGS] & 0x40) {
    if (slot16(at, SLOT_LAST_SPRITE) != DROPPING) g_ram[at + SLOT_IN_USE] = 0;
    return;
  }
  g_ram[at + SLOT_FLAGS] |= 0x40;
  g_ram[at + SLOT_LAST_SPRITE] = g_ram[at + SLOT_LAST_SPRITE + 1] = 0xFF;
}
/* wanted again while being taken away: kept (not dropped yet), or freed to
 * be put anew (dropped) */
static void keep(uint32_t at)
{
  if (!slot_runs_idle(at) || !(g_ram[at + SLOT_FLAGS] & 0x40)) return;
  if (slot16(at, SLOT_LAST_SPRITE) != DROPPING) { g_ram[at + SLOT_IN_USE] = 0; return; }
  g_ram[at + SLOT_FLAGS] &= (uint8_t)~0x40;
  memcpy(&g_ram[at + SLOT_LAST_SPRITE], &g_ram[at + SLOT_SPRITE], 2);
}
/* three more elves waiting at the fire in the woods (slots $19-$1B, still
 * pictures, as the Imp's) */
static const int kFireElves[][2] = { { 668, 520 }, { 572, 464 }, { 640, 536 } };
static bool in_the_woods(void) { int m = g_ram[HM_MAP_ID]; return m >= 0x10 && m <= 0x13; }
static void ending_elves(void)
{
  for (int i = 0; i < (int)(sizeof kFireElves / sizeof kFireElves[0]); i++) {
    uint32_t at = 0xB586u + 64u * (0x19u + (unsigned)i);
    if (!s_lent_for_ending || !in_the_woods()) { take_away(at); continue; }
    if (!slot_runs_idle(at)) {
      if (g_ram[at]) continue;                       /* the slot is the game's now */
      put(at, 0x19 + i, ELF_FRONT, 6, kFireElves[i][0], kFireElves[i][1]);
    }
    bool step = ((s_end_frames + (unsigned)i * 29u) / 20u) % 4u == 0;
    dress(at, ELF_FRONT + step, false, 6);
  }
}
/* her colours in OBJ palette 3: in the colours the game shows ($7F:0D00,
 * copied to the picture chip's every frame, src/palette.c), the night's
 * it prepares ($7F:0B00) and the copy itself */
static void colours_in(int palette, uint32_t from)
{
  static const uint32_t to[3] = { 0x10D00, 0x10B00, HM_CGRAM_SHADOW };
  from = HM_ROM(from);                               /* a USA address: in another version, where it has them */
  for (int k = 0; k < 3; k++)
    for (int i = 0; i < 32; i++)
      g_ram[to[k] + 256 + palette * 32 + i] = hm_bus_rd8(g_ram, from + (uint32_t)i);
  /* and the chip's own: the game sends its copy only when it changes it */
  if (g_ppu)
    for (int i = 0; i < 16; i++)
      g_ppu->cgram[128 + palette * 16 + i] = (uint16_t)(g_ram[HM_CGRAM_SHADOW + 256 + palette * 32 + 2 * i] |
                                                       g_ram[HM_CGRAM_SHADOW + 256 + palette * 32 + 2 * i + 1] << 8);
}
static void her_colours(void) { colours_in(HER_PALETTE, GODDESS_PALETTE); }

/* where she floats (pixels in the map): out on the farm, between places
 * around the barn's door (tile 20, 21); at midday over the field, south
 * of the fence; at home in one place by the table, as a wife keeps to hers */
typedef struct { int x, y; } Spot;
static const Spot kFarmSpots[] = { { 20 * 16 + 8, 23 * 16 }, { 23 * 16, 25 * 16 }, { 18 * 16, 24 * 16 }, { 21 * 16, 26 * 16 } };
static const Spot kFieldSpots[] = { { 20 * 16, 34 * 16 }, { 24 * 16, 35 * 16 }, { 17 * 16, 36 * 16 } };
static const Spot kHouseSpots[] = { { 0x60, 0x62 } };
/* the doors she goes out and comes in by: the house's, inside, and the house's on the farm */
static const Spot kHouseDoor = { 0x78, 0xC0 }, kFarmDoor = { 0x148, 0x1C0 };
/* The house extended twice ($17) has its bedroom on the right, its wall to
 * the kitchen open only along the bottom. The wives keep to it (in bed from
 * 18:00; in the morning in the kitchen, by the table at (168, 120)): so does
 * she. Each time she is put at home there, she comes out of it: from beside
 * the bed, round the wall, to the wives' place by the table; and she goes
 * out round the chair to the door. */
enum { BIG_HOUSE = 0x17 };
static const Spot kBedroomWay[] = { { 296, 136 }, { 296, 184 }, { 200, 184 } };
static const Spot kBigHouseSpot = { 168, 120 }, kBigHouseOut = { 176, 184 };

/* where she is now: 1 the farm, 2 the house, 0 neither (as the day goes) */
static bool bad_weather(void)
{
  return hm_rd16(g_ram, HM_WEATHER_FLAGS) & (0x0002 | 0x0008);   /* rain, snow (as maptiles.c reads them) */
}
static int her_place(int map, int hour)
{
  bool house = map >= 0x15 && map <= 0x17, farm = map <= 3;
  bool out = !bad_weather() && hour >= OUT_FROM && hour < AWAY_FROM;
  if (farm && out) return 1;
  if (house && !out) return 2;
  return 0;
}

/* her lines: up to 3 pages of up to 3 lines, as they show in the box */
typedef const char *Page[TEXTBOX_LINES];
typedef struct { int pages; Page page[3]; } Line;
static const Line kFarmLines[] = {
  { 1, { { "The animals in the barn", "are doing well today." } } },
  { 2, { { "I like it out here,", "close to the ground." }, { "The seeds can hear me", "if I sing to them." } } },
  { 1, { { "Don't mind the sparkles.", "They follow me around." } } },
  { 1, { { "Go on with your work,", "dear. I'm happy just", "watching you." } } },
  { 2, { { "The spring water was", "sweet this morning." }, { "It's a good sign for", "the farm, you know." } } },
};
static const Line kHomeLines[] = {
  { 2, { { "Welcome home, dear!" }, { "I'm not used to walls...", "but I like these ones." } } },
  { 1, { { "It's warm in here.", "I like it." } } },
  { 1, { { "Tell me about your day,", "won't you?" } } },
  { 2, { { "Rest well tonight." }, { "The spring keeps watch", "over the farm while", "you sleep." } } },
};
/* with a child on the way, and once she is a mother */
static const Line kExpectingLines[] = {
  { 2, { { "I can feel the little one", "moving..." }, { "Even a goddess gets", "butterflies, dear." } } },
  { 1, { { "I'm fine. Really!", "Don't worry so much." } } },
  { 2, { { "The spring sings to the", "baby every night." }, { "I think it listens." } } },
};
static const Line kMotherLines[] = {
  { 1, { { "The little one smiled at", "the sparkles today!" } } },
  { 2, { { "Our child has your eyes." }, { "And my laugh, I think." } } },
  { 1, { { "Who knew a goddess could", "be this happy?" } } },
};
#define COUNT(a) (int)(sizeof (a) / sizeof (a)[0])
/* the town's days: her first line that day (season, day) */
enum { THANKSGIVING = 5 };
static const struct { int season, day; Line line; } kFestivals[] = {
  { 0, 1,  { 2, { { "Happy New Year, dear!" }, { "May the spring keep you", "well all year long." } } } },
  { 0, 23, { 2, { { "It's the Flower Festival!", "Go on, dear, have fun." }, { "I'll watch from here.", "The flowers tell me", "everything anyway." } } } },
  { 2, 12, { 2, { { "The Harvest Festival!", "The town gives thanks", "for the crops today." }, { "I'll bless ours while", "you're there." } } } },
  { 2, 20, { 2, { { "The egg hunt is today!" }, { "I won't tell you where", "they hid them...", "I know, though." } } } },
  { 3, 24, { 2, { { "It's the Star Night." }, { "Wherever you go tonight,", "look up. I'll be looking", "too." } } } },
  { 3, 10, { 2, { { "It's Thanksgiving today.", "Here you are, dear:", "a cake, made by me!" }, { "Thank you for working so", "hard for us every day." } } } },
};
static const Line kHandsFull = { 1, { { "It's Thanksgiving! I have", "something for you... once", "your hands are free." } } };
static int festival_today(void)
{
  for (int i = 0; i < COUNT(kFestivals); i++)
    if ((g_ram[HM_SEASON] & 3) == kFestivals[i].season && g_ram[HM_DAY] == kFestivals[i].day) return i;
  return -1;
}

static struct {
  int place;                       /* where she was put (her_place), 0 none */
  int map;                         /* the map of the last frame */
  bool leaving;                    /* off to the door, to go out or home */
  bool past;                       /* leaving the big house: round the chair already */
  int way;                         /* coming out of the bedroom: the next of kBedroomWay */
  bool hobby;                      /* blessing the field (midday, her farm days) */
  int x, y;                        /* where she floats, in 1/16 pixels */
  int spot, rest;                  /* the place she floats to; frames still resting */
  int day, talks;                  /* talks today, for the next line */
  int festival_day;                /* the day her festival line (and Thanksgiving's cake) was said */
  bool cake;                       /* the cake: given as her line closes */
  bool want_dialog;
  TextboxTalk talk;
  unsigned frame;
} G;

/* the player's buttons, before the game reads them: A in front of her
 * opens her talk (and is kept from the game until let go) */
static bool s_hold_a;               /* A kept from the game until let go */
uint16_t goddess_pad(uint16_t pad)
{
  static uint16_t prev;
  bool pressed = (pad & B_A) && !(prev & B_A);
  prev = pad;
  if (s_hold_a) { if (pad & B_A) return (uint16_t)(pad & ~B_A); s_hold_a = false; }
  if (!pressed || !g_cfg.goddess || !(g_hm_goddess_flags & GODDESS_MARRIED) || !slot_runs_idle(HER_SLOT)) return pad;
  if (!player_free() || (hm_rd16(g_ram, HM_FLAGS_5A) & 0x4000)) return pad;   /* a box is open */
  static const int ahead[4][2] = { { 0, 16 }, { 0, -16 }, { 16, 0 }, { -16, 0 } };
  int f = hm_rd16(g_ram, 0xDA) & 3;                  /* the way the player faces */
  int fx = hm_rd16(g_ram, HM_PLAYER_X) + ahead[f][0], fy = hm_rd16(g_ram, HM_PLAYER_Y) + ahead[f][1];
  int dx = slot16(HER_SLOT, SLOT_X) - fx, dy = slot16(HER_SLOT, SLOT_Y) - fy;
  if (dx < -12 || dx > 12 || dy < -12 || dy > 12) return pad;   /* not in front of her */
  G.want_dialog = true;
  s_hold_a = true;
  return (uint16_t)(pad & ~B_A);
}

/* one of her lines into the box: its pages as written, or its Japanese
 * (textbox_japanese_lines) wrapped anew */
static void open_line(const Line *l)
{
  static char room[PAGES * TEXTBOX_LINES][TEXTBOX_BYTES];
  const char *english[3 * TEXTBOX_LINES];
  for (int p = 0; p < 3; p++)
    for (int i = 0; i < TEXTBOX_LINES; i++) english[p * TEXTBOX_LINES + i] = p < l->pages ? l->page[p][i] : NULL;
  const char *ja = textbox_japanese_lines(english, 3 * TEXTBOX_LINES);
  memset(&G.talk, 0, sizeof G.talk);
  if (ja) {
    int n = textbox_wrap(ja, room, PAGES * TEXTBOX_LINES);
    G.talk.pages = (n + TEXTBOX_LINES - 1) / TEXTBOX_LINES;
    for (int i = 0; i < n; i++) G.talk.lines[i / TEXTBOX_LINES][i % TEXTBOX_LINES] = room[i][0] ? room[i] : NULL;
  } else {
    G.talk.pages = l->pages;
    for (int p = 0; p < l->pages; p++)
      for (int i = 0; i < TEXTBOX_LINES; i++) G.talk.lines[p][i] = l->page[p][i];
  }
  textbox_talk_open(&G.talk);
}

bool goddess_dialog_wanted(void)
{
  if (s_shop == SHOP_ASKED) return true;
  if (s_scene == SCENE_STARTED) return false;       /* she is still coming out of the water */
  if (s_scene == SCENE_TALKING) s_scene = NO_SCENE;
  bool b = G.want_dialog || s_said_pages;
  G.want_dialog = false;
  return b;
}
void goddess_dialog_open(void)
{
  if (s_shop == SHOP_ASKED) { shop_open(); return; }
  if (s_said_pages) {                                /* what she just said (an offering, the feather...) */
    memset(&G.talk, 0, sizeof G.talk);
    said_pages(&G.talk);
    textbox_talk_open(&G.talk);
    return;
  }
  if (G.day != today()) { G.day = today(); G.talks = 0; }
  int fest = festival_today();
  if (fest >= 0 && G.festival_day != today()) {      /* the town's day: her line for it first */
    const Line *l = &kFestivals[fest].line;
    if (fest == THANKSGIVING && g_ram[HM_ITEM_ON_HAND]) l = &kHandsFull;   /* the cake later */
    else { G.festival_day = today(); G.cake = fest == THANKSGIVING; }
    open_line(l);
    return;
  }
  bool farm = g_ram[HM_MAP_ID] <= 3;
  const Line *lines = farm ? kFarmLines : kHomeLines;
  int n = farm ? COUNT(kFarmLines) : COUNT(kHomeLines) - (g_ram[HM_HOUR] < AWAY_FROM);   /* "Rest well tonight": the last, at night */
  if (expecting(g_ram)) { lines = kExpectingLines; n = COUNT(kExpectingLines); }
  else if (a_mother(g_ram) && G.talks % 2 == 0) { lines = kMotherLines; n = COUNT(kMotherLines); }
  unsigned first = ((unsigned)today() * 2654435761u >> 16) % (unsigned)n;
  const Line *l = &lines[(first + (unsigned)G.talks) % (unsigned)n];
  G.talks++;
  open_line(l);
}
bool goddess_dialog_update(const UiInput *in)
{
  if (s_shop == SHOP_OPEN) {
    if (!shop_update(in)) return false;
    if (!s_said_pages) return true;                  /* the Blue Feather, or no */
    textbox_talk_open(&G.talk);                      /* what the golden sale says, next */
    said_pages(&G.talk);
    return false;
  }
  bool over = textbox_talk_update(&G.talk, in);
  if (over) { s_said_pages = 0; memset(s_said, 0, sizeof s_said); }   /* heard */
  if (over && G.cake) {                              /* Thanksgiving: the cake in his hands, as the wives give it */
    G.cake = false;
    g_ram[HM_ITEM_ON_HAND] = IT_CAKE;
    g_hm_bag_take = 1;                             /* picked up from nowhere: the tile in front is left as it is */
    s_hold_a = true;                               /* the A that closed her box: not a throw */
    hm_wr16(g_ram, HM_PLAYER_ACTION, 4);
    unsigned h = hm_rd16(g_ram, HM_HAPPINESS) + 10u;
    hm_wr16(g_ram, HM_HAPPINESS, (uint16_t)(h > 999 ? 999 : h));
  }
  return over;
}
void goddess_dialog_draw(uint32_t *dst, int w) { if (s_shop == SHOP_OPEN) shop_draw(dst, w); else textbox_talk_draw(&G.talk, dst, w); }

/* a frame of floating: towards the spot, then resting there a while;
 * never while the player is close */
static void glide(const Spot *spots, int n)
{
  int px = hm_rd16(g_ram, HM_PLAYER_X) * GLIDE_SUBPIXELS, py = hm_rd16(g_ram, HM_PLAYER_Y) * GLIDE_SUBPIXELS;
  int near = NEAR_PLAYER * GLIDE_SUBPIXELS;
  if (abs(px - G.x) < near && abs(py - G.y) < near) return;
  if (G.rest > 0) { G.rest--; return; }
  int tx = spots[G.spot].x * GLIDE_SUBPIXELS, ty = spots[G.spot].y * GLIDE_SUBPIXELS;
  int dx = tx - G.x, dy = ty - G.y;
  if (abs(dx) <= GLIDE_SPEED && abs(dy) <= GLIDE_SPEED) {   /* there: rest, then any other one */
    G.x = tx; G.y = ty;
    G.rest = REST_FRAMES + (int)(G.frame % 120);
    if (n > 1) G.spot = (G.spot + 1 + (int)(G.frame % (unsigned)(n - 1))) % n;
    return;
  }
  /* a straight line, the longer way at full speed */
  if (abs(dx) >= abs(dy)) { G.x += dx > 0 ? GLIDE_SPEED : -GLIDE_SPEED; G.y += dy * GLIDE_SPEED / abs(dx); }
  else { G.y += dy > 0 ? GLIDE_SPEED : -GLIDE_SPEED; G.x += dx * GLIDE_SPEED / abs(dy); }
}
/* straight to a door, whoever is in the way; true once there */
static bool glide_to(Spot to)
{
  int tx = to.x * GLIDE_SUBPIXELS, ty = to.y * GLIDE_SUBPIXELS, dx = tx - G.x, dy = ty - G.y;
  if (abs(dx) <= GLIDE_SPEED && abs(dy) <= GLIDE_SPEED) { G.x = tx; G.y = ty; return true; }
  if (abs(dx) >= abs(dy)) { G.x += dx > 0 ? GLIDE_SPEED : -GLIDE_SPEED; G.y += dy * GLIDE_SPEED / abs(dx); }
  else { G.y += dy > 0 ? GLIDE_SPEED : -GLIDE_SPEED; G.x += dx * GLIDE_SPEED / abs(dy); }
  return false;
}
static void move_slot(uint32_t at, int x, int y)
{
  g_ram[at + SLOT_X] = (uint8_t)x; g_ram[at + SLOT_X + 1] = (uint8_t)(x >> 8);
  g_ram[at + SLOT_Y] = (uint8_t)y; g_ram[at + SLOT_Y + 1] = (uint8_t)(y >> 8);
}

/* ── Her family: the Water Imp ────────────────────────────────────────
 * The spring's spirit (sprite $308: the game puts him in
 * the spring when a fish is given back, event group $10) is her family.
 * Where a girl's family comes, he does: among the guests at the
 * wedding (standing still, between the elves on the right), by the bed at the child's birth, and in the ending waiting in
 * front of the family's house in the town, as Maria's family does (in the
 * game the family does not walk with the couple: it waits there). He
 * stands in event slot $17 as a still picture, in the mountain's colours:
 * OBJ palette 1 (the birth's and the ending's figures leave it free; 0-3
 * are the ones the town's colour effects leave alone), or palette 0 with
 * hers at the wedding (wedding_colours). */
#define IMP_SLOT 0x0BB46u              /* event slot $17 */
#define IMP_COLOURS 0xA9DE00           /* file 0x14DE00: the mountain's figures (his, by the spring) */
enum {
  IMP_SPRITE = 0x308,
  WEDDING_GUEST_X = 424, WEDDING_GUEST_Y = 224,   /* the wedding: on the right, between the elves */
  WOODS_FIRE_X = 648, WOODS_FIRE_Y = 496,   /* the ending: by the fire in the woods, where her family waits */
  BEDSIDE_X = 336, BEDSIDE_Y = 120,    /* where a girl's family stands at the birth */
  TOWN_SQUARE = 0x05,
  NO_PALETTE = -1, IMP_PALETTE = 1,
};
static int s_imp_palette = NO_PALETTE;
/* someone the game brings into the house (a slot below the wife's with a
 * picture): its colours may be palette 1's, the Imp's; he waits outside */
static bool visitor(void)
{
  for (uint32_t n = 0; n < 0x13; n++) {
    uint32_t at = 0x0B586u + 0x40u * n;
    if (g_ram[at] && (g_ram[at + SLOT_FLAGS] & 0x01)) return true;
  }
  return false;
}

static bool imp_place(uint8_t *ram, int *x, int *y)
{
  if (s_wedding == WEDDING_ON) {                     /* among the guests, as the family stands */
    *x = WEDDING_GUEST_X; *y = WEDDING_GUEST_Y;
    return true;
  }
  int map = ram[HM_MAP_ID];
  if (in_childbed(ram) && map >= 0x15 && map <= 0x17 && !visitor()) { *x = BEDSIDE_X; *y = BEDSIDE_Y; return true; }
  if (s_lent_for_ending && map >= 0x10 && map <= 0x13) {   /* waiting with the elves at the fire, in the woods */
    *x = WOODS_FIRE_X; *y = WOODS_FIRE_Y;
    return true;
  }
  return false;
}
static void imp_tick(uint8_t *ram)
{
  int x, y;
  if (!hm_diary_loaded(ram) || !imp_place(ram, &x, &y)) {
    take_away(IMP_SLOT);
    s_imp_palette = NO_PALETTE;
    return;
  }
  s_imp_palette = s_wedding == WEDDING_ON ? 0 : IMP_PALETTE;
  if (s_wedding != WEDDING_ON) colours_in(s_imp_palette, IMP_COLOURS);
  keep(IMP_SLOT);
  if (!slot_runs_idle(IMP_SLOT)) {
    if (ram[IMP_SLOT]) return;                       /* the slot is the game's now */
    put(IMP_SLOT, 0x17, IMP_SPRITE, s_imp_palette, x, y);
  }
  if ((ram[IMP_SLOT + SLOT_ANIMATION] >> 1 & 7) != s_imp_palette) {
    ram[IMP_SLOT + SLOT_ANIMATION] = (uint8_t)((ram[IMP_SLOT + SLOT_ANIMATION] & ~0x0E) | s_imp_palette << 1);
    ram[IMP_SLOT + SLOT_FLAGS] |= 0x04;
    ram[IMP_SLOT + SLOT_LAST_SPRITE] ^= 1;           /* so the game redraws it */
  }
  move_slot(IMP_SLOT, x, y);
}

/* her figure where G says, floating: a slow wave of a pixel or two, now
 * and then her other picture; the sparkles over her at her blessing */
static void float_frame(uint8_t *ram, bool hobby)
{
  static const int8_t wave[16] = { 0, 0, 1, 1, 2, 2, 2, 1, 1, 0, 0, -1, -1, -1, -1, 0 };
  int bob = wave[(G.frame * 16 / BOB_PERIOD) % 16];
  int x = G.x / GLIDE_SUBPIXELS, y = G.y / GLIDE_SUBPIXELS - 2 - bob;   /* a little off the ground */
  move_slot(HER_SLOT, x, y);
  if (hobby && slot_runs_idle(SPARKLE_SLOT)) move_slot(SPARKLE_SLOT, x, y - 4);
  /* which way she floats: her pose (married_pose draws it) */
  static int last_x = -1, last_y, still;
  int vx = last_x < 0 ? 0 : G.x - last_x, vy = last_x < 0 ? 0 : G.y - last_y;
  last_x = G.x; last_y = G.y;
  if (abs(vx) > abs(vy) && abs(vx) > 2) { s_pose = POSE_SIDE; s_pose_right = vx > 0; still = 0; }
  else if (abs(vy) > 2) { s_pose = vy < 0 ? POSE_BACK : POSE_FRONT; still = 0; }
  else if (++still > 20) s_pose = POSE_FRONT;      /* resting: facing out */
  int sprite = GODDESS_SPRITE;                       /* (her other picture, the blink, is drawn: married_pose) */
  if (slot16(HER_SLOT, SLOT_SPRITE) != sprite) {
    ram[HER_SLOT + SLOT_SPRITE] = (uint8_t)sprite; ram[HER_SLOT + SLOT_SPRITE + 1] = (uint8_t)(sprite >> 8);
    ram[HER_SLOT + SLOT_FLAGS] |= 0x04;
  }
  if (hobby && slot_runs_idle(SPARKLE_SLOT) && G.frame % 24 == 0) {
    ram[SPARKLE_SLOT + SLOT_ANIMATION] ^= 0x40;      /* mirrored: the sparkles move */
    ram[SPARKLE_SLOT + SLOT_FLAGS] |= 0x04;
    ram[SPARKLE_SLOT + SLOT_LAST_SPRITE] ^= 1;       /* so the game redraws it */
  }
}

/* her pose, where she floats as a wife: at home her eyes open (a blink now
 * and then), on the farm the game's own */
static void married_pose(void)
{
  if (!g_cfg.goddess || !(g_hm_goddess_flags & GODDESS_MARRIED) || !slot_runs_idle(HER_SLOT)) return;
  int map = g_ram[HM_MAP_ID];
  bool home = map >= 0x15 && map <= 0x17, blink = (G.frame % 180) < 10;
  int pose = s_pose;
  if (home && s_pose == POSE_FRONT) pose = blink ? POSE_BLINK : POSE_OPEN;
  if (home && s_pose == POSE_SIDE) pose = blink ? POSE_SIDE : POSE_SIDE_OPEN;
  draw_pose(HER_SLOT, HER_PALETTE, pose, s_pose == POSE_SIDE && s_pose_right);
}

/* Her day, as a wife's: at home in the morning (in one place, floating),
 * out on the farm from 9:00 (blessing the field at midday), home again
 * from 18:00; at home all day when it rains or snows. The clock stops
 * indoors, so she is never seen going out of the house. When her hour comes with the player on her map,
 * she floats to the door and goes, or comes in by it; otherwise she is
 * simply where she should be when he gets there. */
void goddess_married_tick(uint8_t *ram)
{
  if (!g_cfg.goddess) return;
  bool wed = wedding(ram);
  imp_tick(ram);
  if (wed) return;
  int map = ram[HM_MAP_ID];
  bool same_map = map == G.map;
  G.map = map;
  int place = (g_hm_goddess_flags & GODDESS_MARRIED) && hm_diary_loaded(ram) && g_hm_goddess_hearts >= LEAST_LOVE ?
              her_place(map, ram[HM_HOUR]) : 0;
  if (s_lent_for_ending) {                            /* the game's wife till the game ends: in her colours */
    her_colours();
    take_away(HER_SLOT); take_away(SPARKLE_SLOT); G.place = 0; G.leaving = false;
    return;
  }
  if (in_childbed(ram)) {                             /* in bed, the game's wife: not floating about */
    if (map >= 0x15 && map <= 0x17) childbed_colours();
    take_away(HER_SLOT); take_away(SPARKLE_SLOT); G.place = 0; G.leaving = false;
    return;
  }
  Spot door = map <= 3 ? kFarmDoor : kHouseDoor;

  /* her hour to go, with the player here: to the door first */
  if (!place && G.place && same_map && slot_runs_idle(HER_SLOT) && !G.leaving) { G.leaving = true; G.past = false; }
  if (G.leaving) {
    if (place || !same_map || !slot_runs_idle(HER_SLOT)) G.leaving = false;   /* the player went off, or she stays */
    else {
      take_away(SPARKLE_SLOT);
      her_colours();
      G.frame++;
      if (map == BIG_HOUSE && !G.past) G.past = glide_to(kBigHouseOut);
      else if (glide_to(door)) { take_away(HER_SLOT); G.place = 0; G.leaving = false; return; }
      float_frame(ram, false);
      return;
    }
  }
  if (!place) { take_away(HER_SLOT); take_away(SPARKLE_SLOT); G.place = 0; return; }

  keep(HER_SLOT);
  bool hobby = place == 1 && ram[HM_HOUR] >= HOBBY_FROM && ram[HM_HOUR] < HOBBY_TO;
  if (hobby) keep(SPARKLE_SLOT);
  const Spot *spots = hobby ? kFieldSpots : place == 1 ? kFarmSpots : kHouseSpots;
  int n = hobby ? COUNT(kFieldSpots) : place == 1 ? COUNT(kFarmSpots) : COUNT(kHouseSpots);
  if (hobby != G.hobby) { G.hobby = hobby; G.spot = 0; G.rest = 0; }   /* off to the field, or back */
  if (G.place != place || !slot_runs_idle(HER_SLOT)) {    /* she arrives */
    if (!slot_runs_idle(HER_SLOT) && ram[HER_SLOT]) return;   /* the slot is the game's now */
    bool by_the_door = G.place == 0 && same_map;     /* her hour came with the player here */
    G.place = place;
    Spot from = by_the_door ? door : spots[0];
    G.way = COUNT(kBedroomWay);
    if (place == 2 && map == BIG_HOUSE) { from = kBedroomWay[0]; G.way = 1; }   /* out of the bedroom */
    G.x = from.x * GLIDE_SUBPIXELS; G.y = from.y * GLIDE_SUBPIXELS;
    G.spot = by_the_door ? 0 : 1 % n; G.rest = by_the_door ? 0 : REST_FRAMES;
    if (!slot_runs_idle(HER_SLOT)) put(HER_SLOT, 0x13, GODDESS_SPRITE, HER_PALETTE ^ 0, from.x, from.y);
  }
  if (!hobby) take_away(SPARKLE_SLOT);              /* the sparkles: only at her blessing */
  else if (!slot_runs_idle(SPARKLE_SLOT) && !ram[SPARKLE_SLOT])
    put(SPARKLE_SLOT, 0x14, SPARKLE_SPRITE, 0, G.x / GLIDE_SUBPIXELS, G.y / GLIDE_SUBPIXELS - 4);
  her_colours();
  G.frame++;
  if (place == 2 && map == BIG_HOUSE) {
    if (G.way < COUNT(kBedroomWay)) { if (glide_to(kBedroomWay[G.way])) G.way++; }
    else glide_to(kBigHouseSpot);
  } else if (n > 1) glide(spots, n);
  else glide_to(spots[0]);                          /* home: her one place (or on her way to it) */
  float_frame(ram, hobby);
}

void goddess_reset(void)
{
  /* the diary loaded next brings her hearts back (src/save.c); a wedding
   * cut short by a reset starts again the next time (its bit is not kept) */
  s_wedding = NO_WEDDING;
  g_hm_slot_picture = NULL;
  memset(&G, 0, sizeof G);
  s_said_pages = 0;
  s_scene = NO_SCENE;
  s_lent_for_ending = false;                         /* the game starts over: its RAM too */
  s_imp_palette = NO_PALETTE;
  s_scene_frames = 0;
  s_shop = NO_SHOP;
  s_keep_no_text = false;
}
