/*
 * textbox.c — the game's own text box, drawn by the host.
 *
 * The game prints its talks on BG3 from texts in the ROM; someone it does
 * not know about (the wife's offer, the Goddess) cannot go through it, so
 * the box is drawn here to look and sound the same:
 *
 *   - the frame: 240 x 64 at (8, 151), a lilac and white rounded edge,
 *     see-through checks inside (every other pixel dark);
 *   - the letters: the game's own font (gamefont.c, read from the ROM),
 *     white, three lines 16 pixels apart from (16, 159);
 *   - the printing: one letter every 4 frames, every frame while A is held,
 *     as the game's printer does ($84:CF38), each with the game's letter
 *     sound (host_text_sound), at most every 4th letter when it runs fast;
 *   - the arrow in the bottom right corner, blinking, when there is more.
 *
 * Words are in English, as the game's: its font has no accents. With the
 * Japanese ROM they are in Japanese (japanese.c: its font has no lower
 * case), 13 letters a line (textbox_wrap).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "ui.h"
#include "gamefont.h"
#include "japanese.h"
#include "textbox.h"

#define BOX_LILAC UI_RGB(0x8484B5)
#define BOX_WHITE UI_RGB(0xFFFFFF)
#define BOX_DARK  UI_RGB(0x424252)
enum { BOX_X = 8, BOX_Y = 151, BOX_W = 240, BOX_H = 64, TEXT_X = 16, TEXT_Y = 159, LINE_H = 16 };

void textbox_frame(int ox)
{
  static const char *corner[10] = {
    "......LLLL", "....LLLWWW", "...LLWWWWW", "..LLWWWWLL", ".LLWWWLL..",
    ".LWWWL....", "LLWWL.....", "LWWWL.....", "LWWL......", "LWWL......" };
  static const char edge[4] = { 'L', 'W', 'W', 'L' };
  int x0 = ox + BOX_X, y0 = BOX_Y, w = BOX_W, h = BOX_H;
  for (int y = y0 + 4; y < y0 + h - 4; y++)          /* the checks */
    for (int x = x0 + 4; x < x0 + w - 4; x++)
      if ((x + y) & 1) ui_px(x, y, BOX_DARK);
  for (int i = 0; i < 4; i++) {                      /* the sides */
    uint32_t c = edge[i] == 'L' ? BOX_LILAC : BOX_WHITE;
    ui_hline(x0 + 10, y0 + i, w - 20, c); ui_hline(x0 + 10, y0 + h - 1 - i, w - 20, c);
    ui_vline(x0 + i, y0 + 10, h - 20, c); ui_vline(x0 + w - 1 - i, y0 + 10, h - 20, c);
  }
  for (int j = 0; j < 10; j++)                       /* the corners, mirrored */
    for (int i = 0; i < 10; i++) {
      char k = corner[j][i];
      if (k == '.') {
        if (j >= 4 && i >= 4 && j + i >= 9) {           /* inside: checks */
          if ((x0 + i + y0 + j) & 1) ui_px(x0 + i, y0 + j, BOX_DARK);
          if ((x0 + w - 1 - i + y0 + j) & 1) ui_px(x0 + w - 1 - i, y0 + j, BOX_DARK);
          if ((x0 + i + y0 + h - 1 - j) & 1) ui_px(x0 + i, y0 + h - 1 - j, BOX_DARK);
          if ((x0 + w - 1 - i + y0 + h - 1 - j) & 1) ui_px(x0 + w - 1 - i, y0 + h - 1 - j, BOX_DARK);
        }
        continue;
      }
      uint32_t c = k == 'L' ? BOX_LILAC : BOX_WHITE;
      ui_px(x0 + i, y0 + j, c); ui_px(x0 + w - 1 - i, y0 + j, c);
      ui_px(x0 + i, y0 + h - 1 - j, c); ui_px(x0 + w - 1 - i, y0 + h - 1 - j, c);
    }
}

void textbox_text(int x, int y, const char *t, int *left)
{
  char part[64];
  size_t n = 0;
  const char *p = t;
  while (*p && *left > 0 && n < sizeof part - 4) {
    const char *q = p;
    ui_utf8_next(&q);
    while (p < q) part[n++] = *p++;
    (*left)--;
  }
  part[n] = 0;
  gamefont_text_box(x, y, part, BOX_WHITE, BOX_DARK);
}

void textbox_line(int ox, int line, const char *t, int *left)
{
  textbox_text(ox + TEXT_X, TEXT_Y + LINE_H * line, t, left);
}

void textbox_more(int ox, unsigned frame)
{
  if ((frame / 16) & 1) return;                      /* blinking */
  int ax = ox + BOX_X + BOX_W - 18, ay = BOX_Y + BOX_H - 13;
  for (int k = 0; k < 4; k++) ui_hline(ax + k, ay + k, 7 - 2 * k, BOX_WHITE);   /* pointing down */
}

