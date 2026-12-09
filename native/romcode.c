/*
 * romcode.c — code mods: the ROM's own 65816 code, run where a mod changed it.
 *
 * The game here is C (src/): it reads the ROM's data, never its code. A
 * mod's patch that changes the code (a bug-fix patch, a gameplay hack)
 * would do nothing, or worse, half of it would: its data changes show,
 * its code changes don't, and the two don't fit.
 *
 * So, when the mods the player turned on are applied (modpack.c), this
 * compares the patched ROM with the original: each decompiled routine's
 * code (routines.inc: every routine's address and entry widths) is
 * followed through the original ROM, instruction by instruction (its
 * branches, and the routines of its own it calls that have no C of their
 * own), and if a byte it runs is different in the patched ROM, the
 * routine is marked. The C of a marked routine starts with HM_ROM_ENTRY
 * (hm_decomp.h): instead of the C, the ROM's code runs here, in a 65816
 * interpreter, on the same WRAM and the same chips (hm_bus_rd8 /
 * hm_bus_wr8), from the routine's start to its return; when it waits for
 * the next frame the NMI comes as in the C (hm_nmi). What it calls runs
 * as C where the C can take the call (a routine no mod changed: "Back to
 * the C" below), so the native build's hooks there still work, and here
 * otherwise. The routines no mod changed run as C, as always.
 *
 * With no mod, or mods that change only data (pictures, text, maps), no
 * routine is marked, g_hm_rom_dirty stays NULL and nothing here runs.
 *
 * What a marked routine's own C did beyond the game (the improvements'
 * hooks in its body) is done here at the same places in the ROM's code:
 * around a call (kAround), on a jump (kNotTaken: Endless), and at places
 * checked against the patched ROM (kAt: the crop bag, walking through the
 * crops, one seed at a time, in Intuitive Ranch Master's code too).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hm_decomp.h"
#include "romcode.h"
#include "native.h"
#include "hm_ram.h"

const uint8_t *g_hm_rom_dirty;
static uint8_t *s_dirty;
static uint8_t *s_ram;
static int s_marked;

/* ── The routines ─────────────────────────────────────────────────────── */
typedef void Fn(uint8_t *ram, HmRegs *r);
#define ROUTINE(pc, m, x, kind, fn) Fn fn;
#include "routines.inc"
#undef ROUTINE
typedef struct Entry { uint32_t pc; uint8_t m, x, kind; Fn *fn; } Entry;
enum { K_JSR = 1, K_RTI = 2, K_LOOP = 4, K_SHARED = 8 };
static const Entry kEntries[] = {
#define ROUTINE(pc, m, x, kind, fn) { pc, m, x, kind, fn },
#include "routines.inc"
#undef ROUTINE
};
enum { N_ENTRIES = sizeof kEntries / sizeof kEntries[0] };

static const Entry *entry_at(uint32_t pc24)
{
  pc24 |= 0x800000;
  int lo = 0, hi = N_ENTRIES - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (kEntries[mid].pc == pc24) return &kEntries[mid];
    if (kEntries[mid].pc < pc24) lo = mid + 1; else hi = mid - 1;
  }
  return NULL;
}

/* where the game's loops go on (main.c's routine_at): a marked routine
 * that goes into the loops stops when it jumps to one, as its C does */
static const uint32_t kLoops[] = {
  0x82D75E, 0x82D80D, 0x82D93F, 0x82E0EB, 0x82D871, 0x82E1F1, 0x82E337, 0x82D1C0,
  0x82D347, 0x82D3C7, 0x82D6C9, 0x82E7F9, 0x82E7E9, 0x808083, 0x82E80C, 0x82E95F,
  0x8080ED, 0x80815F, 0x8081D2, 0x808254, 0x8082C6, 0x808338, 0x8083AE,
};
static bool is_loop(uint32_t pc24)
{
  pc24 |= 0x800000;
  for (size_t i = 0; i < sizeof kLoops / sizeof kLoops[0]; i++) if (kLoops[i] == pc24) return true;
  return false;
}

/* ── The 65816 ────────────────────────────────────────────────────────── */
typedef struct Cpu {
  uint16_t a, x, y, s, d, pc;
  uint8_t db, pb;
  uint8_t n, v, m, xf, dm, i, z, c;   /* the flags, 0 or 1 (native mode only) */
  uint32_t lda_ea;                    /* the last LDA's address, for the NMI wait */
  uint16_t lda_pc;
  long since_nmi;
} Cpu;

/* the registers of the C that called the routine running here: while the
 * game waits for the sound chip, the native build draws a lag frame with
 * the NMI on those (main.c, lag_frame), so they must have the stack as it
 * is now, not as it was when the routine started */
static HmRegs *s_caller;
static uint16_t *s_live_s;
static uint8_t rd(uint32_t a)
{
  a &= 0xFFFFFF;
  if (s_caller && hm_is_apu_port(a)) s_caller->s = *s_live_s;
  return hm_bus_rd8(s_ram, a);
}
static void wr(uint32_t a, uint8_t v) { hm_bus_wr8(s_ram, a & 0xFFFFFF, v); }
static uint16_t rd16(uint32_t a) { return (uint16_t)(rd(a) | rd(a + 1) << 8); }

static uint8_t f8(Cpu *c) { uint8_t v = rd((uint32_t)c->pb << 16 | c->pc); c->pc++; return v; }
static uint16_t f16(Cpu *c) { uint16_t v = f8(c); return (uint16_t)(v | f8(c) << 8); }
static uint32_t f24(Cpu *c) { uint32_t v = f16(c); return v | (uint32_t)f8(c) << 16; }

static void push8(Cpu *c, uint8_t v) { wr(c->s, v); c->s--; }
static void push16(Cpu *c, uint16_t v) { push8(c, (uint8_t)(v >> 8)); push8(c, (uint8_t)v); }
static uint8_t pull8(Cpu *c) { c->s++; return rd(c->s); }
static uint16_t pull16(Cpu *c) { uint16_t lo = pull8(c); return (uint16_t)(lo | pull8(c) << 8); }

static uint8_t pbyte(const Cpu *c)
{
  return (uint8_t)(c->n << 7 | c->v << 6 | c->m << 5 | c->xf << 4 | c->dm << 3 | c->i << 2 | c->z << 1 | c->c);
}
static void set_p(Cpu *c, uint8_t p)
{
  c->n = p >> 7 & 1; c->v = p >> 6 & 1; c->m = p >> 5 & 1; c->xf = p >> 4 & 1;
  c->dm = p >> 3 & 1; c->i = p >> 2 & 1; c->z = p >> 1 & 1; c->c = p & 1;
  if (c->xf) { c->x &= 0xFF; c->y &= 0xFF; }
}
static void nz8(Cpu *c, uint8_t v) { c->n = v >> 7; c->z = v == 0; }
static void nz16(Cpu *c, uint16_t v) { c->n = v >> 15; c->z = v == 0; }
static void nzw(Cpu *c, uint16_t v, int narrow) { if (narrow) nz8(c, (uint8_t)v); else nz16(c, v); }

/* addressing modes: the effective address (24-bit) */
static uint32_t a_dp(Cpu *c) { return (uint16_t)(c->d + f8(c)); }
static uint32_t a_dpx(Cpu *c) { return (uint16_t)(c->d + f8(c) + c->x); }
static uint32_t a_dpy(Cpu *c) { return (uint16_t)(c->d + f8(c) + c->y); }
static uint32_t a_ind(Cpu *c) { uint32_t p = a_dp(c); return (uint32_t)c->db << 16 | rd16(p); }
static uint32_t a_indl(Cpu *c) { uint32_t p = a_dp(c); return rd16(p) | (uint32_t)rd((uint16_t)(p + 2)) << 16; }
static uint32_t a_indx(Cpu *c) { uint32_t p = a_dpx(c); return (uint32_t)c->db << 16 | rd16(p); }
static uint32_t a_indy(Cpu *c) { uint32_t p = a_dp(c); return (((uint32_t)c->db << 16 | rd16(p)) + c->y) & 0xFFFFFF; }
static uint32_t a_indly(Cpu *c) { return (a_indl(c) + c->y) & 0xFFFFFF; }
static uint32_t a_abs(Cpu *c) { return (uint32_t)c->db << 16 | f16(c); }
static uint32_t a_absx(Cpu *c) { return (a_abs(c) + c->x) & 0xFFFFFF; }
static uint32_t a_absy(Cpu *c) { return (a_abs(c) + c->y) & 0xFFFFFF; }
static uint32_t a_long(Cpu *c) { return f24(c); }
static uint32_t a_longx(Cpu *c) { return (f24(c) + c->x) & 0xFFFFFF; }
static uint32_t a_sr(Cpu *c) { return (uint16_t)(c->s + f8(c)); }
static uint32_t a_sry(Cpu *c) { uint32_t p = a_sr(c); return (((uint32_t)c->db << 16 | rd16(p)) + c->y) & 0xFFFFFF; }

/* the "group one" instructions (ORA AND EOR ADC STA LDA CMP SBC): their
 * mode is the opcode's low five bits */
static bool g1_mode(uint8_t mode)
{
  switch (mode) {
  case 0x01: case 0x03: case 0x05: case 0x07: case 0x09: case 0x0D: case 0x0F:
  case 0x11: case 0x12: case 0x13: case 0x15: case 0x17: case 0x19: case 0x1D: case 0x1F: return true;
  }
  return false;
}
static uint32_t g1_ea(Cpu *c, uint8_t mode)
{
  switch (mode) {
  case 0x01: return a_indx(c);
  case 0x03: return a_sr(c);
  case 0x05: return a_dp(c);
  case 0x07: return a_indl(c);
  case 0x0D: return a_abs(c);
  case 0x0F: return a_long(c);
  case 0x11: return a_indy(c);
  case 0x12: return a_ind(c);
  case 0x13: return a_sry(c);
  case 0x15: return a_dpx(c);
  case 0x17: return a_indly(c);
  case 0x19: return a_absy(c);
  case 0x1D: return a_absx(c);
  default:   return a_longx(c);
  }
}

