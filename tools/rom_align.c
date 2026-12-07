/* rom_align.c — where each byte of Harvest Moon (USA) is in another version
 * of the game (the Japanese Bokujou Monogatari), found by comparing the two
 * ROMs; nothing from either is written out, only addresses.
 *
 *   rom_align usa.sfc other.sfc map.txt [--same first-last=other]...
 *             [--trace trace.bin report.txt] [--addrs list.txt]
 *             [--sites sites.txt report.txt] [--c-table out.c name]
 *
 * How: 12-byte sequences that appear exactly once in each ROM are anchors;
 * from each the match is grown byte by byte both ways, giving runs of equal
 * bytes at a fixed distance (the delta). Each USA byte takes the longest run
 * that covers it. A stretch between two runs is then:
 *   same    the runs on both sides have the same delta: the stretch is at the
 *           same distance in the other ROM, but its bytes differ (an address
 *           that moved, a changed value, or other text);
 *   moved   the deltas differ: something was added or taken out there; the
 *           stretch has no place of its own in the other ROM.
 * map.txt lists every run and stretch in SNES addresses (LoROM, $80:8000).
 *
 * --trace: a file of one byte per ROM byte (non-zero = read by the game; the
 * measuring build writes it, see docs/jp/MAPA.es.md); the report says how
 * many of the bytes read fall in each kind, bank by bank, and lists the
 * stretches read that are not equal.
 * --addrs: a list of SNES addresses (one per line, $83:9BF6 or 0x839BF6),
 * each answered with its kind and its address in the other ROM.
 * --sites: lines "where<TAB>offset" or "where<TAB>first-last" (a place in the C
 * source and the ROM bytes it read, from the measuring build): per place, how
 * many of its reads are at the same address in the other ROM, moved, or not
 * there.
 * --same: a stretch the anchors cannot find, given by hand (USA SNES
 * addresses first-last, the other ROM's address of first): the same thing
 * there. A table whose every entry changed has no anchor in it: the texts'
 * pointers of the Japanese version, all pointing elsewhere.
 * --c-table: the map as a C table for src/romver.c.
 * --code first last [m8] [x8]: the USA code in that range, disassembled, each
 * instruction against its place in the other ROM; prints only real
 * differences (another instruction, another value, an address that is not
 * the same thing's). Data between the code shows up as noise. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { K = 12, MIN_RUN = 16 };
enum { NONE, EQUAL, SAME, MOVED };
static const char *const kKind[] = { "none", "equal", "same", "moved" };

static uint8_t *load(const char *path, uint32_t *n)
{
  FILE *f = fopen(path, "rb");
  if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
  fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t *d = malloc((size_t)len);
  if (!d || fread(d, 1, (size_t)len, f) != (size_t)len) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
  fclose(f);
  if (len % 1024 == 512) { memmove(d, d + 512, (size_t)len - 512); len -= 512; }   /* a copier header */
  *n = (uint32_t)len;
  return d;
}

static uint32_t snes(uint32_t off) { return 0x800000 | (off >> 15) << 16 | 0x8000 | (off & 0x7FFF); }
static int file_off(uint32_t a, uint32_t size, uint32_t *off)
{
  if ((a & 0xFFFF) < 0x8000) return 0;
  uint32_t o = ((a >> 16) & 0x3F) << 15 | (a & 0x7FFF);
  if (o >= size) return 0;
  *off = o; return 1;
}

/* the K-byte sequences, sorted, to find the ones that appear once */
static const uint8_t *s_sort;
static int cmp_k(const void *a, const void *b)
{
  uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
  int c = memcmp(s_sort + x, s_sort + y, K);
  return c ? c : (x > y) - (x < y);
}
static uint32_t *unique_k(const uint8_t *d, uint32_t n, uint32_t *count)
{
  uint32_t m = n - K + 1, *p = malloc(m * sizeof *p), *u = malloc(m * sizeof *u), c = 0;
  for (uint32_t i = 0; i < m; i++) p[i] = i;
  s_sort = d; qsort(p, m, sizeof *p, cmp_k);
  for (uint32_t i = 0; i < m; i++) {
    int same_prev = i > 0 && !memcmp(d + p[i], d + p[i - 1], K);
    int same_next = i + 1 < m && !memcmp(d + p[i], d + p[i + 1], K);
    if (!same_prev && !same_next) u[c++] = p[i];
  }
  free(p);
  *count = c;
  return u;   /* still sorted by their bytes */
}

