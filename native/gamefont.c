/*
 * gamefont.c — text in the game's own font, read from your ROM (as the
 * game's text boxes print it, src/text.c FindLetterGraphics): letters of
 * 8 x 16 pixels, two 2-bit tiles one above the other (the bottom one $100
 * bytes after), in groups of 64 (long pointers at $83:98AE). Colour 3 is
 * the ink.
 *
 * Codes: a-z $00-$19, A-Z $1A-$33, then ' ! . ? " / , ( ) % - ... & :
 * ($34-$41), digits $BC-$C5. The game has no accents: á é í ó ú ü ñ and
 * ¿ ¡ are made here from its own letters (a mark above the letter, the
 * marks turned over), so Spanish and Italian read right in its font.
 *
 * The Japanese version's font (hm_japanese(), src/romver.c) has kana,
 * kanji, digits and capital letters, but no lower case. Its letters are two
 * tiles wide (16 x 16, the right tile 16 bytes after the left one): the
 * hiragana from $00 and the katakana from $50 (in kHiragana's and
 * kKatakana's order), signs from $A0 (kSigns), the wide digits $B2-$BB,
 * the narrow ones $BC-$C5 (one tile, as the USA font's), A-Z $C6-$DF, and
 * from $E0 the kanji its texts use (kKanji). Japanese (the improvements'
 * words with that ROM, japanese.c) is drawn with them, 16 pixels a letter.
 * English comes out in its capitals, each pressed into 8 pixels (two
 * columns into one), with its Latin punctuation drawn as the USA font's is
 * made: a dot of 2 x 2 (the full stop; the colon, two), with a tail (the
 * comma; the apostrophe, raised; the quotes, two apostrophes).
 */
#include <string.h>

#include "hm_decomp.h"
#include "native.h"
#include "ui.h"
#include "gamefont.h"

#define FONT_GROUPS 0x8398AEu
/* the Japanese version's codes */
enum { JP_A = 0xC6, JP_BANG = 0xA5, JP_QUESTION = 0xA6, JP_BAR = 0xA1, JP_DOTS = 0xAF, JP_KANA = 0x50, JP_KANJI = 0xE0 };
static const char kHiragana[] =
  "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをん"
  "ぁぃぅぇぉっゃゅょがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽ";
static const char kKatakana[] =
  "アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン"
  "ァィゥェォッャュョガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポ";
static const char kSigns[] = "ヴー▼。、！？♥＿『』⇧⇦⇩⇨…‥";      /* from $A0 */
/* its kanji, 16 a row from $E0 (〓: one this does not use) */
static const char *const kKanji[] = {
  "年朝乳切土上広昼取供祭午耕悪住終", "生作収穫合変下元温泉雪石男配飼書", "資課万空好色楽始開愛情死不流母因",
  "回箱歩器原秋父引半病注雨低血決圧", "起十現力足先頂冬今日牧場来人私出", "荷業町長行方毎集金天気見月初何相",
  "君納屋届休娘教会子言姉本読大師後", "数動手伝押次用意神身仔降前雑貨主", "馬売他品物少待花奥春草育水畑食料",
  "店特別家畜若買改羽持間必要所定目", "占道具無理早寝禁体孫予同狩性酒夜", "者息戻自分中向声最帰客仕事飲看板",
  "酔親亡山明度犬名職新木材横立調丈", "夫釣忘台風良小入結婚外当話鳥思平", "地通直時使内世界彼昔型夏感謝一化",
  "寒消個発表走危険了快晴祝選々夢頭", "再星答勝卵優正聞賞解番歌工落得運", "止才吉重困雷多礼増築報根送修標美",
  "両札由強雲被害祈震昨各村歴史投毒", "光弱去暗口泣守凶返機健康械反対北", "活妻笑牛女種夕商実知様香残〓産頼",
  "信近野菜東閉青咲心音白安池魚南記", "準備嫌失敗植葉豆幸暑岩甘放汗袋将", "考刈与百科完成働味役顔製造俺込関",
  "係在肉高国付苦急助井戸旅念恋誕減", "〓兄服耳〓〓営曜火％指季節芽〓〓",
};
enum { JP_LETTERS = JP_KANJI + 16 * (int)(sizeof kKanji / sizeof kKanji[0]) };