static uint16_t ldm(Cpu *c, uint32_t ea) { return c->m ? rd(ea) : rd16(ea); }
static void stm(Cpu *c, uint32_t ea, uint16_t v) { wr(ea, (uint8_t)v); if (!c->m) wr(ea + 1, (uint8_t)(v >> 8)); }
static uint16_t ldx(Cpu *c, uint32_t ea) { return c->xf ? rd(ea) : rd16(ea); }
static void stx(Cpu *c, uint32_t ea, uint16_t v) { wr(ea, (uint8_t)v); if (!c->xf) wr(ea + 1, (uint8_t)(v >> 8)); }
static uint16_t imm_m(Cpu *c) { return c->m ? f8(c) : f16(c); }
static uint16_t imm_x(Cpu *c) { return c->xf ? f8(c) : f16(c); }

static void set_a(Cpu *c, uint16_t v)
{
  if (c->m) { c->a = (uint16_t)((c->a & 0xFF00) | (v & 0xFF)); nz8(c, (uint8_t)v); }
  else { c->a = v; nz16(c, v); }
}
static void compare(Cpu *c, uint16_t reg, uint16_t v, int narrow)
{
  if (narrow) { reg &= 0xFF; v &= 0xFF; }
  c->c = reg >= v;
  nzw(c, (uint16_t)(reg - v), narrow);
}

static void adc(Cpu *c, uint16_t value)
{
  int r;
  if (c->m) {
    uint8_t v = (uint8_t)value;
    if (c->dm) {
      r = (c->a & 0xF) + (v & 0xF) + c->c;
      if (r > 0x9) r = ((r + 0x6) & 0xF) + 0x10;
      r = (c->a & 0xF0) + (v & 0xF0) + r;
    } else r = (c->a & 0xFF) + v + c->c;
    c->v = (c->a & 0x80) == (v & 0x80) && (v & 0x80) != (r & 0x80);
    if (c->dm && r > 0x9F) r += 0x60;
    c->c = r > 0xFF;
    c->a = (uint16_t)((c->a & 0xFF00) | (r & 0xFF));
    nz8(c, (uint8_t)r);
  } else {
    uint16_t v = value;
    if (c->dm) {
      r = (c->a & 0xF) + (v & 0xF) + c->c;
      if (r > 0x9) r = ((r + 0x6) & 0xF) + 0x10;
      r = (c->a & 0xF0) + (v & 0xF0) + r;
      if (r > 0x9F) r = ((r + 0x60) & 0xFF) + 0x100;
      r = (c->a & 0xF00) + (v & 0xF00) + r;
      if (r > 0x9FF) r = ((r + 0x600) & 0xFFF) + 0x1000;
      r = (c->a & 0xF000) + (v & 0xF000) + r;
    } else r = c->a + v + c->c;
    c->v = (c->a & 0x8000) == (v & 0x8000) && (v & 0x8000) != (r & 0x8000);
    if (c->dm && r > 0x9FFF) r += 0x6000;
    c->c = r > 0xFFFF;
    c->a = (uint16_t)r;
    nz16(c, c->a);
  }
}
static void sbc(Cpu *c, uint16_t value)
{
  int r;
  if (c->m) {
    uint8_t v = (uint8_t)(value ^ 0xFF);
    if (c->dm) {
      r = (c->a & 0xF) + (v & 0xF) + c->c;
      if (r < 0x10) r = (r - 0x6) & ((r - 0x6 < 0) ? 0xF : 0x1F);
      r = (c->a & 0xF0) + (v & 0xF0) + r;
    } else r = (c->a & 0xFF) + v + c->c;
    c->v = (c->a & 0x80) == (v & 0x80) && (v & 0x80) != (r & 0x80);
    if (c->dm && r < 0x100) r -= 0x60;
    c->c = r > 0xFF;
    c->a = (uint16_t)((c->a & 0xFF00) | (r & 0xFF));
    nz8(c, (uint8_t)r);
  } else {
    uint16_t v = (uint16_t)(value ^ 0xFFFF);
    if (c->dm) {
      r = (c->a & 0xF) + (v & 0xF) + c->c;
      if (r < 0x10) r = (r - 0x6) & ((r - 0x6 < 0) ? 0xF : 0x1F);
      r = (c->a & 0xF0) + (v & 0xF0) + r;
      if (r < 0x100) r = (r - 0x60) & ((r - 0x60 < 0) ? 0xFF : 0x1FF);
      r = (c->a & 0xF00) + (v & 0xF00) + r;
      if (r < 0x1000) r = (r - 0x600) & ((r - 0x600 < 0) ? 0xFFF : 0x1FFF);
      r = (c->a & 0xF000) + (v & 0xF000) + r;
    } else r = c->a + v + c->c;
    c->v = (c->a & 0x8000) == (v & 0x8000) && (v & 0x8000) != (r & 0x8000);
    if (c->dm && r < 0x10000) r -= 0x6000;
    c->c = r > 0xFFFF;
    c->a = (uint16_t)r;
    nz16(c, c->a);
  }
}

/* the read-modify-write instructions, on a value of the accumulator's width */
enum { R_ASL, R_ROL, R_LSR, R_ROR, R_INC, R_DEC };
static uint16_t rmw_op(Cpu *c, int op, uint16_t v)
{
  uint16_t top = c->m ? 0x80 : 0x8000, mask = c->m ? 0xFF : 0xFFFF;
  uint8_t carry = c->c;
  switch (op) {
  case R_ASL: c->c = (v & top) != 0; v = (uint16_t)(v << 1); break;
  case R_ROL: c->c = (v & top) != 0; v = (uint16_t)(v << 1 | carry); break;
  case R_LSR: c->c = v & 1; v = (uint16_t)((v & mask) >> 1); break;
  case R_ROR: c->c = v & 1; v = (uint16_t)((v & mask) >> 1 | (carry ? top : 0)); break;
  case R_INC: v++; break;
  case R_DEC: v--; break;
  }
  v &= mask;
  nzw(c, v, c->m);
  return v;
}
static void rmw_mem(Cpu *c, uint32_t ea, int op) { stm(c, ea, rmw_op(c, op, ldm(c, ea))); }
static void rmw_a(Cpu *c, int op)
{
  if (c->m) c->a = (uint16_t)((c->a & 0xFF00) | rmw_op(c, op, c->a & 0xFF));
  else c->a = rmw_op(c, op, c->a);
}
static void bit(Cpu *c, uint16_t v, bool imm)
{
  if (c->m) v &= 0xFF;
  c->z = (c->a & v & (c->m ? 0xFF : 0xFFFF)) == 0;
  if (!imm) {
    c->n = c->m ? v >> 7 & 1 : v >> 15 & 1;
    c->v = c->m ? v >> 6 & 1 : v >> 14 & 1;
  }
}
static void tsb(Cpu *c, uint32_t ea, bool set)
{
  uint16_t v = ldm(c, ea), a = c->m ? (c->a & 0xFF) : c->a;
  c->z = (v & a) == 0;
  stm(c, ea, set ? (uint16_t)(v | a) : (uint16_t)(v & ~a));
}
static void set_x(Cpu *c, uint16_t *reg, uint16_t v)
{
  *reg = c->xf ? (uint16_t)(v & 0xFF) : v;
  nzw(c, *reg, c->xf);
}

/* the NMI, as the game's wait loops get it in the C (hm_nmi): the frame's
 * end runs (drawing, the pads, the sound), then the game's NMI handler */
static void nmi_at(Cpu *c, uint16_t pc)
{
  HmRegs r = { 0 };
  r.a = c->a; r.x = c->x; r.y = c->y; r.c = c->c; r.n = c->n;
  r.db = c->db; r.d = c->d; r.s = c->s; r.pb = c->pb; r.p = pbyte(c);
  hm_nmi(s_ram, &r, pc, pbyte(c));
  c->s = r.s;
  c->since_nmi = 0;
}

/* tests (HM_ROMCODE_LOG): the last instructions run, told when something goes wrong */
enum { RING = 64 };
static uint32_t s_ring[RING];
static unsigned s_ring_at;
static uint32_t s_cur_routine;
static void tell_ring(void)
{
  if (!getenv("HM_ROMCODE_LOG")) return;
  fprintf(stderr, "romcode: in $%06X, the last instructions:", (unsigned)s_cur_routine);
  for (unsigned i = 0; i < RING; i++) {
    uint32_t v = s_ring[(s_ring_at + i) % RING];
    if (v) fprintf(stderr, " %06X", (unsigned)v);
  }
  fprintf(stderr, "\n");
}

/* ── Back to the C ─────────────────────────────────────────────────────
 * The ROM's code here calls (or jumps to) the game's routines. One that no
 * mod changed has its C, which is that same code, and which does what the
 * native build adds to the game there (the improvements' hooks: the
 * suitors' and the goddess's lines, their pictures...): when its C can
 * take the call it runs as C, and only the code the mods changed runs
 * here. Its C can when the routine is entered with the widths (m, x) its C
 * is written for, it returns to its caller in the ordinary way (not the
 * game's loops, not an interrupt), and the code it returns to goes on in
 * known widths: the C keeps the registers, the carry and the stack as the
 * code does, not the widths, so either those the routine returns with are
 * known (exit_widths, read from its code), or the code it returns to sets
 * them before it needs them (sets_widths), or it returns to the C. Z and N
 * are those of A, as the routines end (LDA #result; RTL).
 * HM_ROMCODE_MIX=0 (tests): everything a changed routine calls runs here. */