int textbox_letters(const char *s)
{
  int n = 0;
  while (s && *s) { ui_utf8_next(&s); n++; }
  return n;
}

/* ── The words: English, or Japanese ──────────────────────────────────── */
const char *textbox_words(const char *english)
{
  const char *ja = japanese(english);
  return ja ? ja : english;
}

const char *textbox_japanese_lines(const char *const *english, int n)
{
  char key[512];
  size_t k = 0;
  for (int i = 0; i < n; i++) {
    if (!english[i] || !*english[i]) continue;
    size_t len = strlen(english[i]);
    if (k + 1 + len >= sizeof key) return NULL;
    if (k) key[k++] = ' ';
    memcpy(key + k, english[i], len);
    k += len;
  }
  key[k] = 0;
  return japanese(key);
}

void textbox_lines(const char *const *english, int n, const char **shown, char (*room)[TEXTBOX_BYTES])
{
  const char *ja = textbox_japanese_lines(english, n);
  int k = ja ? textbox_wrap(ja, room, n) : 0;
  for (int i = 0; i < n; i++) shown[i] = !ja ? english[i] : i < k ? room[i] : "";
}

/* What a line is wrapped by: a letter of the Japanese version's font (16
 * wide), a word of narrower ones, or a '\n' or '\f' (w -1); `space`, after
 * a space. */
typedef struct { const char *s; int bytes, w; bool space; uint32_t first, last; } Token;
static bool next_token(const char *p, Token *t)
{
  bool space = false;
  while (*p == ' ') { p++; space = true; }
  if (!*p) return false;
  const char *q = p;
  uint32_t c = ui_utf8_next(&q);
  *t = (Token){ p, (int)(q - p), -1, space, c, c };
  if (c == '\n' || c == '\f') return true;
  t->w = gamefont_char_width(c);
  if (t->w > 8) return true;
  while (*q) {
    const char *r = q;
    uint32_t d = ui_utf8_next(&r);
    if (d == ' ' || d == '\n' || d == '\f' || gamefont_char_width(d) > 8) break;
    q = r; t->last = d; t->w += 8;
  }
  t->bytes = (int)(q - p);
  return true;
}
/* Japanese: what may not start a line, and what may not end one */
static bool no_line_start(uint32_t c)
{
  static const char kNoStart[] = "、。！？ー…‥』ぁぃぅぇぉっゃゅょァィゥェォッャュョ";
  for (const char *p = kNoStart; *p;) if (ui_utf8_next(&p) == c) return true;
  return false;
}
static bool no_line_end(uint32_t c) { return c == 0x300E; }   /* 『 */
/* and what ends a sentence: a new one starts a new line when it does not
 * fit on what is left of this one */
static bool sentence_end(uint32_t c) { return c == 0x3002 || c == 0xFF01 || c == 0xFF1F; }   /* 。！？ */
static int sentence_width(const char *p)
{
  int w = 0;
  Token t;
  while (next_token(p, &t) && t.w >= 0) {
    w += t.w + (w && t.space ? 8 : 0);
    p = t.s + t.bytes;
    if (sentence_end(t.last)) break;
  }
  return w;
}
/* a better place to end a line, between two letters: after a 、, or (not
 * `comma`) where a word of kanji or katakana starts after a hiragana */
static bool good_break(const Token *before, const Token *after, bool comma)
{
  if (no_line_start(after->first) || no_line_end(before->last)) return false;
  if (comma) return before->last == 0x3001;
  return before->last >= 0x3041 && before->last <= 0x309F && after->w > 8 && !(after->first >= 0x3041 && after->first <= 0x309F);
}