/* the code of `c` in the Japanese version's font, two tiles wide; -1: it
 * has none (an ASCII letter, a space) */
static int japan_code(uint32_t c)
{
  static uint32_t of[JP_LETTERS];                    /* each code's character, 0 none */
  static bool ready;
  if (!ready) {
    const char *p = kHiragana;
    for (int i = 0; *p; i++) of[i] = ui_utf8_next(&p);
    p = kKatakana;
    for (int i = JP_KANA; *p; i++) of[i] = ui_utf8_next(&p);
    p = kSigns;
    for (int i = 0xA0; *p; i++) of[i] = ui_utf8_next(&p);
    for (int i = 0; i < 10; i++) of[0xB2 + i] = 0xFF10 + i;   /* ０-９ (the narrow ones are the 0-9 below) */
    for (int i = 0; i < 26; i++) of[JP_A + i] = 0xFF21 + i;   /* Ａ-Ｚ */
    for (size_t r = 0; r < sizeof kKanji / sizeof kKanji[0]; r++) {
      p = kKanji[r];
      for (int i = JP_KANJI + 16 * (int)r; *p; i++) { uint32_t k = ui_utf8_next(&p); of[i] = k == 0x3013 ? 0 : k; }
    }
    ready = true;
  }
  if (c < 0x80) return -1;
  for (int i = 0; i < JP_LETTERS; i++) if (of[i] == c) return i;
  return -1;
}
int gamefont_japan_code(uint32_t c) { return japan_code(c); }

/* the letter `code` of the loaded version's font, `tiles` tiles wide (1 or
 * 2): px[y][x] = its colour, 0-3 */
static void read_letter(unsigned code, int tiles, uint8_t px[16][16])
{
  unsigned g = code >> 6;
  uint32_t groups = HM_ROM(FONT_GROUPS);             /* another version's: src/romver.c */
  uint32_t base = hm_bus_rd16(g_ram, groups + 3 * g) | (uint32_t)hm_bus_rd8(g_ram, groups + 3 * g + 2) << 16;
  uint32_t a = base + ((code & 0x3Fu) >> 3) * 0x200u + (code & 7u) * 32u;
  for (int half = 0; half < 2; half++)
    for (int t = 0; t < tiles; t++)
      for (int y = 0; y < 8; y++) {
        uint32_t at = a + half * 0x100u + t * 16u + 2u * y;
        uint8_t lo = hm_bus_rd8(g_ram, at), hi = hm_bus_rd8(g_ram, at + 1);
        for (int x = 0; x < 8; x++) px[half * 8 + y][t * 8 + x] = (uint8_t)(((lo >> (7 - x)) & 1) | ((hi >> (7 - x)) & 1) << 1);
      }
}
static void glyph(unsigned code, uint8_t px[16][8])  /* one tile wide */
{
  uint8_t w[16][16];
  read_letter(code, 1, w);
  for (int y = 0; y < 16; y++) memcpy(px[y], w[y], 8);
}
/* one of the Japanese version's, two tiles wide, each two columns into one
 * (the ink over its shadow over the checks) */
static void glyph_wide(unsigned code, uint8_t px[16][8])
{
  uint8_t w[16][16];
  read_letter(code, 2, w);
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 8; x++) px[y][x] = w[y][2 * x] > w[y][2 * x + 1] ? w[y][2 * x] : w[y][2 * x + 1];
}
/* a letter, a-z or A-Z: the Japanese version's, in capitals */
static void letter(char c, uint8_t px[16][8])
{
  if (hm_japanese()) glyph_wide(JP_A + (unsigned)((c >= 'a' ? c - 'a' : c - 'A')), px);
  else glyph((unsigned)(c >= 'a' ? c - 'a' : 0x1A + c - 'A'), px);
}
/* The Japanese version's punctuation, drawn: its letters stand on row 13
 * and start on row 3 */