static bool s_mixed;
static int exit_widths(uint32_t pc24, int m, int x);
static bool sets_widths(uint32_t pc24, int budget, int km, int kx, bool entry);
enum { W_ANY = -1 };                                /* the widths don't matter */
/* the routine at pc24, when its C can take it: `own` when its return is
 * that of the routine running here (back to the C), otherwise its return
 * address is on the top of the stack */
static const Entry *c_callee(const Cpu *c, uint32_t pc24, bool own, int *widths)
{
  if (!s_mixed) return NULL;
  const Entry *e = entry_at(pc24);
  if (!e || (e->kind & (K_RTI | K_LOOP | K_SHARED)) || hm_rom_is_dirty(e->pc)) return NULL;
  if ((e->m != c->m || e->x != c->xf) && !sets_widths(e->pc, 16, 0, 0, true)) {
    static uint8_t told[N_ENTRIES];
    if (!told[e - kEntries] && getenv("HM_ROMCODE_LOG") && (told[e - kEntries] = 1))
      fprintf(stderr, "romcode: $%06X runs here (called in widths m%d x%d, its C is for m%d x%d)\n",
              (unsigned)e->pc, c->m, c->xf, e->m, e->x);
    return NULL;
  }
  int w = exit_widths(e->pc, c->m, c->xf);
  if (w < 0) {
    uint32_t back = (uint16_t)(rd16((uint16_t)(c->s + 1)) + 1);
    back |= (uint32_t)((e->kind & K_JSR) ? c->pb : rd((uint16_t)(c->s + 3))) << 16;
    if (!own && !sets_widths(back, 16, 0, 0, false)) {
      static uint8_t told[N_ENTRIES];
      if (!told[e - kEntries] && getenv("HM_ROMCODE_LOG") && (told[e - kEntries] = 1))
        fprintf(stderr, "romcode: $%06X runs here (the widths it returns with are not known)\n", (unsigned)e->pc);
      return NULL;
    }
    w = W_ANY;
  }
  *widths = w;
  return e;
}
/* the C runs on the registers of the C that called hm_rom_run: they are
 * the live ones while it runs (a lag frame's NMI uses them, main.c) */
static void call_c(Cpu *c, const Entry *e, int widths)
{
  HmRegs *r = s_caller;
  uint8_t pb = r->pb, p = r->p, n = c->n;
  r->a = c->a; r->x = c->x; r->y = c->y; r->c = c->c; r->n = c->n;
  r->db = c->db; r->d = c->d; r->s = c->s; r->pb = c->pb; r->p = pbyte(c);
  e->fn(s_ram, r);
  c->a = r->a; c->x = r->x; c->y = r->y; c->c = r->c & 1;
  c->db = r->db; c->d = r->d; c->s = r->s;
  if (widths != W_ANY) {
    c->m = (uint8_t)(widths >> 1); c->xf = widths & 1;
    if (c->xf) { c->x &= 0xFF; c->y &= 0xFF; }
  }
  nzw(c, c->a, c->m);
  if (r->n != n) c->n = r->n & 1;                   /* the few that give their N */
  c->lda_ea = 0xFFFFFFFF;
  r->pb = pb; r->p = p;
}
/* its return: RTS or RTL, as the routine returns; true when that is the
 * return of the routine running here (back to the C that called it) */
static bool own_return(const Cpu *c, uint8_t kind, uint16_t s0)
{
  return !(kind & K_RTI) && (int16_t)(c->s - s0) >= 0;
}
static void around_return(const Cpu *c);
static bool ret(Cpu *c, uint8_t kind, uint16_t s0, bool rtl)
{
  if (own_return(c, kind, s0)) return true;
  c->pc = (uint16_t)(pull16(c) + 1);
  if (rtl) c->pb = pull8(c);
  around_return(c);
  return false;
}
/* after a JSR / JSL: when the routine called can run as C, it does, and
 * the code goes on after the call */
static void called(Cpu *c)
{
  int w;
  const Entry *e = c_callee(c, (uint32_t)c->pb << 16 | c->pc, false, &w);
  if (!e) return;
  call_c(c, e, w);
  c->pc = (uint16_t)(pull16(c) + 1);
  if (!(e->kind & K_JSR)) c->pb = pull8(c);
  around_return(c);
}

/* ── The host's hooks around a call ────────────────────────────────────
 * The C has the native build's hooks around some of its calls (hm_decomp.h:
 * the suitors' and the Goddess's lend the wife's flags to the routine
 * called, and take them back after). Where a mod changed the routine that
 * makes the call, its code runs here and makes the call itself: the hooks
 * come here, around that call (it is at the same place in the mods known;
 * the routine called may be changed too). */
static void hook_night(uint8_t *ram, bool done) { if (g_hm_night_wife) g_hm_night_wife(ram, done); }
static void hook_cows(uint8_t *ram, bool done) { if (g_hm_night_cows) g_hm_night_cows(ram, done); }
static void hook_map(uint8_t *ram, bool done) { if (g_hm_map_events) g_hm_map_events(ram, done); }
static const struct { uint32_t at; void (*fn)(uint8_t *ram, bool done); } kAround[] = {
  { 0x8283A0, hook_cows },           /* NightReset: JSL CowFeedingAndStatus (src/day.c) */
  { 0x8283AC, hook_night },          /* NightReset: JSL WifePregnancyAndChildren (src/day.c) */
  { 0x83CAA5, hook_map },            /* StartMapEvents: JSR ($CAA9,X), the map's events (src/mapevents.c) */
};
enum { AROUND_MAX = 8 };
static struct { uint16_t s; void (*fn)(uint8_t *ram, bool done); } s_around[AROUND_MAX];
static int s_arounds;
/* a call made at24, with the stack at s before it */
static void around_call(uint32_t at24, uint16_t s)
{
  at24 |= 0x800000;
  for (size_t i = 0; i < sizeof kAround / sizeof kAround[0]; i++)
    if (kAround[i].at == at24 && s_arounds < AROUND_MAX) {
      kAround[i].fn(s_ram, false);
      s_around[s_arounds].s = s; s_around[s_arounds].fn = kAround[i].fn; s_arounds++;
    }
}
/* after a return: the calls it ends (or the stack is past) get theirs */
static void around_return(const Cpu *c)
{
  while (s_arounds && (int16_t)(c->s - s_around[s_arounds - 1].s) >= 0) {
    s_arounds--;
    s_around[s_arounds].fn(s_ram, true);
  }
}

/* and the C's own conditions on a jump, the same way: Endless (g_hm_no_ending)
 * keeps the house's events from jumping to the ending (src/mapevents.c) */
static bool endless(void) { return g_hm_no_ending; }
static const struct { uint32_t at; bool (*fn)(void); } kNotTaken[] = {
  { 0x83DEEF, endless },             /* MapEvent_PlayerHouse: JMP StartEnding */
};
static bool not_taken(uint32_t at24)
{
  at24 |= 0x800000;
  for (size_t i = 0; i < sizeof kNotTaken / sizeof kNotTaken[0]; i++)
    if (kNotTaken[i].at == at24) return kNotTaken[i].fn();
  return false;
}

/* ── The improvements inside a changed routine ─────────────────────────
 * Some improvements live in the C of a routine a mod changes (src/items.c,
 * src/toolused.c): while the mod's code runs instead, they come here, at
 * the same places in its code. Each place is checked against the patched
 * ROM when the mods are applied (its bytes must be the ones expected: the
 * original's, or Intuitive Ranch Master 2.6.1's, which rewrote the seeds),
 * so another mod's code there is left alone.
 *   PutItemDown ($81:8000): walking through the crops (the tile in front
 *   where A looked) and the crop bag (taking an item out of it: nothing on
 *   the map, no sound), as src/items.c.
 *   The seeds ($82:9999...$82:9B61): one seed at a time, as
 *   src/toolused.c: only the tile in front is checked (PreCheckToolSuccess
 *   instead of the square's tile), the mod's code sows it, and the seed is
 *   counted here (the bag and the stamina at the 9th).
 * They are at the original's places too, so the original ROM's code run
 * here (the tests: HM_ROMCODE_ALL) does what the C does with them. */