/* ── A small 65816 disassembler, for --code ─────────────────────────────── */
enum { IMP, IMM8, IMMM, IMMX, DP, DPX, DPY, DPI, DPIL, DPIX, DPIY, DPILY, ABS, ABSX, ABSY,
       LONG, LONGX, ABSI, ABSIX, ABSIL, REL8, REL16, SR, SRIY, BM, PEA, JABS, JLONG };
static const char *const kOp =
  "BRK ORA COP ORA TSB ORA ASL ORA PHP ORA ASL PHD TSB ORA ASL ORA "
  "BPL ORA ORA ORA TRB ORA ASL ORA CLC ORA INC TCS TRB ORA ASL ORA "
  "JSR AND JSL AND BIT AND ROL AND PLP AND ROL PLD BIT AND ROL AND "
  "BMI AND AND AND BIT AND ROL AND SEC AND DEC TSC BIT AND ROL AND "
  "RTI EOR WDM EOR MVP EOR LSR EOR PHA EOR LSR PHK JMP EOR LSR EOR "
  "BVC EOR EOR EOR MVN EOR LSR EOR CLI EOR PHY TCD JML EOR LSR EOR "
  "RTS ADC PER ADC STZ ADC ROR ADC PLA ADC ROR RTL JMP ADC ROR ADC "
  "BVS ADC ADC ADC STZ ADC ROR ADC SEI ADC PLY TDC JMP ADC ROR ADC "
  "BRA STA BRL STA STY STA STX STA DEY BIT TXA PHB STY STA STX STA "
  "BCC STA STA STA STY STA STX STA TYA STA TXS TXY STZ STA STZ STA "
  "LDY LDA LDX LDA LDY LDA LDX LDA TAY LDA TAX PLB LDY LDA LDX LDA "
  "BCS LDA LDA LDA LDY LDA LDX LDA CLV LDA TSX TYX LDY LDA LDX LDA "
  "CPY CMP REP CMP CPY CMP DEC CMP INY CMP DEX WAI CPY CMP DEC CMP "
  "BNE CMP CMP CMP PEI CMP DEC CMP CLD CMP PHX STP JML CMP DEC CMP "
  "CPX SBC SEP SBC CPX SBC INC SBC INX SBC NOP XBA CPX SBC INC SBC "
  "BEQ SBC SBC SBC PEA SBC INC SBC SED SBC PLX XCE JSR SBC INC SBC ";
static const uint8_t kMode[256] = {
  IMM8,DPIX,IMM8,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DP,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,ABS,ABSX,ABSX,LONGX,
  JABS,DPIX,JLONG,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DPX,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,ABSX,ABSX,ABSX,LONGX,
  IMP,DPIX,IMM8,SR,BM,DP,DP,DPIL,IMP,IMMM,IMP,IMP,JABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,BM,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,JLONG,ABSX,ABSX,LONGX,
  IMP,DPIX,REL16,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABSI,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DPX,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,ABSIX,ABSX,ABSX,LONGX,
  REL8,DPIX,REL16,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DPX,DPX,DPY,DPILY,IMP,ABSY,IMP,IMP,ABS,ABSX,ABSX,LONGX,
  IMMX,DPIX,IMMX,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DPX,DPX,DPY,DPILY,IMP,ABSY,IMP,IMP,ABSX,ABSX,ABSY,LONGX,
  IMMX,DPIX,IMM8,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,DP,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,ABSIL,ABSX,ABSX,LONGX,
  IMMX,DPIX,IMM8,SR,DP,DP,DP,DPIL,IMP,IMMM,IMP,IMP,ABS,ABS,ABS,LONG,
  REL8,DPIY,DPI,SRIY,PEA,DPX,DPX,DPILY,IMP,ABSY,IMP,IMP,ABSIX,ABSX,ABSX,LONGX };
