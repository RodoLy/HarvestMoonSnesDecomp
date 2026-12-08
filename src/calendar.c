/*
 * calendar.c — the date shown on screen.
 *
 * LoadDateNames ($82:89D6, JSL, RTL). Copies the names for today into the
 * text buffers the diary and the calendar print (16-bit text codes, see
 * people.c): the season ($08B3, 6 codes, from the ROM table $82:8AD9, 16
 * bytes per season), the weekday ($08BF, 9 codes, $82:8B19, 32 bytes per
 * day) and the day's ordinal suffix ($08D1, 2 codes, $82:8BF9).
 *
 * Quirk: the suffix is "st", "nd", "rd" only for days 1, 2 and 3; every
 * other day gets "th" — so the game says 21th, 22th and 23th.
 *
 * Leftovers: X = the last table offset read, A = the last code, C from the
 * day comparisons.
 *
 * The Japanese version's (at the same address) keeps one code for each: the
 * season's at $08B1 (from its table $82:8A01, a word per season) and the
 * weekday's at $08B3 ($82:8A09, a word per day); there is no suffix. Its
 * leftovers: X = the weekday times 2, A = its code, C = 0 (the ASL).
 * ───────────────────────────────────────────────────────────────────────── */
#include "hm_decomp.h"
#include "hm_ram.h"   /* from the recompilation project */
#include "hm_vars.h"

/* ── Names of the memory locations used here ──────────────────────────────
 * The shared variables (HM_...) are named in hm_vars.h and hm_ram.h. */

/* ROM tables of text codes */
#define SEASON_NAMES    HM_ROM(0x828AD9)  /* 16 bytes per season */
#define WEEKDAY_NAMES   HM_ROM(0x828B19)  /* 32 bytes per weekday */
#define ORDINAL_NAMES   HM_ROM(0x828BF9)  /* 4 bytes per suffix: st, nd, rd, th */
/* The Japanese version's own (its addresses, not the USA ones) */
#define JP_SEASON_NAMES  0x828A01         /* a word per season */
#define JP_WEEKDAY_NAMES 0x828A09         /* a word per weekday */

/* The text buffers (data bank WRAM) */
#define WEEKDAY_TEXT    0x008BF   /* 9 x 16b */
#define ORDINAL_TEXT    0x008D1   /* 2 x 16b */

/* Copies `n` words from table + x; leaves X/A as the original's INX pairs. */
static void copy_text(uint8_t *ram, HmRegs *r, uint32_t table, uint16_t x, uint32_t to, int n)
{
  for (int k = 0; k < n; k++) {
    if (k) x = (uint16_t)(x + 2);
    r->a = hm_bus_rd16(ram, table + x);
    hm_wr16(ram, to + 2u * k, r->a);
  }
  r->x = x;
}

void hm_LoadDateNames(uint8_t *ram, HmRegs *r)
{
  HM_ROM_ENTRY(ram, r, 0x8289D6);
  if (hm_japanese()) {
    r->x = (uint16_t)(ram[HM_SEASON] << 1);
    hm_wr16(ram, HM_JP_SEASON_TEXT, hm_bus_rd16(ram, JP_SEASON_NAMES + r->x));
    r->x = (uint16_t)(ram[HM_WEEKDAY] << 1);
    r->a = hm_bus_rd16(ram, JP_WEEKDAY_NAMES + r->x);
    hm_wr16(ram, HM_JP_WEEKDAY_TEXT, r->a);
    r->c = 0;
    return;
  }
  copy_text(ram, r, SEASON_NAMES, (uint16_t)(ram[HM_SEASON] << 4), HM_SEASON_TEXT, 6);
  copy_text(ram, r, WEEKDAY_NAMES, (uint16_t)(ram[HM_WEEKDAY] << 5), WEEKDAY_TEXT, 9);

  uint8_t day = ram[HM_DAY];
  uint16_t x;
  if (day == 1)      { x = 0; r->c = 1; }
  else if (day == 2) { x = 4; r->c = 1; }
  else if (day == 3) { x = 8; r->c = 1; }
  else               { x = 12; r->c = day >= 3; }
  copy_text(ram, r, ORDINAL_NAMES, x, ORDINAL_TEXT, 2);
}