static bool s_sown;
static void as_c(Cpu *c, uint16_t bag, uint16_t ret_stamina)
{
  HmRegs *r = s_caller;
  uint8_t pb = r->pb, p = r->p;
  r->a = c->a; r->x = c->x; r->y = c->y; r->c = c->c; r->n = c->n;
  r->db = c->db; r->d = c->d; r->s = c->s; r->pb = c->pb; r->p = pbyte(c);
  hm_SowOneDone(s_ram, r, bag, ret_stamina, s_sown);
  c->a = r->a; c->x = r->x; c->y = r->y; c->c = r->c & 1;
  c->db = r->db; c->d = r->d; c->s = r->s;
  nzw(c, c->a, c->m);
  c->lda_ea = 0xFFFFFFFF;
  r->pb = pb; r->p = p;
}
static bool hook_crops(Cpu *c, uint16_t to, uint16_t u)
{
  (void)u;
  if (!g_hm_crops_passable) return false;
  c->a = 0; c->x = 7; c->y = 7;                     /* LDA #0; LDX #7; LDY #7 instead (16 bits) */
  c->pc = to;
  return true;
}
static bool hook_bag(Cpu *c, uint16_t to, uint16_t u)
{
  (void)u;
  if (!g_hm_bag_take) return false;
  g_hm_bag_take = 0;
  c->pc = to;                                       /* its RTL */
  return true;
}
static bool hook_front(Cpu *c, uint16_t to, uint16_t u)
{
  (void)u;
  if (!g_hm_single_seed) return false;
  uint16_t at = c->pc, s = c->s;                    /* JSR PreCheckToolSuccess instead */
  push16(c, (uint16_t)(at + 2));
  c->pc = to;
  around_call((uint32_t)c->pb << 16 | at, s);
  called(c);
  return true;
}
static bool hook_sown(Cpu *c, uint16_t to, uint16_t u)
{
  (void)to; (void)u;
  s_sown = !c->z;                                    /* the BEQ / BNE after the check */
  return false;
}
static bool hook_seed(Cpu *c, uint16_t to, uint16_t bag)
{
  if (!g_hm_single_seed) return false;
  as_c(c, bag, (uint16_t)(to - 1));                  /* ChangeStamina's return: the RTS - 1 */
  c->pc = to;                                        /* its RTS */
  return true;
}
#define B(...) { __VA_ARGS__ }
static const struct AtHook {
  uint32_t at, check;                                /* the place; where its bytes start */
  uint8_t want[12], n;
  bool (*fn)(Cpu *c, uint16_t to, uint16_t arg);
  uint16_t to, arg;
  uint8_t to_op;                                     /* the opcode at `to` (0: not checked) */
  bool irm;                                          /* Intuitive Ranch Master 2.6.1's own code */
} kAt[] = {
  { 0x81803A, 0x818038, B(0xC2,0x30,0xA9,0x01,0x00,0xA2,0x00,0x00,0xA0,0x00,0x00,0x22), 12, hook_crops, 0x8043, 0, 0x22 },
  { 0x818047, 0x818043, B(0x22,0x4E,0xD1,0x81,0xE2,0x20,0xC2,0x10,0xA9,0x00,0xEB), 11, hook_bag, 0x8099, 0, 0x6B },
  /* Intuitive Ranch Master 2.6.1's seeds: its check (JSR $F33C, the square's tile) */
  { 0x82F346, 0x82F33C, B(0xE2,0x20,0xC2,0x10,0xA9,0x00,0xEB,0xAD,0x6B,0x09,0x20,0xD6), 12, hook_front, 0x92A0, 0, 0xC2, true },
  { 0x82999C, 0x829999, B(0x20,0x3C,0xF3,0xF0,0x2C), 5, hook_sown, 0, 0, 0, true },
  { 0x8299FB, 0x8299F8, B(0x20,0x3C,0xF3,0xF0,0x2C), 5, hook_sown, 0, 0, 0, true },
  { 0x829A5A, 0x829A57, B(0x20,0x3C,0xF3,0xF0,0x2A), 5, hook_sown, 0, 0, 0, true },
  { 0x829AB7, 0x829AB4, B(0x20,0x3C,0xF3,0xF0,0x2A), 5, hook_sown, 0, 0, 0, true },
  /* the original's seeds (Intuitive Ranch Master keeps the grass's) */
#define CHECK(at) { at, at - 6, B(0xA9,0x00,0xEB,0xAD,0x6B,0x09,0x20,0xD6,0x92,0xD0,0x03), 11, hook_front, 0x92A0, 0, 0xC2 }, \
                  { at + 3, at, B(0x20,0xD6,0x92,0xD0,0x03), 5, hook_sown, 0, 0, 0 }
  CHECK(0x8299A3), CHECK(0x829A02), CHECK(0x829A61), CHECK(0x829ABE), CHECK(0x829B6B),
#undef CHECK
  /* after sowing: the step and the bag (LDA $096B; INC; STA $096B; CMP #9) */
#define STEP 0xE2,0x20,0xAD,0x6B,0x09,0x1A,0x8D,0x6B,0x09,0xC9,0x09
  { 0x8299CA, 0x8299CA, B(STEP), 11, hook_seed, 0x99F7, HM_SEEDS_CORN_N, 0x60 },
  { 0x829A29, 0x829A29, B(STEP), 11, hook_seed, 0x9A56, HM_SEEDS_TOMATO_N, 0x60 },
  { 0x829A86, 0x829A86, B(STEP), 11, hook_seed, 0x9AB3, HM_SEEDS_POTATO_N, 0x60 },
  { 0x829AE3, 0x829AE3, B(STEP), 11, hook_seed, 0x9B10, HM_SEEDS_TURNIP_N, 0x60 },
  { 0x829B9D, 0x829B9D, B(STEP), 11, hook_seed, 0x9BCA, HM_SEEDS_GRASS_N, 0x60 },
#undef STEP
};
#undef B
enum { N_AT = sizeof kAt / sizeof kAt[0] };
static bool s_at_on[N_AT];
static uint8_t s_at_bits[0x10000 / 8];               /* by the address in its bank, for a quick look */
static uint32_t at_off(uint32_t a) { return (a >> 16 & 0x3F) << 15 | (a & 0x7FFF); }
static bool at_matches(const struct AtHook *h, const uint8_t *rom, uint32_t size)
{
  uint32_t o = at_off(h->check), t = at_off((h->at & 0xFF0000) | h->to);
  return rom && o + h->n <= size && !memcmp(rom + o, h->want, h->n) && (!h->to_op || (t < size && rom[t] == h->to_op));
}
static void at_install(const uint8_t *rom, uint32_t size)
{
  memset(s_at_bits, 0, sizeof s_at_bits);
  for (int i = 0; i < N_AT; i++) {
    const struct AtHook *h = &kAt[i];
    s_at_on[i] = at_matches(h, rom, size);
    if (s_at_on[i]) s_at_bits[(h->at & 0xFFFF) >> 3] |= (uint8_t)(1 << (h->at & 7));
    if (getenv("HM_ROMCODE_LOG")) fprintf(stderr, "romcode: an improvement at $%06X: %s\n", (unsigned)h->at, s_at_on[i] ? "on" : "not this code");
  }
}
static bool at_hook(Cpu *c, uint16_t at)
{
  if (!(s_at_bits[at >> 3] >> (at & 7) & 1)) return false;
  uint32_t at24 = 0x800000 | (uint32_t)c->pb << 16 | at;
  for (int i = 0; i < N_AT; i++)
    if (s_at_on[i] && kAt[i].at == at24) return kAt[i].fn(c, kAt[i].to, kAt[i].arg);
  return false;
}

static bool branch(Cpu *c, bool cond, bool beq)
{
  int8_t o = (int8_t)f8(c);
  if (!cond) return false;
  uint16_t to = (uint16_t)(c->pc + o);
  /* the wait for the frame: LDA $00 (the NMI's mark, 0 until it comes),
   * BEQ back to it (or to the SEP just before it) */
  if (beq && o < 0 && to <= c->lda_pc && c->lda_pc - to <= 4 && (c->lda_ea & 0x7FFFFF) == 0) nmi_at(c, to);
  else if (o < 0 && c->since_nmi > 10000000 && native_nmi_enabled()) {   /* spinning on something else */
    static int told;
    if (!told++) fprintf(stderr, "romcode: a loop at $%02X:%04X waits too long; the frame goes on\n", c->pb, to);
    nmi_at(c, to);
  }
  c->pc = to;
  return true;
}

/* Runs from c->pc until the routine returns to the C: an RTS / RTL with
 * the stack where it was at the start (the C caller has the return
 * address, if any, and takes it back itself), or, for the interrupt
 * handlers, after their RTI. A routine that goes into the game's loops
 * stops when it jumps to one (g_hm_next). */
