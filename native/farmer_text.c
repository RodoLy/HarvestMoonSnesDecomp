/*
 * farmer_text.c — what the game says to the player, as to a girl, with a
 * girl farmer ("Choose Your Farmer", farmer.c).
 *
 * The game's texts are a table of pointers ($83:9BF6, 3 bytes a text; the
 * same numbers in the USA, European and Japanese ROMs) to strings of 16-bit
 * codes (src/text.c; tools/dump_texts.py writes them out). Some speak to
 * the player as a boy: "Mr. {name}", "Hey, young boy!", "{name}君"... Each
 * is listed here by its number, with the words to find and what to put
 * instead, in English (the USA and European ROMs) or Japanese. Nothing of
 * the game's text is kept here but those few words.
 *
 * A text has no line breaks: its box fills rows of 28 letters (14 in
 * Japanese, a letter two tiles wide) and the game pads a row with spaces to
 * end it early. So a change keeps the rows where they were: a longer word
 * takes spaces from the end of its row (in Japanese, which may break a line
 * anywhere, from the next row of the page that has some), a shorter one
 * gives them back; only a page's last row may simply grow. A wait for a
 * button ($A2) starts a page; a name ($FFFD) takes 4 letters' room; after a
 * number or a choice the rows are not known, and nothing there is changed.
 * A change that does not fit is left out (the first of its words that fits
 * is used).
 *
 * The changes are made in the copy of the ROM the game reads (the ROM file
 * is never written): a text that stays as long is written over itself; one
 * that grows goes after the last text of the texts' last bank, where the
 * ROM is empty up to the bank's end (in all three versions), and its
 * pointer is changed. With Jack, all of it is put back as the ROM has it.
 */
#include <stdio.h>
#include <string.h>

#include "hm_decomp.h"
#include "gamefont.h"
#include "farmer_text.h"

enum { MAX_CODES = 700 };
enum { EN = 1, JA = 2 };                 /* the words' language */

/* What to change: in text `id`, `from`, for the first of `to` that fits.
 * '@' is a name, '|' a wait for a button. */
typedef struct { uint16_t id; uint8_t lang; const char *from; const char *to[3]; } Change;
static const Change kChanges[] = {
  /* ── English (USA, Europe) ── */
  { 0x045, EN, "Mr. @", { "Ms. @" } },
  { 0x0F3, EN, "Mr.@", { "Ms.@" } },
  { 0x121, EN, "Mr.@", { "Ms.@" } },
  { 0x125, EN, "Mr. Rancher", { "Ms. Rancher" } },
  { 0x2EA, EN, "Mr. @", { "Ms. @" } },
  { 0x3BF, EN, "Mr. @", { "Ms. @" } },
  { 0x3C3, EN, "Mr. ...", { "Ms. ..." } },
  { 0x400, EN, "Mr.@", { "Ms.@" } },
  { 0x479, EN, "Mr. ", { "Ms. " } },
  { 0x051, EN, "young boys!", { "young lady!" } },
  { 0x05E, EN, "Hey,young boy!", { "Hey,young lady!", "Hey,young gal!" } },
  { 0x05F, EN, "listen to me,boy!", { "listen to me,girl!", "listen to me,gal!" } },
  { 0x10C, EN, "Hey,son!", { "Hey,girl!", "Hey,kid!" } },
  { 0x15B, EN, "Hey,son,", { "Hey,girl,", "Hey,kid," } },
  { 0x115, EN, "Young men these", { "Young folks these", "Young ones these" } },
  { 0x127, EN, "young boy like you.", { "young girl like you.", "girl like you." } },   /* USA */
  { 0x127, EN, "for a boy", { "for a girl", "for a gal" } },                        /* Europe */
  { 0x1C7, EN, "on,young man?", { "on,young lady?", "on,missy?" } },
  { 0x1F9, EN, "He's a ", { "She's a" } },
  { 0x1F9, EN, "promising young man.", { "promising young lady.", "promising girl." } },
  { 0x267, EN, "you are a man,", { "you are tough," } },
  { 0x268, EN, "you are a man,", { "you are tough," } },
  { 0x335, EN, "You are a good man.", { "You are a good girl.", "You're a good girl." } },
  { 0x378, EN, "You are such a restless guy!", { "You are such a restless girl!", "You're such a restless girl!" } },
  { 0x3D9, EN, "Hey,happy man!!", { "Hey,happy girl!!", "Hey,happy girl!" } },
  { 0x3E6, EN, "Man has to be active.", { "You have to be active." } },
  { 0x403, EN, "men to work", { "you to work" } },
  /* ── Japanese: 君 / くん after her name become さん / ちゃん ── */
  { 0x045, JA, "@君", { "@さん" } },
  { 0x0F3, JA, "@君", { "@さん" } },
  { 0x121, JA, "@くん", { "@ちゃん" } },
  { 0x2EA, JA, "@君", { "@さん" } },
  { 0x3BF, JA, "@君", { "@さん" } },
  { 0x3C3, JA, "……君、", { "……さん、", "…さん、", "……さん" } },
  { 0x400, JA, "@君", { "@さん" } },
  { 0x479, JA, "@君", { "@さん" } },
  { 0x267, JA, "男なら", { "女なら" } },
  { 0x268, JA, "男なら", { "女なら" } },
  { 0x3E6, JA, "男は", { "女も" } },
  { 0x3E9, JA, "男前に", { "美人に" } },
  { 0x403, JA, "男は", { "女も" } },
};
enum { N_CHANGES = sizeof kChanges / sizeof kChanges[0] };