static void dot(uint8_t px[16][8], int y, int x)
{
  px[y][x] = px[y][x + 1] = px[y + 1][x] = px[y + 1][x + 1] = 3;
}
static void tailed(uint8_t px[16][8], int y, int x)  /* a dot with its tail: , ' */
{
  dot(px, y, x);
  px[y + 2][x + 1] = 3;
  px[y + 3][x] = 3;
}
/* false: a sign it has not (a space) */
static bool japan_sign(uint32_t c, uint8_t px[16][8])
{
  memset(px, 0, 16 * 8);
  switch (c) {
  case '!': glyph_wide(JP_BANG, px); return true;
  case '?': glyph_wide(JP_QUESTION, px); return true;
  case '-': glyph_wide(JP_BAR, px); return true;
  case 0x2026: glyph_wide(JP_DOTS, px); return true;
  case '.': dot(px, 12, 3); return true;
  case ',': tailed(px, 10, 3); return true;
  case ':': dot(px, 6, 3); dot(px, 12, 3); return true;
  case ';': dot(px, 6, 3); tailed(px, 10, 3); return true;
  case '\'': case 0x2019: tailed(px, 2, 2); return true;
  case '"': tailed(px, 2, 2); tailed(px, 2, 5); return true;
  }
  return false;
}
static int top_ink(uint8_t px[16][8])
{
  for (int y = 0; y < 16; y++) for (int x = 0; x < 8; x++) if (px[y][x] == 3) return y;
  return 6;
}
/* the mark over a letter: 'a' acute, 'd' dieresis, 'g' grave, 't' tilde */
static void mark(uint8_t px[16][8], char kind, bool dotless)
{
  if (dotless)                                    /* i: its dot goes */
    for (int y = 0; y < 16; y++) {
      bool row = false;
      for (int x = 0; x < 8; x++) if (px[y][x] == 3) row = true;
      if (!row) continue;
      bool next = false;
      for (int x = 0; x < 8 && y + 1 < 16; x++) if (px[y + 1][x] == 3) next = true;
      for (int x = 0; x < 8; x++) if (px[y][x] == 3) px[y][x] = 0;
      if (!next) break;                           /* the dot was this row (and maybe the one above) */
    }
  int t = top_ink(px) - 3;
  if (t < 0) t = 0;
  switch (kind) {
  case 'a': px[t][4] = px[t][5] = 3; px[t + 1][3] = px[t + 1][4] = 3; break;
  case 'g': px[t][2] = px[t][3] = 3; px[t + 1][3] = px[t + 1][4] = 3; break;
  case 'd': px[t + 1][2] = px[t + 1][5] = 3; break;
  case 't': px[t][2] = px[t][3] = px[t][6] = 3; px[t + 1][1] = px[t + 1][4] = px[t + 1][5] = 3; break;
  }
}
static void turn(uint8_t px[16][8])               /* upside down (¿ ¡), at the same height */
{
  uint8_t c[16][8];
  memcpy(c, px, sizeof c);
  int top = 16, bottom = -1;
  for (int y = 0; y < 16; y++) for (int x = 0; x < 8; x++) if (c[y][x] == 3) { if (y < top) top = y; bottom = y; }
  int shift = bottom < 0 ? 0 : top - (15 - bottom);
  memset(px, 0, 16 * 8);
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 8; x++) {
      int ty = 15 - y + shift;
      if (ty >= 0 && ty < 16) px[ty][7 - x] = c[y][x];
    }
}

/* `c` as a glyph 8 pixels wide; false: nothing to draw (a space) */
static bool narrow_glyph(uint32_t c, uint8_t px[16][8])
{
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) { letter((char)c, px); return true; }
  if (c >= '0' && c <= '9') { glyph(0xBC + c - '0', px); return true; }   /* (the same in both fonts) */
  static const struct { uint32_t c; uint8_t code; } kPunct[] = {
    { '\'', 0x34 }, { 0x2019, 0x34 }, { '!', 0x35 }, { '.', 0x36 }, { '?', 0x37 }, { '"', 0x38 },
    { '/', 0x39 }, { ',', 0x3A }, { '(', 0x3B }, { ')', 0x3C }, { '%', 0x3D }, { '-', 0x3E },
    { 0x2026, 0x3F }, { '&', 0x40 }, { ':', 0x41 },
  };
  if (hm_japanese()) { if (japan_sign(c, px)) return true; }
  else
    for (size_t i = 0; i < sizeof kPunct / sizeof kPunct[0]; i++)
      if (c == kPunct[i].c) { glyph(kPunct[i].code, px); return true; }
  static const struct { uint32_t c; char base, kind; } kMarked[] = {
    { 0xE1, 'a', 'a' }, { 0xE9, 'e', 'a' }, { 0xED, 'i', 'a' }, { 0xF3, 'o', 'a' }, { 0xFA, 'u', 'a' },
    { 0xE0, 'a', 'g' }, { 0xE8, 'e', 'g' }, { 0xEC, 'i', 'g' }, { 0xF2, 'o', 'g' }, { 0xF9, 'u', 'g' },
    { 0xFC, 'u', 'd' }, { 0xF1, 'n', 't' },
    { 0xC1, 'A', 'a' }, { 0xC9, 'E', 'a' }, { 0xCD, 'I', 'a' }, { 0xD3, 'O', 'a' }, { 0xDA, 'U', 'a' }, { 0xD1, 'N', 't' },
  };
  for (size_t i = 0; i < sizeof kMarked / sizeof kMarked[0]; i++)
    if (c == kMarked[i].c) {
      char b = kMarked[i].base;
      letter(b, px);
      mark(px, kMarked[i].kind, b == 'i' && !hm_japanese());   /* (its capital I has no dot) */
      return true;
    }
  if (c == 0xBF || c == 0xA1) {                                /* ¿ ¡ */
    bool q = c == 0xBF;
    if (hm_japanese()) glyph_wide(q ? JP_QUESTION : JP_BANG, px);
    else glyph(q ? 0x37 : 0x35, px);
    turn(px);
    return true;
  }
  return false;                                                /* a space, or a letter it has not */
}