static void run(Cpu *c, uint8_t kind, uint32_t start)
{
  uint16_t s0 = c->s;                 /* a TXS / TCS (RESET) sets a new base */
  for (;;) {
    uint16_t at = c->pc;
    if (at_hook(c, at)) continue;                   /* an improvement there (kAt) */
    s_ring[s_ring_at++ % RING] = (uint32_t)c->pb << 16 | at;
    uint8_t op = f8(c);
    c->since_nmi++;
    uint8_t mode = op & 0x1F;
    if (op != 0x89 && g1_mode(mode)) {
      int k = op >> 5;
      if (k == 4) { stm(c, g1_ea(c, mode), c->a); continue; }   /* STA */
      uint16_t v;
      if (mode == 0x09) v = imm_m(c);
      else {
        uint32_t ea = g1_ea(c, mode);
        v = ldm(c, ea);
        if (k == 5) { c->lda_ea = ea; c->lda_pc = at; }
      }
      switch (k) {
      case 0: set_a(c, (uint16_t)(c->a | v)); break;
      case 1: set_a(c, (uint16_t)(c->a & v)); break;
      case 2: set_a(c, (uint16_t)(c->a ^ v)); break;
      case 3: adc(c, v); break;
      case 5: set_a(c, v); break;
      case 6: compare(c, c->a, v, c->m); break;
      case 7: sbc(c, v); break;
      }
      continue;
    }
    switch (op) {
    /* the read-modify-write ones */
    case 0x06: rmw_mem(c, a_dp(c), R_ASL); break;
    case 0x0E: rmw_mem(c, a_abs(c), R_ASL); break;
    case 0x16: rmw_mem(c, a_dpx(c), R_ASL); break;
    case 0x1E: rmw_mem(c, a_absx(c), R_ASL); break;
    case 0x0A: rmw_a(c, R_ASL); break;
    case 0x26: rmw_mem(c, a_dp(c), R_ROL); break;
    case 0x2E: rmw_mem(c, a_abs(c), R_ROL); break;
    case 0x36: rmw_mem(c, a_dpx(c), R_ROL); break;
    case 0x3E: rmw_mem(c, a_absx(c), R_ROL); break;
    case 0x2A: rmw_a(c, R_ROL); break;
    case 0x46: rmw_mem(c, a_dp(c), R_LSR); break;
    case 0x4E: rmw_mem(c, a_abs(c), R_LSR); break;
    case 0x56: rmw_mem(c, a_dpx(c), R_LSR); break;
    case 0x5E: rmw_mem(c, a_absx(c), R_LSR); break;
    case 0x4A: rmw_a(c, R_LSR); break;
    case 0x66: rmw_mem(c, a_dp(c), R_ROR); break;
    case 0x6E: rmw_mem(c, a_abs(c), R_ROR); break;
    case 0x76: rmw_mem(c, a_dpx(c), R_ROR); break;
    case 0x7E: rmw_mem(c, a_absx(c), R_ROR); break;
    case 0x6A: rmw_a(c, R_ROR); break;
    case 0xE6: rmw_mem(c, a_dp(c), R_INC); break;
    case 0xEE: rmw_mem(c, a_abs(c), R_INC); break;
    case 0xF6: rmw_mem(c, a_dpx(c), R_INC); break;
    case 0xFE: rmw_mem(c, a_absx(c), R_INC); break;
    case 0x1A: rmw_a(c, R_INC); break;
    case 0xC6: rmw_mem(c, a_dp(c), R_DEC); break;
    case 0xCE: rmw_mem(c, a_abs(c), R_DEC); break;
    case 0xD6: rmw_mem(c, a_dpx(c), R_DEC); break;
    case 0xDE: rmw_mem(c, a_absx(c), R_DEC); break;
    case 0x3A: rmw_a(c, R_DEC); break;
    case 0x04: tsb(c, a_dp(c), true); break;
    case 0x0C: tsb(c, a_abs(c), true); break;
    case 0x14: tsb(c, a_dp(c), false); break;
    case 0x1C: tsb(c, a_abs(c), false); break;
    /* BIT */
    case 0x89: bit(c, imm_m(c), true); break;
    case 0x24: bit(c, ldm(c, a_dp(c)), false); break;
    case 0x2C: bit(c, ldm(c, a_abs(c)), false); break;
    case 0x34: bit(c, ldm(c, a_dpx(c)), false); break;
    case 0x3C: bit(c, ldm(c, a_absx(c)), false); break;
    /* the index registers */
    case 0xA2: set_x(c, &c->x, imm_x(c)); break;
    case 0xA6: set_x(c, &c->x, ldx(c, a_dp(c))); break;
    case 0xB6: set_x(c, &c->x, ldx(c, a_dpy(c))); break;
    case 0xAE: set_x(c, &c->x, ldx(c, a_abs(c))); break;
    case 0xBE: set_x(c, &c->x, ldx(c, a_absy(c))); break;
    case 0xA0: set_x(c, &c->y, imm_x(c)); break;
    case 0xA4: set_x(c, &c->y, ldx(c, a_dp(c))); break;
    case 0xB4: set_x(c, &c->y, ldx(c, a_dpx(c))); break;
    case 0xAC: set_x(c, &c->y, ldx(c, a_abs(c))); break;
    case 0xBC: set_x(c, &c->y, ldx(c, a_absx(c))); break;
    case 0x86: stx(c, a_dp(c), c->x); break;
    case 0x96: stx(c, a_dpy(c), c->x); break;
    case 0x8E: stx(c, a_abs(c), c->x); break;
    case 0x84: stx(c, a_dp(c), c->y); break;
    case 0x94: stx(c, a_dpx(c), c->y); break;
    case 0x8C: stx(c, a_abs(c), c->y); break;
    case 0xE0: compare(c, c->x, imm_x(c), c->xf); break;
    case 0xE4: compare(c, c->x, ldx(c, a_dp(c)), c->xf); break;
    case 0xEC: compare(c, c->x, ldx(c, a_abs(c)), c->xf); break;
    case 0xC0: compare(c, c->y, imm_x(c), c->xf); break;
    case 0xC4: compare(c, c->y, ldx(c, a_dp(c)), c->xf); break;
    case 0xCC: compare(c, c->y, ldx(c, a_abs(c)), c->xf); break;
    case 0xE8: set_x(c, &c->x, (uint16_t)(c->x + 1)); break;
    case 0xC8: set_x(c, &c->y, (uint16_t)(c->y + 1)); break;
    case 0xCA: set_x(c, &c->x, (uint16_t)(c->x - 1)); break;
    case 0x88: set_x(c, &c->y, (uint16_t)(c->y - 1)); break;
    /* STZ */
    case 0x64: stm(c, a_dp(c), 0); break;
    case 0x74: stm(c, a_dpx(c), 0); break;
    case 0x9C: stm(c, a_abs(c), 0); break;
    case 0x9E: stm(c, a_absx(c), 0); break;
    /* transfers */
    case 0xAA: set_x(c, &c->x, c->a); break;
    case 0xA8: set_x(c, &c->y, c->a); break;
    case 0x8A: set_a(c, c->x); break;
    case 0x98: set_a(c, c->y); break;
    case 0x9B: set_x(c, &c->y, c->x); break;
    case 0xBB: set_x(c, &c->x, c->y); break;
    case 0xBA: set_x(c, &c->x, c->s); break;
    case 0x9A: c->s = c->x; s0 = c->s; break;
    case 0x5B: c->d = c->a; nz16(c, c->d); break;
    case 0x7B: c->a = c->d; nz16(c, c->a); break;
    case 0x1B: c->s = c->a; s0 = c->s; break;
    case 0x3B: c->a = c->s; nz16(c, c->a); break;
    case 0xEB: c->a = (uint16_t)(c->a >> 8 | c->a << 8); nz8(c, (uint8_t)c->a); break;
    /* the stack */
    case 0x48: if (c->m) push8(c, (uint8_t)c->a); else push16(c, c->a); break;
    case 0xDA: if (c->xf) push8(c, (uint8_t)c->x); else push16(c, c->x); break;
    case 0x5A: if (c->xf) push8(c, (uint8_t)c->y); else push16(c, c->y); break;
    case 0x68: set_a(c, c->m ? pull8(c) : pull16(c)); break;
    case 0xFA: set_x(c, &c->x, c->xf ? pull8(c) : pull16(c)); break;
    case 0x7A: set_x(c, &c->y, c->xf ? pull8(c) : pull16(c)); break;
    case 0x8B: push8(c, c->db); break;
    case 0xAB: c->db = pull8(c); nz8(c, c->db); break;
    case 0x0B: push16(c, c->d); break;
    case 0x2B: c->d = pull16(c); nz16(c, c->d); break;
    case 0x4B: push8(c, c->pb); break;
    case 0x08: push8(c, pbyte(c)); break;
    case 0x28: set_p(c, pull8(c)); break;
    case 0xF4: push16(c, f16(c)); break;                                    /* PEA */
    case 0xD4: push16(c, rd16(a_dp(c))); break;                             /* PEI */
    case 0x62: { uint16_t o = f16(c); push16(c, (uint16_t)(c->pc + o)); break; }   /* PER */
    /* the flags */
    case 0x18: c->c = 0; break;
    case 0x38: c->c = 1; break;
    case 0x58: c->i = 0; break;
    case 0x78: c->i = 1; break;
    case 0xD8: c->dm = 0; break;
    case 0xF8: c->dm = 1; break;
    case 0xB8: c->v = 0; break;
    case 0xC2: set_p(c, (uint8_t)(pbyte(c) & ~f8(c))); break;
    case 0xE2: set_p(c, (uint8_t)(pbyte(c) | f8(c))); break;
    case 0xFB: c->c = 0; break;                     /* XCE: stays in native mode (E was 0) */
    /* branches */
    case 0x10: branch(c, !c->n, false); break;
    case 0x30: branch(c, c->n, false); break;
    case 0x50: branch(c, !c->v, false); break;
    case 0x70: branch(c, c->v, false); break;
    case 0x90: branch(c, !c->c, false); break;
    case 0xB0: branch(c, c->c, false); break;
    case 0xD0: branch(c, !c->z, false); break;
    case 0xF0: branch(c, c->z, true); break;
    case 0x80: branch(c, true, false); break;
    case 0x82: { uint16_t o = f16(c); c->pc = (uint16_t)(c->pc + o); break; }
    /* jumps and calls */
    case 0x4C: { uint16_t t = f16(c); if (not_taken((uint32_t)c->pb << 16 | at)) break; c->pc = t; goto jumped; }
    case 0x5C: { uint32_t t = f24(c); c->pc = (uint16_t)t; c->pb = (uint8_t)(t >> 16); goto jumped; }
    case 0x6C: c->pc = rd16(f16(c)); goto jumped;
    case 0x7C: { uint16_t o = f16(c); c->pc = rd16((uint32_t)c->pb << 16 | (uint16_t)(o + c->x)); goto jumped; }
    case 0xDC: { uint16_t o = f16(c); uint32_t t = rd16(o) | (uint32_t)rd((uint16_t)(o + 2)) << 16;
                 c->pc = (uint16_t)t; c->pb = (uint8_t)(t >> 16); goto jumped; }
    case 0x20: { uint16_t t = f16(c), s = c->s; push16(c, (uint16_t)(c->pc - 1)); c->pc = t;
                 around_call((uint32_t)c->pb << 16 | at, s); called(c); break; }
    case 0xFC: { uint16_t o = f16(c), s = c->s; push16(c, (uint16_t)(c->pc - 1));
                 c->pc = rd16((uint32_t)c->pb << 16 | (uint16_t)(o + c->x));
                 around_call((uint32_t)c->pb << 16 | at, s); called(c); break; }
    case 0x22: { uint32_t t = f24(c), site = (uint32_t)c->pb << 16 | at; uint16_t s = c->s;
                 push8(c, c->pb); push16(c, (uint16_t)(c->pc - 1));
                 c->pc = (uint16_t)t; c->pb = (uint8_t)(t >> 16); around_call(site, s); called(c); break; }
    case 0x60: if (ret(c, kind, s0, false)) return; break;
    case 0x6B: if (ret(c, kind, s0, true)) return; break;
    case 0x40:
      if (!(kind & K_RTI) && (int16_t)(c->s - s0) >= 0) return;
      set_p(c, pull8(c)); c->pc = pull16(c); c->pb = pull8(c);
      if ((kind & K_RTI) && (int16_t)(c->s - s0) > 0) return;
      break;
    /* block moves: the whole move at once */
    case 0x54: case 0x44: {
      uint8_t dst = f8(c), src = f8(c);
      int step = op == 0x54 ? 1 : -1;
      do {
        wr((uint32_t)dst << 16 | c->y, rd((uint32_t)src << 16 | c->x));
        c->x = (uint16_t)(c->x + step); c->y = (uint16_t)(c->y + step);
        if (c->xf) { c->x &= 0xFF; c->y &= 0xFF; }
      } while (c->a-- != 0);
      c->db = dst;
      break;
    }
    case 0xEA: break;                               /* NOP */
    case 0x42: f8(c); break;                        /* WDM */
    case 0xCB: nmi_at(c, c->pc); break;             /* WAI: until the NMI */
    default: {                                      /* BRK, COP, STP */
      static int told;
      if (!told++) { fprintf(stderr, "romcode: $%02X at $%02X:%04X, which this build does not run; the routine stops\n",
                             op, c->pb, at); tell_ring(); }
      return;
    }
    }
    continue;
  jumped:
    if ((kind & K_LOOP) && is_loop((uint32_t)c->pb << 16 | c->pc)) {
      g_hm_next = (uint32_t)(c->pb | 0x80) << 16 | c->pc;
      return;
    }
    {                                               /* a jump to a routine with C: its C, and its return */
      int w;
      const Entry *e = c_callee(c, (uint32_t)c->pb << 16 | c->pc, own_return(c, kind, s0), &w);
      if (e) {
        call_c(c, e, w);
        if (ret(c, kind, s0, !(e->kind & K_JSR))) return;
      }
    }
    (void)start;
  }
}