enum { C_END = 0xFFFF, C_CHOICE = 0xFFFE, C_NAME = 0xFFFD, C_NUMBER = 0xFFFC, C_WAIT = 0xA2, C_SPACE = 0xB1 };
enum { TEXTS = 0x839BF6, N_TEXTS = 0x4B0 };   /* (past $4B0 the table holds no texts) */

static uint32_t off(uint32_t a) { return ((a >> 16) & 0x3F) << 15 | (a & 0x7FFF); }
static uint32_t ptr(const uint8_t *rom, uint32_t at) { return (uint32_t)(rom[at] | rom[at + 1] << 8 | rom[at + 2] << 16); }

/* the next character of a UTF-8 string */
static uint32_t utf8(const char **p)
{
  const unsigned char *s = (const unsigned char *)*p;
  uint32_t c = *s++;
  int more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
  if (more) c &= 0x3F >> more;
  while (more-- > 0 && (*s & 0xC0) == 0x80) c = c << 6 | (*s++ & 0x3F);
  *p = (const char *)s;
  return c;
}
/* words as codes; false if a letter has none */
static bool encode(const char *s, int lang, uint16_t *out, int *n)
{
  static const char kPunct[] = "'!.?\"/,()%-~&:";
  *n = 0;
  while (*s) {
    uint32_t c = utf8(&s);
    int code = -1;
    if (c == '@') code = C_NAME;
    else if (c == '|') code = C_WAIT;
    else if (c == ' ' || c == 0x3000) code = C_SPACE;
    else if (lang == EN) {
      if (c >= 'a' && c <= 'z') code = (int)(c - 'a');
      else if (c >= 'A' && c <= 'Z') code = 26 + (int)(c - 'A');
      else if (c >= '0' && c <= '9') code = 0xBC + (int)(c - '0');
      else { const char *q = c ? strchr(kPunct, (int)c) : NULL; if (q) code = 0x34 + (int)(q - kPunct); }
    } else code = gamefont_japan_code(c);
    if (code < 0 || *n >= 64) return false;
    out[(*n)++] = (uint16_t)code;
  }
  return true;
}

/* A text as tokens: a code, and the bytes after it (a name's 4) */
typedef struct { uint16_t code; uint8_t extra[4]; uint8_t n_extra; } Token;
static int tokens(const uint8_t *rom, uint32_t size, uint32_t at, Token *t, uint32_t *bytes)
{
  int n = 0;
  uint32_t start = at;
  while (n < MAX_CODES && at + 1 < size) {
    uint16_t c = (uint16_t)(rom[at] | rom[at + 1] << 8);
    at += 2;
    t[n].code = c; t[n].n_extra = 0;
    int extra = c == C_NAME || c == C_NUMBER ? 4 : c == C_CHOICE ? 2 : 0;
    for (int k = 0; k < extra && at < size; k++) t[n].extra[t[n].n_extra++] = rom[at++];
    n++;
    if (c == C_END) break;
  }
  *bytes = at - start;
  return n;
}
static int cells(uint16_t c) { return c == C_NAME ? 4 : c == C_WAIT || c == C_END || c == C_CHOICE ? 0 : 1; }
static bool page_end(uint16_t c) { return c == C_WAIT || c == C_END || c == C_CHOICE; }