int textbox_wrap(const char *text, char (*lines)[TEXTBOX_BYTES], int most)
{
  enum { WIDTH = 8 * TEXTBOX_COLUMNS, MOST_ON_LINE = TEXTBOX_COLUMNS + 1 };
  int n = 0;
  const char *p = text;
  Token t;
  while (n < most && next_token(p, &t)) {
    if (t.w < 0) {                                   /* '\n': the line is over already; '\f': the page too */
      p = t.s + 1;
      if (t.first == '\f' && next_token(p, &t)) while (n % TEXTBOX_LINES && n < most) lines[n++][0] = 0;
      continue;
    }
    char *out = lines[n];
    Token on[MOST_ON_LINE];                          /* the line's tokens, */
    const char *from[MOST_ON_LINE];                  /* where each was read (before its space) */
    int at[MOST_ON_LINE], x[MOST_ON_LINE];           /* and where it went: its byte, its pixel */
    int k = 0, used = 0, bytes = 0;
    uint32_t ended = 0;                              /* the line's last letter, but a wide space */
    bool full = false;
    out[0] = 0;
    while (k < MOST_ON_LINE && next_token(p, &t) && t.w >= 0) {
      if (!used && t.first == 0x3000) { p = t.s + t.bytes; continue; }   /* a wide space (after ！？) starts no line */
      if (used && sentence_end(ended) && used + sentence_width(p) > WIDTH) break;
      int space = used && t.space;
      if (!used && (t.w > WIDTH || t.bytes >= TEXTBOX_BYTES)) {   /* a word longer than a line: what fits */
        const char *q = t.s;
        int w = 0;
        while (q < t.s + t.bytes) {
          const char *r = q;
          ui_utf8_next(&r);
          if (w + 8 > WIDTH || r - t.s >= TEXTBOX_BYTES) break;
          q = r; w += 8;
        }
        t.bytes = (int)(q - t.s); t.w = w;
      }
      else if (used + 8 * space + t.w > WIDTH || bytes + space + t.bytes >= TEXTBOX_BYTES) { full = true; break; }
      on[k] = t; from[k] = p; at[k] = bytes; x[k] = used; k++;
      if (space) out[bytes++] = ' ';
      memcpy(out + bytes, t.s, (size_t)t.bytes);
      bytes += t.bytes; out[bytes] = 0;
      used += 8 * space + t.w;
      if (t.first != 0x3000) ended = t.last;
      p = t.s + t.bytes;
    }
    /* (Japanese) a sentence that runs onto the next line goes there whole when it can: this line
     * ends sooner, after a 、 (or, for its last letter or two, where a word of kanji starts) */
    int tail = full ? sentence_width(p) : 0;
    for (int comma = 1; tail && comma >= 0 && full && (comma || tail <= 32); comma--)
      for (int j = k - 1; j >= 1 && x[j] >= 64 && used - x[j] + tail <= WIDTH; j--)   /* (four letters kept) */
        if (good_break(&on[j - 1], &on[j], comma)) { k = j; p = from[j]; out[at[j]] = 0; full = false; break; }
    while (full && k > 1 && (no_line_start(t.first) || no_line_end(on[k - 1].last))) {   /* the last goes down too */
      k--;
      p = from[k]; out[at[k]] = 0; t = on[k];
    }
    if (k) n++;
  }
  return n;
}

int textbox_choice_x(const char *const *english, int i)
{
  int x = 16 + 8;
  for (int j = 0; j < i; j++) x += gamefont_width(textbox_words(english[j])) + 16;
  return x;
}

bool textbox_print(TextboxPrinter *p, int total, const UiInput *in)
{
  if (p->shown >= total) return true;
  bool quick = g_cfg.fast_text || (in->held & B_A) || (in->held & B_B);
  if (quick || ++p->tick >= 4) {
    p->tick = 0;
    p->shown++;
    static int n;
    if (!quick || (++n & 3) == 0) host_text_sound();
  }
  return false;
}

/* ── A talk: pages of lines ────────────────────────────────────────────── */
static int page_letters(const TextboxTalk *t)
{
  int n = 0;
  for (int i = 0; i < TEXTBOX_LINES; i++) n += textbox_letters(t->lines[t->page][i]);
  return n;
}

void textbox_talk_open(TextboxTalk *t)
{
  t->page = 0;
  t->printer.shown = t->printer.tick = 0;
  t->frame = 0;
}

/* tests (HM_TEXT_LOG set): each page, as it starts, to stderr */
static void log_page(const TextboxTalk *t)
{
  static int on = -1;
  if (on < 0) on = getenv("HM_TEXT_LOG") != NULL;
  if (!on || t->page >= t->pages) return;
  fprintf(stderr, "text:");
  for (int i = 0; i < TEXTBOX_LINES; i++) if (t->lines[t->page][i]) fprintf(stderr, " %s", t->lines[t->page][i]);
  fprintf(stderr, "\n");
}

bool textbox_talk_update(TextboxTalk *t, const UiInput *in)
{
  if (t->printer.shown == 0 && t->printer.tick == 0) log_page(t);
  t->frame++;
  if (!textbox_print(&t->printer, page_letters(t), in)) return false;
  if (!(in->accept || in->click || in->back || in->rclick)) return false;
  if (++t->page >= t->pages) return true;
  t->printer.shown = t->printer.tick = 0;
  return false;
}

void textbox_talk_draw(TextboxTalk *t, uint32_t *dst, int w)
{
  ui_target(dst, w, 224);
  int ox = (w - 256) / 2;
  textbox_frame(ox);
  int left = t->printer.shown;
  for (int i = 0; i < TEXTBOX_LINES; i++)
    if (t->lines[t->page][i]) textbox_line(ox, i, t->lines[t->page][i], &left);
  if (t->printer.shown >= page_letters(t) && t->page + 1 < t->pages) textbox_more(ox, t->frame);
}