void hm_rom_run(uint8_t *ram, HmRegs *r, uint32_t pc24)
{
  const Entry *e = entry_at(pc24);
  uint8_t *keep = s_ram;
  s_ram = ram;
  Cpu c;
  memset(&c, 0, sizeof c);
  c.a = r->a; c.x = r->x; c.y = r->y; c.s = r->s; c.d = r->d; c.db = r->db;
  uint8_t bank = (uint8_t)(pc24 >> 16);
  c.pb = r->pb == (bank & 0x7F) ? r->pb : bank;     /* the slow mirror, when the game runs there */
  c.pc = (uint16_t)pc24;
  c.m = e ? e->m : 0; c.xf = e ? e->x : 0;
  c.c = r->c & 1; c.n = r->n & 1; c.i = r->p >> 2 & 1;
  if (c.xf) { c.x &= 0xFF; c.y &= 0xFF; }
  c.lda_ea = 0xFFFFFFFF;
  uint32_t outer = s_cur_routine;
  HmRegs *outer_caller = s_caller;
  uint16_t *outer_s = s_live_s;
  s_cur_routine = pc24; s_caller = r; s_live_s = &c.s;
  run(&c, e ? e->kind : 0, pc24);
  if (e && (e->kind & K_LOOP) && getenv("HM_ROMCODE_LOG"))
    fprintf(stderr, "romcode: loop $%06X ends at $%02X:%04X, next $%06X\n", (unsigned)pc24, c.pb, c.pc, (unsigned)g_hm_next);
  s_cur_routine = outer; s_caller = outer_caller; s_live_s = outer_s;
  r->a = c.a; r->x = c.x; r->y = c.y; r->s = c.s; r->d = c.d; r->db = c.db;
  r->c = c.c; r->n = c.n;
  if (e && (e->kind & K_RTI)) { r->pb = c.pb; r->p = pbyte(&c); }
  s_ram = keep;
}

/* ── Which routines a mod changed ─────────────────────────────────────── */
static const char kLen[] =                           /* with 8-bit immediates */
  "2222222212113334" "2222222213113334" "3242222212113334" "2222222213113334"
  "1223222212113334" "2222322213114334" "1232222212113334" "2222222213113334"
  "2232222212113334" "2222222213113334" "2222222212113334" "2222222213113334"
  "2222222212113334" "2222222213113334" "2222222212113334" "2222322213113334";
static int op_len(uint8_t op, int m, int x)
{
  int n = kLen[op] - '0';
  switch (op) {
  case 0x09: case 0x29: case 0x49: case 0x69: case 0x89: case 0xA9: case 0xC9: case 0xE9: return n + !m;
  case 0xA0: case 0xA2: case 0xC0: case 0xE0: return n + !x;
  }
  return n;
}

static const uint8_t *s_orig, *s_new;
static uint32_t s_size;
static uint16_t *s_seen;
static uint32_t rom_off(uint32_t pc24) { return ((pc24 >> 16 & 0x3F) << 15 | (pc24 & 0x7FFF)) % s_size; }
static bool in_rom(uint32_t pc24) { return (pc24 & 0xFFFF) >= 0x8000 && ((pc24 >> 16) & 0x7F) < 0x40; }
static bool changed(uint32_t pc24, int n)
{
  for (int i = 0; i < n; i++) {
    uint32_t o = rom_off(pc24 + (uint32_t)i);
    if (s_orig[o] != s_new[o]) return true;
  }
  return false;
}

/* Follows a routine's code through the original ROM; true when a byte it
 * runs is different in the patched one. */
static bool trace(int idx)
{
  enum { MAX = 4096 };
  static struct { uint32_t pc; uint8_t m, x; } todo[MAX];
  int n = 0, steps = 0;
  const Entry *e = &kEntries[idx];
  todo[n].pc = e->pc; todo[n].m = e->m; todo[n].x = e->x; n++;
  while (n > 0) {
    n--;
    uint32_t pc = todo[n].pc;
    int m = todo[n].m, x = todo[n].x;
    for (;;) {
      if (!in_rom(pc) || ++steps > 200000) break;
      uint32_t o = rom_off(pc);
      if (s_seen[o] == idx + 1) break;
      s_seen[o] = (uint16_t)(idx + 1);
      uint8_t op = s_orig[o];
      int len = op_len(op, m, x);
      if (changed(pc, len)) return true;
      uint32_t bank = pc & 0xFF0000, next = bank | ((pc + (uint32_t)len) & 0xFFFF);
      uint16_t w = (uint16_t)(s_orig[rom_off(pc + 1)] | s_orig[rom_off(pc + 2)] << 8);
      uint32_t l = w | (uint32_t)s_orig[rom_off(pc + 3)] << 16;
      uint32_t go = 0xFFFFFFFF;
      bool end = false;
      switch (op) {
      case 0xC2: { uint8_t b = s_orig[rom_off(pc + 1)]; if (b & 0x20) m = 0; if (b & 0x10) x = 0; break; }
      case 0xE2: { uint8_t b = s_orig[rom_off(pc + 1)]; if (b & 0x20) m = 1; if (b & 0x10) x = 1; break; }
      case 0x28: m = e->m; x = e->x; break;          /* PLP: back to the entry's, as most do */
      case 0x10: case 0x30: case 0x50: case 0x70: case 0x90: case 0xB0: case 0xD0: case 0xF0:
        go = bank | (uint16_t)(next + (int8_t)s_orig[rom_off(pc + 1)]); break;
      case 0x80: go = bank | (uint16_t)(next + (int8_t)s_orig[rom_off(pc + 1)]); end = true; break;
      case 0x82: go = bank | (uint16_t)(next + w); end = true; break;
      case 0x4C: go = bank | w; end = true; break;
      case 0x5C: go = l; end = true; break;
      case 0x20: go = bank | w; break;
      case 0x22: go = l; break;
      case 0x7C: case 0xFC:                          /* a table of addresses: its bytes count */
        for (int k = 0; k < 64; k++) {
          uint32_t t = bank | (uint16_t)(w + 2 * k);
          uint16_t to = (uint16_t)(s_orig[rom_off(t)] | s_orig[rom_off(t + 1)] << 8);
          if (to < 0x8000) break;
          if (changed(t, 2)) return true;
          const Entry *te = entry_at(bank | to);
          if (!te && n < MAX) { todo[n].pc = bank | to; todo[n].m = (uint8_t)m; todo[n].x = (uint8_t)x; n++; }
        }
        end = op == 0x7C;
        break;
      case 0x60: case 0x6B: case 0x40: case 0x6C: case 0xDC: case 0x00: case 0x02: case 0xDB:
        end = true; break;
      }
      /* a call or jump to another routine with C of its own: that one is
       * checked on its own; to code without, it is part of this one */
      if (go != 0xFFFFFFFF && in_rom(go) && !entry_at(go) && n < MAX) {
        todo[n].pc = go; todo[n].m = (uint8_t)m; todo[n].x = (uint8_t)x; n++;
      }
      if (end) break;
      if (entry_at(next)) break;                     /* falls into another routine */
      pc = next;
    }
  }
  return false;
}