static int op_len(uint8_t op, int m8, int x8)
{
  switch (kMode[op]) {
  case IMP: return 1;
  case IMMM: return m8 ? 2 : 3;
  case IMMX: return x8 ? 2 : 3;
  case ABS: case ABSX: case ABSY: case ABSI: case ABSIX: case ABSIL: case REL16: case BM: case PEA: case JABS: return 3;
  case LONG: case LONGX: case JLONG: return 4;
  default: return 2;
  }
}
static void op_text(const uint8_t *p, int len, char *s, size_t n)
{
  uint8_t op = p[0];
  uint32_t v = len == 2 ? p[1] : len == 3 ? (uint32_t)(p[1] | p[2] << 8) : len == 4 ? (uint32_t)(p[1] | p[2] << 8 | p[3] << 16) : 0;
  const char *m = kOp + op * 4;
  switch (kMode[op]) {
  case IMP: snprintf(s, n, "%.3s", m); break;
  case IMM8: case IMMM: case IMMX: snprintf(s, n, "%.3s #$%0*X", m, (len - 1) * 2, v); break;
  case DP: snprintf(s, n, "%.3s $%02X", m, v); break;
  case DPX: snprintf(s, n, "%.3s $%02X,X", m, v); break;
  case DPY: snprintf(s, n, "%.3s $%02X,Y", m, v); break;
  case DPI: snprintf(s, n, "%.3s ($%02X)", m, v); break;
  case DPIL: snprintf(s, n, "%.3s [$%02X]", m, v); break;
  case DPIX: snprintf(s, n, "%.3s ($%02X,X)", m, v); break;
  case DPIY: snprintf(s, n, "%.3s ($%02X),Y", m, v); break;
  case DPILY: snprintf(s, n, "%.3s [$%02X],Y", m, v); break;
  case SR: snprintf(s, n, "%.3s $%02X,S", m, v); break;
  case SRIY: snprintf(s, n, "%.3s ($%02X,S),Y", m, v); break;
  case ABS: case JABS: case PEA: snprintf(s, n, "%.3s $%04X", m, v); break;
  case ABSX: snprintf(s, n, "%.3s $%04X,X", m, v); break;
  case ABSY: snprintf(s, n, "%.3s $%04X,Y", m, v); break;
  case ABSI: snprintf(s, n, "%.3s ($%04X)", m, v); break;
  case ABSIX: snprintf(s, n, "%.3s ($%04X,X)", m, v); break;
  case ABSIL: snprintf(s, n, "%.3s [$%04X]", m, v); break;
  case LONG: case JLONG: snprintf(s, n, "%.3s $%06X", m, v); break;
  case LONGX: snprintf(s, n, "%.3s $%06X,X", m, v); break;
  case REL8: snprintf(s, n, "%.3s %+d", m, (int8_t)v); break;
  case REL16: snprintf(s, n, "%.3s %+d", m, (int16_t)v); break;
  case BM: snprintf(s, n, "%.3s $%02X,$%02X", m, p[2], p[1]); break;
  }
}

typedef struct { uint32_t s, e; int32_t d; } Run;   /* USA [s, e) equals other [s+d, e+d) */
static int cmp_len(const void *a, const void *b)
{
  const Run *x = a, *y = b;
  uint32_t lx = x->e - x->s, ly = y->e - y->s;
  return (ly > lx) - (ly < lx);
}