/* how wide `c` is drawn: a letter of the Japanese version's (Japanese), 16 */
int gamefont_char_width(uint32_t c)
{
  return hm_japanese() && (c == 0x3000 || japan_code(c) >= 0) ? 16 : 8;   /* (U+3000: the wide space) */
}
/* the next character of `s` as a glyph, px[y][x] for x below its width,
 * which it returns (all 0: nothing to draw, a space) */
static int next_glyph(const char **s, uint8_t px[16][16])
{
  uint32_t c = ui_utf8_next(s);
  memset(px, 0, 16 * 16);
  int code = hm_japanese() ? japan_code(c) : -1;
  if (code >= 0) { read_letter((unsigned)code, 2, px); return 16; }
  uint8_t n[16][8];
  if (narrow_glyph(c, n)) for (int y = 0; y < 16; y++) memcpy(px[y], n[y], 8);
  return gamefont_char_width(c);
}

int gamefont_width(const char *s)
{
  int w = 0;
  while (*s) w += gamefont_char_width(ui_utf8_next(&s));
  return w;
}

/* as the game's text box prints it: colour 3 the letter, 1 and 2 its dark
 * shadow and the box's checks, 0 left as it is (the picture behind) */
int gamefont_text_box(int x, int y, const char *s, uint32_t ink, uint32_t dark)
{
  int x0 = x;
  while (*s) {
    uint8_t px[16][16];
    int w = next_glyph(&s, px);
    for (int j = 0; j < 16; j++)
      for (int i = 0; i < w; i++)
        if (px[j][i] == 3) ui_px(x + i, y + j, ink);
        else if (px[j][i] == 2 || (px[j][i] == 1 && ((x + i + y + j) & 1))) ui_px(x + i, y + j, dark);
    x += w;
  }
  return x - x0;
}

int gamefont_text(int x, int y, const char *s, uint32_t ink)
{
  int x0 = x;
  while (*s) {
    uint8_t px[16][16];
    int w = next_glyph(&s, px);
    for (int j = 0; j < 16; j++)
      for (int i = 0; i < w; i++) if (px[j][i] == 3) ui_px(x + i, y + j, ink);
    x += w;
  }
  return x - x0;
}

int gamefont_wrap(int x, int y, int w, const char *s, uint32_t ink)
{
  char line[160];
  int lines = 0;
  while (*s) {
    /* as many whole words as fit */
    const char *p = s, *cut = NULL;
    int n = 0;
    while (*p) {
      const char *q = p;
      uint32_t c = ui_utf8_next(&q);
      if (c == ' ') cut = p;
      if ((n += gamefont_char_width(c)) > w) break;
      p = q;
    }
    const char *end = *p && cut ? cut : p;
    size_t len = (size_t)(end - s);
    if (len >= sizeof line) len = sizeof line - 1;
    memcpy(line, s, len); line[len] = 0;
    gamefont_text(x, y + 16 * lines, line, ink);
    lines++;
    s = end;
    while (*s == ' ') s++;
  }
  return lines;
}