/* `from` changed for `to` in the tokens, the rows kept: true if it fit */
static bool change(Token *t, int *n, const uint16_t *from, int nf, const uint16_t *to, int nt, int lang)
{
  const int width = lang == JA ? 14 : 28;
  int at = -1;
  for (int i = 0; i + nf <= *n && at < 0; i++) {
    int k = 0;
    while (k < nf && t[i + k].code == from[k]) k++;
    if (k == nf) at = i;
  }
  if (at < 0) return false;
  /* each token's row in its page (after a number or a choice: not known) */
  static int row_of[MAX_CODES];
  int page_cells = 0;
  bool unknown = false;
  for (int i = 0; i < *n; i++) {
    if (i >= at && i < at + nf && unknown) return false;
    row_of[i] = page_cells / width;
    if (t[i].code == C_WAIT) { page_cells = 0; unknown = false; continue; }
    if (t[i].code == C_NUMBER || t[i].code == C_CHOICE) unknown = true;
    page_cells += cells(t[i].code);
  }
  int end = at + nf, row = row_of[at];
  if (nf && row_of[end - 1] != row && nt != nf) return false;   /* across rows: only at the same size */
  int delta = 0;
  for (int k = 0; k < nt; k++) delta += cells(to[k]);
  for (int k = 0; k < nf; k++) delta -= cells(from[k]);
  int stop = end;                                   /* the page's end */
  while (stop < *n && !page_end(t[stop].code)) stop++;
  /* the spaces to take out (a longer word) or where to put them (a shorter one) */
  static bool drop[MAX_CODES];
  memset(drop, 0, sizeof drop);
  int insert_before = -1, need = delta > 0 ? delta : 0;
  for (int r = row; need > 0; r++) {
    int first = -1, last = -1;                      /* the row's tokens after the change */
    for (int i = end; i < stop; i++) if (row_of[i] == r) { if (first < 0) first = i; last = i; }
    if (first < 0) break;
    for (int i = last; i >= first && need > 0 && t[i].code == C_SPACE; i--) { drop[i] = true; need--; }
    if (lang != JA) break;                           /* English: only its own row */
  }
  if (need > 0) {                                   /* what is left pushes the page's last row on */
    int start = at;
    while (start > 0 && t[start - 1].code != C_WAIT) start--;
    int page = 0;
    for (int i = start; i < stop; i++) page += cells(t[i].code);
    int rows = page ? (page + width - 1) / width : 1;
    if (page + need > rows * width) return false;   /* it must stay in the page's rows */
    if (lang != JA && stop > end && row_of[stop - 1] != row) return false;   /* English: only on the last row */
  }
  if (delta < 0) {                                  /* a shorter word: spaces at its row's end, if the row runs on */
    int i = end;
    while (i < stop && row_of[i] == row) i++;
    if (i < stop) insert_before = i;
  }
  static Token out[MAX_CODES + 64];
  int m = 0;
  for (int i = 0; i < at; i++) out[m++] = t[i];
  for (int k = 0; k < nt; k++) {
    Token tk = { to[k], { 0 }, 0 };
    if (to[k] == C_NAME) for (int j = at; j < end; j++) if (t[j].code == C_NAME) { tk = t[j]; break; }
    out[m++] = tk;
  }
  for (int i = end; i < *n; i++) {
    if (i == insert_before) for (int k = 0; k < -delta; k++) { Token sp = { C_SPACE, { 0 }, 0 }; out[m++] = sp; }
    if (!drop[i]) out[m++] = t[i];
  }
  if (m > MAX_CODES) return false;
  if (lang == JA) {                                 /* no row starts with 、。！？ー… or a small kana */
    int c = 0;
    for (int i = 0; i < m; i++) {
      uint16_t k = out[i].code;
      if (k == C_WAIT) { c = 0; continue; }
      bool small = (k >= 0x2E && k <= 0x36) || (k >= 0x7E && k <= 0x86);
      if (c && c % width == 0 && (small || k == 0xA1 || (k >= 0xA3 && k <= 0xA6) || k == 0xAE || k == 0xAF)) return false;
      c += cells(k);
    }
  }
  memcpy(t, out, (size_t)m * sizeof *t);
  *n = m;
  return true;
}