int main(int argc, char **argv)
{
  if (argc < 4) {
    fprintf(stderr, "usage: rom_align usa.sfc other.sfc map.txt [--same first-last=other]... [--trace trace.bin report.txt]\n"
                    "       [--addrs list.txt] [--sites sites.txt report.txt] [--c-table out.c name] [--code first last]\n");
    return 2;
  }
  uint32_t nu, no;
  uint8_t *u = load(argv[1], &nu), *o = load(argv[2], &no);

  /* anchors: sequences once in each ROM, matched by merging the sorted lists */
  uint32_t cu, co, *au = unique_k(u, nu, &cu), *ao = unique_k(o, no, &co);
  int32_t *anchor = malloc(nu * sizeof *anchor);   /* USA offset -> other offset, or -1 */
  for (uint32_t i = 0; i < nu; i++) anchor[i] = -1;
  uint32_t x = 0, y = 0, pairs = 0;
  while (x < cu && y < co) {
    int c = memcmp(u + au[x], o + ao[y], K);
    if (c < 0) x++;
    else if (c > 0) y++;
    else { anchor[au[x]] = (int32_t)ao[y]; pairs++; x++; y++; }
  }
  free(au); free(ao);

  /* grow each anchor into its run of equal bytes */
  Run *runs = NULL; uint32_t nr = 0, cap = 0;
  uint32_t last_e = 0; int32_t last_d = INT32_MIN;
  for (uint32_t i = 0; i < nu; i++) {
    if (anchor[i] < 0) continue;
    int32_t d = anchor[i] - (int32_t)i;
    if (d == last_d && i < last_e) continue;            /* inside the run just found */
    uint32_t s = i, e = i;
    while (s > 0 && (int64_t)s - 1 + d >= 0 && u[s - 1] == o[s - 1 + d]) s--;
    while (e < nu && (int64_t)e + d < no && u[e] == o[e + d]) e++;
    if (e - s < MIN_RUN) continue;
    if (nr == cap) { cap = cap ? cap * 2 : 4096; runs = realloc(runs, cap * sizeof *runs); }
    runs[nr++] = (Run){ s, e, d };
    last_e = e; last_d = d;
  }
  free(anchor);

  /* each byte takes the longest run over it */
  qsort(runs, nr, sizeof *runs, cmp_len);
  uint8_t *kind = calloc(nu, 1);
  int32_t *delta = malloc(nu * sizeof *delta);
  for (uint32_t r = 0; r < nr; r++)
    for (uint32_t i = runs[r].s; i < runs[r].e; i++)
      if (!kind[i]) { kind[i] = EQUAL; delta[i] = runs[r].d; }

  /* runs no anchor reaches (filler, repeated bytes): in each stretch left,
   * equal bytes at the delta of either neighbour, or at the same address */
  for (uint32_t i = 0; i < nu;) {
    if (kind[i]) { i++; continue; }
    uint32_t e = i; while (e < nu && !kind[e]) e++;
    int32_t cand[3] = { i > 0 ? delta[i - 1] : 0, e < nu ? delta[e] : 0, 0 };
    for (uint32_t t = i; t < e;) {
      uint32_t best = 0; int32_t bd = 0;
      for (int c = 0; c < 3; c++) {
        int32_t d = cand[c]; uint32_t q = t;
        while (q < e && (int64_t)q + d >= 0 && (int64_t)q + d < no && u[q] == o[q + d]) q++;
        if (q - t > best) { best = q - t; bd = d; }
      }
      if (best >= MIN_RUN) { for (uint32_t q = t; q < t + best; q++) { kind[q] = EQUAL; delta[q] = bd; } t += best; }
      else t++;
    }
    i = e;
  }

  /* the stretches between runs */
  for (uint32_t i = 0; i < nu;) {
    if (kind[i]) { i++; continue; }
    uint32_t e = i; while (e < nu && !kind[e]) e++;
    int left = i > 0, right = e < nu;
    int k = left && right && delta[i - 1] == delta[e] ? SAME : MOVED;
    for (uint32_t t = i; t < e; t++) { kind[t] = (uint8_t)k; delta[t] = k == SAME ? delta[i - 1] : 0; }
    i = e;
  }

  /* a short run at a distance of its own between two that agree is a chance
   * match (repeated values, as in a table of the same word): it takes the
   * distance of its neighbours */
  uint32_t fixed = 0;
  for (int again = 1; again;) {
    again = 0;
    for (uint32_t i = 0; i < nu;) {
      uint32_t e = i + 1;
      while (e < nu && kind[e] == kind[i] && delta[e] == delta[i]) e++;
      if (kind[i] != MOVED && e - i < 64 && i > 0 && e < nu) {
        uint32_t l = i - 1, r = e;
        while (l > 0 && kind[l] == MOVED) l--;
        while (r < nu - 1 && kind[r] == MOVED) r++;
        int32_t d = delta[l];
        if (kind[l] != MOVED && kind[r] != MOVED && delta[r] == d && d != delta[i]) {
          for (uint32_t t = i; t < e; t++) {
            int ok = (int64_t)t + d >= 0 && (int64_t)t + d < no && u[t] == o[t + d];
            kind[t] = ok ? EQUAL : SAME; delta[t] = d;
          }
          fixed++; again = 1;
        }
      }
      i = e;
    }
  }
  /* a stretch with no place whose neighbours now agree is at their distance */
  for (uint32_t i = 0; i < nu;) {
    if (kind[i] != MOVED) { i++; continue; }
    uint32_t e = i; while (e < nu && kind[e] == MOVED) e++;
    if (i > 0 && e < nu && delta[i - 1] == delta[e])
      for (uint32_t t = i; t < e; t++) { kind[t] = SAME; delta[t] = delta[i - 1]; }
    i = e;
  }
  printf("chance matches set right: %u\n", fixed);

  /* --same first-last=other: a stretch no anchor can find, given by hand: the
   * same thing as at `other` in the other ROM (a table whose every entry
   * changed, as the texts' pointers) */
  for (int a = 4; a + 1 < argc; a++) {
    if (strcmp(argv[a], "--same")) continue;
    unsigned first, last, other; uint32_t fo, lo, oo;
    if (sscanf(argv[a + 1], "%x-%x=%x", &first, &last, &other) != 3 || !file_off(first, nu, &fo) ||
        !file_off(last, nu, &lo) || !file_off(other, no, &oo) || lo < fo) {
      fprintf(stderr, "--same %s: give USA first-last=other, SNES addresses in hex\n", argv[a + 1]);
      return 2;
    }
    int32_t d = (int32_t)oo - (int32_t)fo;
    for (uint32_t t = fo; t <= lo; t++) {
      int ok = (int64_t)t + d < no && u[t] == o[t + d];
      kind[t] = ok ? EQUAL : SAME; delta[t] = d;
    }
    printf("same by hand: $%02X:%04X..$%02X:%04X at $%02X:%04X\n", first >> 16, first & 0xFFFF,
           last >> 16, last & 0xFFFF, other >> 16, other & 0xFFFF);
  }

  /* map.txt */
  FILE *f = fopen(argv[3], "w");
  if (!f) { fprintf(stderr, "cannot write %s\n", argv[3]); return 1; }
  fprintf(f, "# USA (first..last)   kind   other (first..last)   bytes\n");
  fprintf(f, "# equal: the same bytes at the other address; same: the same place, other bytes;\n");
  fprintf(f, "# moved: something added or taken out here, no place of its own in the other ROM\n");
  for (uint32_t i = 0; i < nu;) {
    uint32_t e = i + 1;
    while (e < nu && kind[e] == kind[i] && delta[e] == delta[i] && (e & 0x7FFF)) e++;
    if (kind[i] == MOVED)
      fprintf(f, "$%02X:%04X..$%02X:%04X  moved  -                     %u\n",
              snes(i) >> 16, snes(i) & 0xFFFF, snes(e - 1) >> 16, snes(e - 1) & 0xFFFF, e - i);
    else {
      uint32_t a = i + delta[i], b = e - 1 + delta[i];
      fprintf(f, "$%02X:%04X..$%02X:%04X  %-5s  $%02X:%04X..$%02X:%04X  %u\n",
              snes(i) >> 16, snes(i) & 0xFFFF, snes(e - 1) >> 16, snes(e - 1) & 0xFFFF, kKind[kind[i]],
              snes(a) >> 16, snes(a) & 0xFFFF, snes(b) >> 16, snes(b) & 0xFFFF, e - i);
    }
    i = e;
  }
  fclose(f);

  /* the whole ROM, bank by bank */
  printf("%u anchors, %u runs\n", pairs, nr);
  printf("bank   equal   same  moved\n");
  uint32_t tot[4] = { 0 };
  for (uint32_t b = 0; b < nu >> 15; b++) {
    uint32_t c[4] = { 0 };
    for (uint32_t i = b << 15; i < (b + 1) << 15; i++) c[kind[i]]++;
    for (int k = 0; k < 4; k++) tot[k] += c[k];
    printf("$%02X   %5.1f%% %5.1f%% %5.1f%%\n", 0x80 + b, 100.0 * c[EQUAL] / 0x8000, 100.0 * c[SAME] / 0x8000, 100.0 * c[MOVED] / 0x8000);
  }
  printf("all   %5.1f%% %5.1f%% %5.1f%%\n", 100.0 * tot[EQUAL] / nu, 100.0 * tot[SAME] / nu, 100.0 * tot[MOVED] / nu);

  for (int a = 4; a < argc; a++) {
    if (!strcmp(argv[a], "--trace") && a + 2 < argc) {
      uint32_t nt; uint8_t *t = load(argv[a + 1], &nt);
      FILE *r = fopen(argv[a + 2], "w");
      if (!r) { fprintf(stderr, "cannot write %s\n", argv[a + 2]); return 1; }
      uint32_t c[4] = { 0 }, all = 0;
      fprintf(r, "# the bytes the game read, by bank: equal / same / moved\n");
      for (uint32_t b = 0; b < nu >> 15; b++) {
        uint32_t cb[4] = { 0 }, n = 0;
        for (uint32_t i = b << 15; i < (b + 1) << 15 && i < nt; i++) if (t[i]) { cb[kind[i]]++; n++; }
        for (int k = 0; k < 4; k++) c[k] += cb[k];
        all += n;
        if (n) fprintf(r, "$%02X  %6u read: %6u equal  %6u same  %6u moved\n", 0x80 + b, n, cb[EQUAL], cb[SAME], cb[MOVED]);
      }
      fprintf(r, "all  %6u read: %6u equal (%.1f%%)  %6u same (%.1f%%)  %6u moved (%.1f%%)\n", all,
              c[EQUAL], 100.0 * c[EQUAL] / all, c[SAME], 100.0 * c[SAME] / all, c[MOVED], 100.0 * c[MOVED] / all);
      printf("trace: %u bytes read: %u equal, %u same, %u moved\n", all, c[EQUAL], c[SAME], c[MOVED]);
      fprintf(r, "\n# the stretches read that are not equal (USA, kind, bytes read, other)\n");
      for (uint32_t i = 0; i < nu && i < nt;) {
        if (!t[i] || kind[i] == EQUAL) { i++; continue; }
        uint32_t e = i + 1;
        while (e < nu && e < nt && kind[e] == kind[i] && delta[e] == delta[i] && (t[e] || (e + 1 < nt && t[e + 1] && kind[e + 1] == kind[i]))) e++;
        uint32_t n = 0; for (uint32_t q = i; q < e; q++) n += t[q] != 0;
        if (kind[i] == SAME)
          fprintf(r, "$%02X:%04X..$%02X:%04X  same   %5u  $%02X:%04X\n", snes(i) >> 16, snes(i) & 0xFFFF,
                  snes(e - 1) >> 16, snes(e - 1) & 0xFFFF, n, snes(i + delta[i]) >> 16, snes(i + delta[i]) & 0xFFFF);
        else
          fprintf(r, "$%02X:%04X..$%02X:%04X  moved  %5u\n", snes(i) >> 16, snes(i) & 0xFFFF, snes(e - 1) >> 16, snes(e - 1) & 0xFFFF, n);
        i = e;
      }
      fclose(r);
      a += 2;
    } else if (!strcmp(argv[a], "--addrs") && a + 1 < argc) {
      FILE *l = fopen(argv[a + 1], "r");
      if (!l) { fprintf(stderr, "cannot open %s\n", argv[a + 1]); return 1; }
      char line[256]; uint32_t c[4] = { 0 }, bad = 0;
      while (fgets(line, sizeof line, l)) {
        char *p = line; while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '#' || *p == '\n') continue;
        uint32_t addr = 0, off;
        if (*p == '$') { unsigned bk, ad; if (sscanf(p, "$%x:%x", &bk, &ad) == 2) addr = bk << 16 | ad; }
        else addr = (uint32_t)strtoul(p, NULL, 0);
        if (!file_off(addr, nu, &off)) { printf("$%02X:%04X  not ROM\n", addr >> 16, addr & 0xFFFF); bad++; continue; }
        c[kind[off]]++;
        if (kind[off] == MOVED) printf("$%02X:%04X  moved\n", addr >> 16, addr & 0xFFFF);
        else { uint32_t m = snes(off + delta[off]); printf("$%02X:%04X  %-5s  $%02X:%04X\n", addr >> 16, addr & 0xFFFF, kKind[kind[off]], m >> 16, m & 0xFFFF); }
      }
      fclose(l);
      printf("addresses: %u equal, %u same, %u moved, %u not ROM\n", c[EQUAL], c[SAME], c[MOVED], bad);
      a += 1;
    } else if (!strcmp(argv[a], "--code") && a + 2 < argc) {
      /* --code first last [m8] [x8]: the USA code from first to last
       * (65816; the accumulator / index widths followed through REP / SEP,
       * 16 bits unless m8 / x8 say otherwise), each instruction against the
       * same place in the other ROM. Printed: only what really differs (another
       * instruction, another value, an address that is not the same thing's);
       * an address that only moved with what it points to is counted, not
       * printed. Absolute addresses $8000+ are taken in the code's own bank. */
      uint32_t lim[2];
      for (int q = 0; q < 2; q++) {
        const char *p = argv[a + 1 + q]; unsigned bk, ad; uint32_t v;
        if (*p == '$' && sscanf(p, "$%x:%x", &bk, &ad) == 2) v = bk << 16 | ad; else v = (uint32_t)strtoul(p, NULL, 0);
        if (!file_off(v, nu, &lim[q])) { fprintf(stderr, "--code: %s is not ROM\n", p); return 1; }
      }
      int m8 = 0, x8 = 0, used = 2;
      while (a + used + 1 < argc && (!strcmp(argv[a + used + 1], "m8") || !strcmp(argv[a + used + 1], "x8"))) {
        if (argv[a + used + 1][0] == 'm') m8 = 1; else x8 = 1;
        used++;
      }
      int m0 = m8, x0 = x8;
      unsigned total = 0, moved = 0, diff = 0, nowhere = 0;
      for (uint32_t pc = lim[0]; pc <= lim[1] && pc < nu;) {
        uint8_t op = u[pc]; int len = op_len(op, m8, x8);
        char us[48]; op_text(u + pc, len, us, sizeof us);
        uint32_t ua = snes(pc);
        total++;
        if (kind[pc] == MOVED || (int64_t)pc + delta[pc] + 4 > no) {
          printf("$%02X:%04X  %-22s | (no place in the other ROM)\n", ua >> 16, ua & 0xFFFF, us); nowhere++;
        } else {
          uint32_t jo = (uint32_t)((int64_t)pc + delta[pc]), ja = snes(jo);
          const uint8_t *q = o + jo;
          char js[48]; op_text(q, op_len(q[0], m8, x8), js, sizeof js);
          const char *why = NULL;
          uint32_t uv = len == 2 ? u[pc + 1] : len == 3 ? (uint32_t)(u[pc + 1] | u[pc + 2] << 8) : len == 4 ? (uint32_t)(u[pc + 1] | u[pc + 2] << 8 | u[pc + 3] << 16) : 0;
          uint32_t jv = len == 2 ? q[1] : len == 3 ? (uint32_t)(q[1] | q[2] << 8) : len == 4 ? (uint32_t)(q[1] | q[2] << 8 | q[3] << 16) : 0;
          if (q[0] != op) why = "instruction";
          else switch (kMode[op]) {
          case IMP: break;
          case ABS: case ABSX: case ABSY: case ABSI: case ABSIX: case ABSIL: case JABS: case PEA:
          case LONG: case LONGX: case JLONG: {
            if (uv == jv) break;
            uint32_t full = len == 4 ? uv : (uint32_t)(0x80 | pc >> 15) << 16 | uv, uo;
            if (!file_off(full, nu, &uo)) { why = len == 4 ? "address" : "RAM / register address"; break; }
            if (kind[uo] == MOVED) { why = "address (it points to what has no place)"; break; }
            uint32_t to = snes((uint32_t)((int64_t)uo + delta[uo]));
            uint32_t want = len == 4 ? to : (to & 0xFFFF);
            if (len != 4 && (to >> 16) != (ja >> 16)) want = 0x1000000;   /* moved to another bank */
            if ((want & 0xFFFFFF) == jv || (len == 4 && (want & 0x7FFFFF) == (jv & 0x7FFFFF))) moved++; else why = "address";
            break;
          }
          case REL8: case REL16: {
            int32_t uoff = len == 2 ? (int8_t)uv : (int16_t)uv, joff = len == 2 ? (int8_t)jv : (int16_t)jv;
            uint32_t ut = (uint32_t)((int64_t)pc + len + uoff), jt = (uint32_t)((int64_t)jo + len + joff);
            if (uoff == joff && ut < nu && delta[ut] == delta[pc]) break;   /* (data read as code: a target off the ROM) */
            if (ut < nu && kind[ut] != MOVED && (uint32_t)((int64_t)ut + delta[ut]) == jt) moved++; else why = "branch";
            break;
          }
          default: if (uv != jv) why = "value";
          }
          if (why) {
            printf("$%02X:%04X  %-22s | $%02X:%04X  %-22s %s\n", ua >> 16, ua & 0xFFFF, us, ja >> 16, ja & 0xFFFF, js, why);
            diff++;
          }
        }
        if (op == 0xC2) { if (u[pc + 1] & 0x20) m8 = 0; if (u[pc + 1] & 0x10) x8 = 0; }
        if (op == 0xE2) { if (u[pc + 1] & 0x20) m8 = 1; if (u[pc + 1] & 0x10) x8 = 1; }
        if (op == 0x60 || op == 0x6B || op == 0x40 || op == 0x4C || op == 0x5C || op == 0x80 || op == 0x82 ||
            op == 0x6C || op == 0x7C || op == 0xDC) { m8 = m0; x8 = x0; }
        pc += (uint32_t)len;
      }
      printf("code: %u instructions: %u differ, %u moved with what they point to, %u with no place\n", total, diff, moved, nowhere);
      a += used;
    } else if (!strcmp(argv[a], "--translate") && a + 2 < argc) {
      /* lines "where<TAB>offset" of the first ROM -> the same with the offset
       * in the second ROM ("-" where it has no place); to compare what two
       * runs read, each with its own ROM */
      FILE *l = fopen(argv[a + 1], "r"), *r = fopen(argv[a + 2], "w");
      if (!l || !r) { fprintf(stderr, "cannot open %s / %s\n", argv[a + 1], argv[a + 2]); return 1; }
      char line[256];
      while (fgets(line, sizeof line, l)) {
        char *tab = strchr(line, '\t'); if (!tab) continue;
        *tab = 0; uint32_t off = (uint32_t)strtoul(tab + 1, NULL, 16);
        if (off >= nu || kind[off] == MOVED) fprintf(r, "%s\t-\n", line);
        else fprintf(r, "%s\t%06X\n", line, off + delta[off]);
      }
      fclose(l); fclose(r);
      a += 2;
    } else if (!strcmp(argv[a], "--c-table") && a + 2 < argc) {
      /* the map as C: each USA file offset where the distance changes, and
       * the distance from there on (a stretch with no place keeps the one
       * before it) */
      FILE *c = fopen(argv[a + 1], "w");
      if (!c) { fprintf(stderr, "cannot write %s\n", argv[a + 1]); return 1; }
      fprintf(c, "/* generated by tools/rom_align.c: where each USA ROM byte is in this version.\n"
                 " * { USA file offset from which on, distance to add } */\n");
      fprintf(c, "static const HmRomShift %s[] = {\n", argv[a + 2]);
      int32_t cur = INT32_MIN; uint32_t n = 0;
      for (uint32_t i = 0; i < nu; i++) {
        int32_t d = kind[i] == MOVED ? cur : delta[i];
        if (d == INT32_MIN) d = 0;
        if (d == cur) continue;
        fprintf(c, "  { 0x%06X, %6d },%s", i, d, ++n % 3 ? "" : "\n");
        cur = d;
      }
      fprintf(c, "%s};\nstatic const unsigned %s_count = %u;\n", n % 3 ? "\n" : "", argv[a + 2], n);
      fclose(c);
      printf("c-table: %u entries\n", n);
      a += 2;
    } else if (!strcmp(argv[a], "--sites") && a + 2 < argc) {
      /* lines "where<TAB>offset" (hex file offset of a ROM byte read there):
       * per place in the source, how its reads fare in the other ROM */
      FILE *l = fopen(argv[a + 1], "r"), *r = fopen(argv[a + 2], "w");
      if (!l || !r) { fprintf(stderr, "cannot open %s / %s\n", argv[a + 1], argv[a + 2]); return 1; }
      typedef struct { char where[96]; uint32_t n[5], first_bad; } Site;   /* n: here, shifted, same, moved, all */
      Site *s = NULL; int ns = 0, cs = 0;
      char line[256];
      int k = -1;
      while (fgets(line, sizeof line, l)) {
        char *tab = strchr(line, '\t'), *end; if (!tab) continue;
        *tab = 0; uint32_t off = (uint32_t)strtoul(tab + 1, &end, 16), last = off;
        if (*end == '-') last = (uint32_t)strtoul(end + 1, NULL, 16);   /* a run of bytes: first-last */
        if (k < 0 || strcmp(s[k].where, line)) {                       /* (the lines come by place) */
          k = 0; while (k < ns && strcmp(s[k].where, line)) k++;
          if (k == ns) {
            if (ns == cs) { cs = cs ? cs * 2 : 256; s = realloc(s, cs * sizeof *s); }
            memset(&s[ns], 0, sizeof *s); snprintf(s[ns].where, sizeof s[ns].where, "%s", line); s[ns].first_bad = UINT32_MAX; ns++;
          }
        }
        for (; off <= last && off < nu; off++) {
          int what = kind[off] == EQUAL ? (delta[off] ? 1 : 0) : kind[off] == SAME ? 2 : 3;
          s[k].n[what]++; s[k].n[4]++;
          if (what && off < s[k].first_bad) s[k].first_bad = off;
        }
      }
      fclose(l);
      int bad = 0;
      fprintf(r, "# per place in the source: ROM bytes read there, and how many are in the other ROM\n");
      fprintf(r, "# here = equal at the same address, shifted = equal at another address, same = same place other bytes, moved = no place\n");
      fprintf(r, "# where                                   read   here shifted   same  moved  first not here (USA -> other)\n");
      for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k < ns; k++) {
          int ok = s[k].n[0] == s[k].n[4];
          if (pass == 0 ? ok : !ok) continue;
          if (!ok) bad++;
          fprintf(r, "%-40s %6u %6u %7u %6u %6u", s[k].where, s[k].n[4], s[k].n[0], s[k].n[1], s[k].n[2], s[k].n[3]);
          if (!ok) {
            uint32_t o = s[k].first_bad;
            if (kind[o] == MOVED) fprintf(r, "  $%02X:%04X -> -", snes(o) >> 16, snes(o) & 0xFFFF);
            else fprintf(r, "  $%02X:%04X -> $%02X:%04X", snes(o) >> 16, snes(o) & 0xFFFF, snes(o + delta[o]) >> 16, snes(o + delta[o]) & 0xFFFF);
          }
          fprintf(r, "\n");
        }
      fclose(r);
      printf("sites: %d places read the ROM, %d of them read something not at the same address\n", ns, bad);
      a += 2;
    }
  }
  return 0;
}