/* ── The widths a routine returns with ─────────────────────────────────
 * For the routines that run as C from the code here (c_callee): read from
 * the routine's code in the ROM in use, every path from its entry to its
 * returns, with the widths each instruction leaves (REP / SEP; PHP / PLP
 * on a small stack of their own, a PLP with none back to the entry's); a
 * routine it calls gives the widths the code goes on in (read the same
 * way, once for each entry and widths); a jump goes on through the code
 * it goes to. -1 when the paths return in different widths or the code
 * can't be followed (a jump through RAM, an interrupt's return, a jump to
 * the game's loops...): then the routine runs here. */
enum { EW_MEMO = 8192, EW_DEPTH = 24, EW_SEEN = 4096, EW_TODO = 512, EW_STEPS = 40000 };
static uint32_t s_ew_key[EW_MEMO];         /* (pc24 << 2 | m << 1 | x) + 1; 0: free */
static int8_t s_ew_val[EW_MEMO];           /* m << 1 | x; -1 unknown, -2 being read, -3 not yet */
static int s_ew_depth;
static uint8_t code8(uint32_t pc24) { return g_rom[(pc24 >> 16 & 0x3F) << 15 | (pc24 & 0x7FFF)]; }
/* true when the code at pc24 sets both widths (REP / SEP) before anything
 * there depends on them, or on the flags the C doesn't give (N, Z, V; the
 * carry it does): then the widths a routine returns there with don't
 * matter; at a routine's entry (a PHP there keeps the flags as they are),
 * its C, written for some widths, does what its code does in any */
static bool sets_widths(uint32_t pc24, int budget, int km, int kx, bool entry)
{
  while (budget-- > 0) {
    if (!in_rom(pc24)) return false;
    uint32_t bank = pc24 & 0xFF0000;
    uint8_t op = code8(pc24), b1 = code8(bank | (uint16_t)(pc24 + 1));
    switch (op) {
    case 0xC2: case 0xE2:
      if (b1 & 0x20) km = 1;
      if (b1 & 0x10) kx = 1;
      if (km && kx) return true;
      pc24 = bank | (uint16_t)(pc24 + 2);
      continue;
    case 0x18: case 0x38: case 0xD8: case 0xF8: case 0x58: case 0x78: case 0xEA:   /* flags, NOP */
    case 0x8B: case 0xAB: case 0x0B: case 0x2B: case 0x4B: case 0x5B: case 0x7B: case 0xEB:   /* banks, D, XBA */
      pc24 = bank | (uint16_t)(pc24 + 1);
      continue;
    case 0x08:
      if (!entry) return false;
      pc24 = bank | (uint16_t)(pc24 + 1);
      continue;
    case 0x90: case 0xB0:                            /* on the carry */
      if (!sets_widths(bank | (uint16_t)(pc24 + 2 + (int8_t)b1), budget, km, kx, entry)) return false;
      pc24 = bank | (uint16_t)(pc24 + 2);
      continue;
    case 0x80:
      pc24 = bank | (uint16_t)(pc24 + 2 + (int8_t)b1);
      continue;
    case 0x20: case 0x22: {                          /* a call to code that sets them first */
      uint16_t w = (uint16_t)(b1 | code8(bank | (uint16_t)(pc24 + 2)) << 8);
      uint32_t to = op == 0x20 ? (bank | w) : (w | (uint32_t)code8(bank | (uint16_t)(pc24 + 3)) << 16 | 0x800000);
      const Entry *ce = entry_at(to);
      if (is_loop(to) || (ce && (ce->kind & (K_RTI | K_LOOP)))) return false;
      return sets_widths(to, budget, km, kx, false);
    }
    }
    return false;
  }
  return false;
}
static int8_t *ew_slot(uint32_t pc24, int m, int x)
{
  uint32_t key = ((pc24 & 0xFFFFFF) << 2 | (uint32_t)m << 1 | (uint32_t)x) + 1;
  uint32_t h = (key * 2654435761u) % EW_MEMO;
  for (int i = 0; i < EW_MEMO; i++, h = (h + 1) % EW_MEMO) {
    if (s_ew_key[h] == key) return &s_ew_val[h];
    if (!s_ew_key[h]) { s_ew_key[h] = key; s_ew_val[h] = -3; return &s_ew_val[h]; }
  }
  return NULL;
}
typedef struct EwState { uint32_t pc; uint8_t m, x, sd, sv; } EwState;   /* sd, sv: the PHPs' widths */
static bool ew_seen(uint64_t *seen, int *count, const EwState *s)
{
  uint64_t key = ((uint64_t)(s->pc & 0xFFFFFF) | (uint64_t)s->m << 24 | (uint64_t)s->x << 25
                  | (uint64_t)s->sd << 26 | (uint64_t)s->sv << 28) + 1;
  uint32_t h = (uint32_t)(key * 0x9E3779B97F4A7C15ull >> 40) % EW_SEEN;
  for (;;) {
    if (seen[h] == key) return true;
    if (!seen[h]) break;
    h = (h + 1) % EW_SEEN;
  }
  if (++*count > EW_SEEN * 3 / 4) return true;       /* too much: the caller gives up */
  seen[h] = key;
  return false;
}
/* the targets of a table of addresses (JMP / JSR (abs,X)): up to the
 * first that isn't code, or to the code after the table */
static int ew_table(uint32_t bank, uint16_t at, uint32_t *to)
{
  int n = 0;
  uint16_t low = 0xFFFF;
  for (int k = 0; k < 64; k++) {
    uint16_t t = (uint16_t)(at + 2 * k);
    if (t < at || (uint32_t)t + 1 >= low) break;     /* into the code it goes to */
    uint16_t a = (uint16_t)(code8(bank | t) | code8(bank | (uint16_t)(t + 1)) << 8);
    if (a < 0x8000) break;
    to[n++] = bank | a;
    if (a > at && a < low) low = a;
  }
  return n;
}
static int ew_read(uint32_t entry, int m0, int x0)
{
  static uint64_t seen_all[EW_DEPTH][EW_SEEN];
  static EwState todo_all[EW_DEPTH][EW_TODO];
  uint64_t *seen = seen_all[s_ew_depth - 1];
  EwState *todo = todo_all[s_ew_depth - 1];
  memset(seen, 0, sizeof seen_all[0]);
  int n = 0, count = 0, steps = 0, out = -1;
  todo[n++] = (EwState){ entry, (uint8_t)m0, (uint8_t)x0, 0, 0 };
  while (n > 0) {
    EwState s = todo[--n];
    for (;;) {
      if (!in_rom(s.pc) || ++steps > EW_STEPS || is_loop(s.pc)) return -1;
      if (ew_seen(seen, &count, &s)) { if (count > EW_SEEN * 3 / 4) return -1; break; }
      const Entry *se = entry_at(s.pc);
      if (se && (se->kind & (K_RTI | K_LOOP))) return -1;
      uint8_t op = code8(s.pc);
      int len = op_len(op, s.m, s.x);
      uint32_t bank = s.pc & 0xFF0000, next = bank | (uint16_t)(s.pc + (uint32_t)len);
      uint8_t b1 = code8(bank | (uint16_t)(s.pc + 1));
      uint16_t w = (uint16_t)(b1 | code8(bank | (uint16_t)(s.pc + 2)) << 8);
      uint32_t l = w | (uint32_t)code8(bank | (uint16_t)(s.pc + 3)) << 16;
      uint32_t tab[64];
      int nt;
      switch (op) {
      case 0xC2: if (b1 & 0x20) s.m = 0; if (b1 & 0x10) s.x = 0; break;
      case 0xE2: if (b1 & 0x20) s.m = 1; if (b1 & 0x10) s.x = 1; break;
      case 0x08:                                     /* PHP */
        if (s.sd >= 3) return -1;
        s.sv = (uint8_t)(s.sv | (s.m << 1 | s.x) << (2 * s.sd));
        s.sd++;
        break;
      case 0x28:                                     /* PLP */
        if (!s.sd) { s.m = (uint8_t)m0; s.x = (uint8_t)x0; break; }
        s.sd--;
        s.m = s.sv >> (2 * s.sd + 1) & 1; s.x = s.sv >> (2 * s.sd) & 1;
        s.sv = (uint8_t)(s.sv & ~(3 << (2 * s.sd)));
        break;
      case 0x10: case 0x30: case 0x50: case 0x70: case 0x90: case 0xB0: case 0xD0: case 0xF0:
        if (n >= EW_TODO) return -1;
        todo[n] = s; todo[n].pc = bank | (uint16_t)(next + (int8_t)b1); n++;
        break;
      case 0x80: s.pc = bank | (uint16_t)(next + (int8_t)b1); continue;
      case 0x82: s.pc = bank | (uint16_t)(next + w); continue;
      case 0x4C: s.pc = bank | w; continue;
      case 0x5C: s.pc = l | 0x800000; continue;
      case 0x7C:                                     /* JMP (abs,X) */
        nt = ew_table(bank, w, tab);
        if (!nt || n + nt > EW_TODO) return -1;
        for (int k = 0; k < nt; k++) { todo[n] = s; todo[n].pc = tab[k]; n++; }
        goto path_ends;
      case 0x20: case 0x22: case 0xFC: {             /* a call: on in the widths it returns with */
        int r = -1;
        if (op == 0xFC) { nt = ew_table(bank, w, tab); if (!nt) return -1; }
        else { nt = 1; tab[0] = op == 0x20 ? (bank | w) : (l | 0x800000); }
        for (int k = 0; k < nt; k++) {
          const Entry *ce = entry_at(tab[k]);
          if (is_loop(tab[k]) || (ce && (ce->kind & (K_RTI | K_LOOP)))) return -1;
          int rk = exit_widths(tab[k], s.m, s.x);
          if (rk < 0 || (k && rk != r)) { r = -1; break; }
          r = rk;
        }
        if (r >= 0) { s.m = (uint8_t)(r >> 1); s.x = (uint8_t)(r & 1); }
        else if (!sets_widths(next, 16, 0, 0, false)) return -1;   /* (else: any widths, set before they count) */
        break;
      }
      case 0x60: case 0x6B:                          /* a return */
        if (s.sd) return -1;
        if (out >= 0 && out != (s.m << 1 | s.x)) return -1;
        out = s.m << 1 | s.x;
        goto path_ends;
      case 0x6C: case 0xDC: case 0x40: case 0x00: case 0x02: case 0xDB: case 0xFB:
        return -1;
      }
      s.pc = next;
    }
  path_ends:;
  }
  return out;
}
static int exit_widths(uint32_t pc24, int m, int x)
{
  pc24 |= 0x800000;
  int8_t *v = ew_slot(pc24, m, x);
  if (!v || *v == -2) return -1;                    /* (-2: it calls itself) */
  if (*v != -3) return *v;
  if (s_ew_depth >= EW_DEPTH) return -1;
  *v = -2;
  s_ew_depth++;
  int w = ew_read(pc24, m, x);
  s_ew_depth--;
  *v = (int8_t)w;
  return w;
}