/* Where a text that grows can go: after the last text of the bank holding
 * the most texts' ends, over the empty bytes ($00 or $FF) up to the bank's
 * end. 0 if there is no such room. */
static uint32_t free_room(const uint8_t *orig, uint32_t size, uint32_t table, uint32_t *room)
{
  static uint32_t end[64];
  memset(end, 0, sizeof end);
  for (int id = 0; id < N_TEXTS; id++) {
    uint32_t p = table + 3u * id;
    if (p + 2 >= size) break;
    uint32_t a = ptr(orig, p);
    if (a < 0x800000 || off(a) + 2 >= size) continue;
    static Token t[MAX_CODES];
    uint32_t bytes;
    tokens(orig, size, off(a), t, &bytes);
    uint32_t e = off(a) + bytes;
    if (e > end[off(a) >> 15]) end[off(a) >> 15] = e;
  }
  uint32_t best = 0, best_room = 0;
  for (int b = 0; b < 64; b++) {
    if (!end[b]) continue;
    uint32_t from = end[b] + 16, to = (uint32_t)(b + 1) << 15, k = end[b];
    if (to > size) to = size;
    while (k < to && (orig[k] == 0 || orig[k] == 0xFF)) k++;
    if (k == to && to > from && to - from > best_room) { best = from; best_room = to - from; }
  }
  *room = best_room;
  return best;
}

int farmer_text_set(uint8_t *rom, const uint8_t *orig, uint32_t size, bool girl)
{
  bool ja = hm_japanese();
  uint32_t table = off(hm_rom_at(TEXTS));
  uint32_t room = 0, spare = free_room(orig, size, table, &room);
  if (spare) memcpy(rom + spare, orig + spare, room);                 /* the empty room, empty */
  int changed = 0;
  static Token t[MAX_CODES];
  for (int c = 0; c < N_CHANGES; c++) {
    const Change *ch = &kChanges[c];
    if ((ch->lang == JA) != ja) continue;
    bool first = true;                                                 /* a text's changes are made together */
    for (int d = c - 1; d >= 0; d--) if (kChanges[d].id == ch->id && (kChanges[d].lang == JA) == ja) first = false;
    if (!first) continue;
    uint32_t p = table + 3u * ch->id;
    if (p + 2 >= size) continue;
    memcpy(rom + p, orig + p, 3);                                      /* its pointer, as the ROM has it */
    uint32_t a = ptr(orig, p);
    if (a < 0x800000 || off(a) + 2 >= size) continue;
    uint32_t bytes;
    int n = tokens(orig, size, off(a), t, &bytes);
    memcpy(rom + off(a), orig + off(a), bytes);                        /* its words, as the ROM has them */
    if (!girl) continue;
    bool any = false;
    for (int d = c; d < N_CHANGES; d++) {
      if (kChanges[d].id != ch->id || (kChanges[d].lang == JA) != ja) continue;
      uint16_t from[64], to[64];
      int nf, nt;
      if (!encode(kChanges[d].from, kChanges[d].lang, from, &nf)) continue;
      for (int k = 0; k < 3 && kChanges[d].to[k]; k++)
        if (encode(kChanges[d].to[k], kChanges[d].lang, to, &nt) && change(t, &n, from, nf, to, nt, kChanges[d].lang)) { any = true; break; }
    }
    if (!any) continue;
    static uint8_t buf[MAX_CODES * 6];
    uint32_t len = 0;
    for (int i = 0; i < n && len + 6 <= sizeof buf; i++) {
      buf[len++] = (uint8_t)t[i].code; buf[len++] = (uint8_t)(t[i].code >> 8);
      for (int k = 0; k < t[i].n_extra; k++) buf[len++] = t[i].extra[k];
    }
    if (len <= bytes) memcpy(rom + off(a), buf, len);                  /* over itself */
    else if (spare && len <= room) {                                   /* grown: to the empty room */
      memcpy(rom + spare, buf, len);
      uint32_t addr = 0x800000u | (spare >> 15) << 16 | 0x8000u | (spare & 0x7FFF);
      rom[p] = (uint8_t)addr; rom[p + 1] = (uint8_t)(addr >> 8); rom[p + 2] = (uint8_t)(addr >> 16);
      spare += len; room -= len;
    } else continue;
    changed++;
  }
  return changed;
}