int romcode_setup(const uint8_t *orig, uint32_t orig_size, const uint8_t *patched, uint32_t size)
{
  free(s_dirty);
  s_dirty = NULL;
  g_hm_rom_dirty = NULL;
  s_marked = 0;
  memset(s_ew_key, 0, sizeof s_ew_key);             /* another ROM: its widths again */
  const char *mix = getenv("HM_ROMCODE_MIX");
  s_mixed = !(mix && *mix && atoi(mix) == 0);
  /* tests: HM_ROMCODE_SOME=<seed>[:<percent>] runs a part of the routines
   * (10%, picked by the seed) from the ROM, the rest as C, mods or not:
   * with the original ROM the game must be the same as on its C alone */
  /* or HM_ROMCODE_SOME=$<address>,$<address>...: those */
  const char *some = getenv("HM_ROMCODE_SOME");
  if (some && *some && orig) {
    uint32_t seed = (uint32_t)strtoul(some, NULL, 0) * 2654435761u + 12345u;
    const char *colon = strchr(some, ':');
    int pct = colon ? atoi(colon + 1) : 10;
    s_dirty = calloc(0x200000 / 8, 1);
    for (int i = 0; s_dirty && i < N_ENTRIES; i++) {
      const Entry *e = &kEntries[i];
      seed = seed * 1103515245u + 12345u;
      if (*some == '$') {
        char at[8];
        snprintf(at, sizeof at, "$%06X", (unsigned)e->pc);
        if (!strstr(some, at)) continue;
      } else if ((e->kind & K_SHARED) || (int)(seed >> 16) % 100 >= pct) continue;
      uint32_t o = (e->pc >> 16 & 0x3F) << 15 | (e->pc & 0x7FFF);
      s_dirty[o >> 3] |= (uint8_t)(1 << (o & 7));
      s_marked++;
      if (getenv("HM_ROMCODE_LOG")) fprintf(stderr, "romcode: $%06X runs from the ROM\n", (unsigned)e->pc);
    }
    g_hm_rom_dirty = s_marked ? s_dirty : NULL;
    at_install(patched ? patched : orig, patched ? size : orig_size);
    fprintf(stderr, "romcode: tests: %d routines run from the ROM%s\n", s_marked, s_mixed ? "" : " (with all they call)");
    return s_marked;
  }
  /* tests: HM_ROMCODE_ALL=1 runs every routine from the ROM (=2: not the
   * loops' own), mods or not: with the original ROM the game must be the
   * same as on its C */
  const char *all = getenv("HM_ROMCODE_ALL");
  if (all && orig) {
    if (!patched) patched = orig;
    s_dirty = calloc(0x200000 / 8, 1);
    for (int i = 0; s_dirty && i < N_ENTRIES; i++) {
      const Entry *e = &kEntries[i];
      if ((e->kind & K_SHARED) || (atoi(all) == 2 && (e->kind & K_LOOP))) continue;
      uint32_t o = (e->pc >> 16 & 0x3F) << 15 | (e->pc & 0x7FFF);
      s_dirty[o >> 3] |= (uint8_t)(1 << (o & 7));
      s_marked++;
    }
    g_hm_rom_dirty = s_dirty;
    at_install(patched, size);
    fprintf(stderr, "romcode: tests: all %d routines run from the ROM\n", s_marked);
    return s_marked;
  }
  if (!orig || !patched || !size || orig_size != size || !memcmp(orig, patched, size)) return 0;
  s_orig = orig; s_new = patched; s_size = size;
  s_seen = calloc(size, sizeof *s_seen);
  s_dirty = calloc(0x200000 / 8, 1);
  if (!s_seen || !s_dirty) { free(s_seen); free(s_dirty); s_seen = NULL; s_dirty = NULL; return 0; }
  int shared = 0;
  for (int i = 0; i < N_ENTRIES; i++) {
    if (!trace(i)) continue;
    const Entry *e = &kEntries[i];
    if (e->kind & K_SHARED) { shared++; continue; }   /* one C for several: never marked */
    uint32_t o = (e->pc >> 16 & 0x3F) << 15 | (e->pc & 0x7FFF);
    s_dirty[o >> 3] |= (uint8_t)(1 << (o & 7));
    s_marked++;
    if (getenv("HM_ROMCODE_LOG")) fprintf(stderr, "romcode: $%06X runs from the ROM\n", (unsigned)e->pc);
  }
  free(s_seen);
  s_seen = NULL;
  s_orig = s_new = NULL;
  if (s_marked) { g_hm_rom_dirty = s_dirty; at_install(patched, size); }
  else { free(s_dirty); s_dirty = NULL; }
  fprintf(stderr, "romcode: the mods change the code of %d routines%s\n", s_marked,
          shared ? " (and empty ones the C cannot tell apart)" : "");
  return s_marked;
}

int romcode_marked(void) { return s_marked; }

/* ── What a mod does to the improvements (the launcher's list) ────────── */
static bool at_ok(uint32_t at, const uint8_t *rom, uint32_t size)
{
  for (int i = 0; i < N_AT; i++) if (kAt[i].at == at) return at_matches(&kAt[i], rom, size);
  return false;
}
/* the places of the improvement in [from, to] (a routine of the seeds) */
static bool at_in(uint32_t from, uint32_t to, bool (*fn)(Cpu *, uint16_t, uint16_t), const uint8_t *rom, uint32_t size)
{
  for (int i = 0; i < N_AT; i++)
    if (kAt[i].fn == fn && kAt[i].at >= from && kAt[i].at <= to && at_matches(&kAt[i], rom, size)) return true;
  return false;
}
bool romcode_report(const uint8_t *orig, uint32_t orig_size, const uint8_t *patched, uint32_t size, RomcodeReport *rep)
{
  memset(rep, 0, sizeof *rep);
  if (!orig || !patched || !size || orig_size != size || s_orig) return false;
  if (!memcmp(orig, patched, size)) return true;
  s_orig = orig; s_new = patched; s_size = size;
  s_seen = calloc(size, sizeof *s_seen);
  if (!s_seen) { s_orig = s_new = NULL; return false; }
  static uint8_t changed[N_ENTRIES];
  for (int i = 0; i < N_ENTRIES; i++) {
    changed[i] = trace(i) && !(kEntries[i].kind & K_SHARED);
    rep->routines += changed[i];
  }
  free(s_seen);
  s_seen = NULL;
  s_orig = s_new = NULL;
  const Entry *e = entry_at(0x818000);                /* PutItemDown */
  rep->bag = e && changed[e - kEntries];
  rep->bag_ok = at_ok(0x81803A, patched, size) && at_ok(0x818047, patched, size);
  static const uint32_t kSeeds[][2] = {                /* corn, tomato, potato, turnip, grass */
    { 0x829999, 0x8299F7 }, { 0x8299F8, 0x829A56 }, { 0x829A57, 0x829AB3 }, { 0x829AB4, 0x829B10 }, { 0x829B61, 0x829BCA },
  };
  rep->seeds_ok = true;
  for (size_t k = 0; k < sizeof kSeeds / sizeof kSeeds[0]; k++) {
    e = entry_at(kSeeds[k][0]);
    if (!e || !changed[e - kEntries]) continue;
    rep->seeds = true;
    bool front = at_in(kSeeds[k][0], kSeeds[k][1], hook_front, patched, size) || at_ok(0x82F346, patched, size);
    if (!front || !at_in(kSeeds[k][0], kSeeds[k][1], hook_sown, patched, size) || !at_in(kSeeds[k][0], kSeeds[k][1], hook_seed, patched, size))
      rep->seeds_ok = false;
  }
  if (!rep->seeds) rep->seeds_ok = false;
  e = entry_at(0x82E405);                             /* DrawSaveFileLine */
  rep->year = e && changed[e - kEntries];
  for (int i = 0; i < N_AT; i++) if (kAt[i].irm && at_matches(&kAt[i], patched, size)) rep->known = true;
  return true;
}
