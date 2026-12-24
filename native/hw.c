/*
 * hw.c — the console around the decompiled game, for the native build.
 *
 * The game's own code is the C in src/: it runs directly, there is no
 * 65816 anywhere. What the C talks to is the rest of the console, which
 * the game's data needs as it is (the pictures are in the picture chip's
 * formats, the music is a program for the sound chip's processor):
 *   - the picture chip (PPU) and the DMA unit, drawn a line at a time;
 *   - the sound chip (APU: its SPC700 processor runs the game's music
 *     program, its DSP makes the samples);
 *   - the CPU's own registers ($42xx: NMI, the multiplier and divider, the
 *     pads) and the WRAM port ($2180).
 * These come from the recompilation's runner (snesrecomp/runner/src/snes),
 * compiled as they are; this file is the glue: the memory map, the
 * registers, and the functions the decompilation calls for the chips
 * (hm_io_read_live / hm_io_write_live / hm_apu_read / hm_apu_write).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "snes.h"
#include "ppu.h"
#include "ws_shadow.h"
#include "hm_ram.h"
#include "dma.h"
#include "apu.h"
#include "dsp.h"
#include "saveload.h"

#include "hm_decomp.h"
#include "mods.h"
#include "native.h"
#include "mods.h"

/* ── What the decompilation expects (hm_decomp.h) ─────────────────────── */
uint8_t g_ram[0x20000];
const uint8_t *g_rom;
uint8_t *g_hm_dma_regs;               /* NULL: the DMA registers are the chip's */
uint8_t *g_hm_sram;
uint32_t g_hm_sram_size;
int g_hm_io_live = 1;                 /* the chips' registers are really written */
HmApuReplay *g_hm_apu;

/* ── What the runner's chips expect ───────────────────────────────────── */
Snes *g_snes;
Ppu *g_ppu;
int snes_frame_counter;
unsigned char g_snesrecomp_last_hdmaen;
uint64_t g_apu_timer0_total_ticks;
void RtlApuLock(void) {}
void RtlApuUnlock(void) {}

static uint32_t s_rom_size;
static uint16_t s_pad[2];             /* the pads as the auto-read latched them */
static bool s_nmi_flag;               /* RDNMI bit 7 */
static uint64_t s_apu_cycles;         /* run so far */

/* ── The memory map (LoROM) ───────────────────────────────────────────── */
static uint8_t hm_cart_read(uint8_t bank, uint16_t a)
{
  uint8_t b = bank & 0x7F;
  if (a >= 0x8000 && b < 0x7E)
    return g_rom[(((uint32_t)(b & 0x3F) << 15) | (a & 0x7FFF)) % s_rom_size];
  if (b >= 0x70 && b < 0x7E && a < 0x8000 && g_hm_sram)
    return g_hm_sram[(((uint32_t)(b & 0xF) << 15) | a) & (g_hm_sram_size - 1)];
  return 0;
}
static void hm_cart_write(uint8_t bank, uint16_t a, uint8_t v)
{
  uint8_t b = bank & 0x7F;
  if (b >= 0x70 && b < 0x7E && a < 0x8000 && g_hm_sram)
    g_hm_sram[(((uint32_t)(b & 0xF) << 15) | a) & (g_hm_sram_size - 1)] = v;
}

/* ── The sound chip ───────────────────────────────────────────────────── */
static void apu_run(uint32_t cycles)
{
  Apu *apu = g_snes->apu;
  for (uint32_t i = 0; i < cycles; i++) apu_cycle(apu);
  s_apu_cycles += cycles;
}
uint64_t native_apu_cycles(void) { return s_apu_cycles; }
void native_apu_run_to(uint64_t target)
{
  if (target > s_apu_cycles) apu_run((uint32_t)(target - s_apu_cycles));
}
uint32_t native_audio_samples(int16_t *out, int frames)
{
  return dsp_getSamples(g_snes->apu->dsp, out, frames);
}
/* A loop waiting for the chip's answer: the chip runs meanwhile, about
 * 4 of its cycles a turn of such a loop. When the waiting adds up to a
 * frame, the frame ends there as on the console (native_lag_frame: the
 * picture, the pads, and the NMI interrupting the wait), so the screen,
 * the sound and the NMI's own work (the pads, the random numbers) keep
 * their pace through long waits. */
void (*g_native_lag_frame)(void);
static uint32_t s_wait;
enum { SPC_PER_FRAME = 17039, SPC_PER_POLL = 4 };
uint8_t hm_apu_read(uint16_t reg)
{
  apu_run(SPC_PER_POLL);
  s_wait += SPC_PER_POLL;
  if (s_wait >= SPC_PER_FRAME && g_native_lag_frame) {
    s_wait = 0;
    g_native_lag_frame();
  }
  return g_snes->apu->outPorts[reg & 3];
}
bool native_nmi_enabled(void) { return g_snes->nmiEnabled; }
void hm_apu_write(uint16_t reg, uint8_t v)
{
  apu_writePortNow(g_snes->apu, (uint8_t)(reg & 3), v);
}

/* ── The CPU's registers ──────────────────────────────────────────────── */
static uint8_t cpu_reg_read(uint16_t reg)
{
  Snes *s = g_snes;
  switch (reg) {
  case 0x4210: { uint8_t v = (uint8_t)(0x02 | (s_nmi_flag ? 0x80 : 0)); s_nmi_flag = false; return v; }
  case 0x4211: return 0;
  case 0x4212: return 0x80;            /* in the vertical blank, the pads read */
  case 0x4213: return 0;
  case 0x4214: return (uint8_t)s->divideResult;
  case 0x4215: return (uint8_t)(s->divideResult >> 8);
  case 0x4216: return (uint8_t)s->multiplyResult;
  case 0x4217: return (uint8_t)(s->multiplyResult >> 8);
  case 0x4218: return (uint8_t)s_pad[0];
  case 0x4219: return (uint8_t)(s_pad[0] >> 8);
  case 0x421A: return (uint8_t)s_pad[1];
  case 0x421B: return (uint8_t)(s_pad[1] >> 8);
  default: return 0;
  }
}
static void cpu_reg_write(uint16_t reg, uint8_t v)
{
  Snes *s = g_snes;
  switch (reg) {
  case 0x4200:
    s->nmiEnabled = v & 0x80; s->vIrqEnabled = v & 0x20; s->hIrqEnabled = v & 0x10;
    s->autoJoyRead = v & 1;
    break;
  case 0x4202: s->multiplyA = v; break;
  case 0x4203: s->multiplyResult = (uint16_t)(s->multiplyA * v); break;
  case 0x4204: s->divideA = (uint16_t)((s->divideA & 0xFF00) | v); break;
  case 0x4205: s->divideA = (uint16_t)((s->divideA & 0x00FF) | v << 8); break;
  case 0x4206:
    if (v == 0) { s->divideResult = 0xFFFF; s->multiplyResult = s->divideA; }
    else { s->divideResult = (uint16_t)(s->divideA / v); s->multiplyResult = (uint16_t)(s->divideA % v); }
    break;
  case 0x4207: s->hTimer = (uint16_t)((s->hTimer & 0x100) | v); break;
  case 0x4208: s->hTimer = (uint16_t)((s->hTimer & 0x0FF) | (v & 1) << 8); break;
  case 0x4209: s->vTimer = (uint16_t)((s->vTimer & 0x100) | v); break;
  case 0x420A: s->vTimer = (uint16_t)((s->vTimer & 0x0FF) | (v & 1) << 8); break;
  case 0x420B:                         /* a DMA: done at once */
    dma_startDma(s->dma, v, false);
    while (dma_cycle(s->dma)) {}
    break;
  case 0x420C:
    g_snesrecomp_last_hdmaen = v;
    dma_startDma(s->dma, v, true);
    break;
  default: break;
  }
}

/* ── The buses the DMA unit uses (the runner's snes.h) ────────────────── */
uint8_t snes_readBBus(Snes *s, uint8_t adr)
{
  if (adr < 0x40) return ppu_read(g_ppu, adr);
  if (adr < 0x80) return s->apu->outPorts[adr & 3];
  if (adr == 0x80) { uint8_t v = s->ram[s->ramAdr++]; s->ramAdr &= 0x1FFFF; return v; }
  return 0;
}
void snes_writeBBus(Snes *s, uint8_t adr, uint8_t val)
{
  if (adr < 0x40) { ppu_write(g_ppu, adr, val); return; }
  if (adr < 0x80) { apu_writePortNow(s->apu, adr & 3, val); return; }
  switch (adr) {
  case 0x80: s->ram[s->ramAdr] = val; s->ramAdr = (s->ramAdr + 1) & 0x1FFFF; break;
  case 0x81: s->ramAdr = (s->ramAdr & 0x1FF00) | val; break;
  case 0x82: s->ramAdr = (s->ramAdr & 0x100FF) | (uint32_t)val << 8; break;
  case 0x83: s->ramAdr = (s->ramAdr & 0x0FFFF) | (uint32_t)(val & 1) << 16; break;
  }
}
uint8_t snes_read(Snes *s, uint32_t adr)
{
  uint8_t bank = (uint8_t)(adr >> 16);
  uint16_t a = (uint16_t)adr;
  if (bank == 0x7E || bank == 0x7F) return s->ram[((uint32_t)(bank & 1) << 16) | a];
  if ((bank & 0x7F) < 0x40) {
    if (a < 0x2000) return s->ram[a];
    if (a >= 0x2100 && a < 0x2200) return snes_readBBus(s, (uint8_t)a);
    if (a >= 0x4200 && a < 0x4220) return cpu_reg_read(a);
    if (a >= 0x4300 && a < 0x4380) return dma_read(s->dma, a);
  }
  return hm_cart_read(bank, a);
}
void snes_write(Snes *s, uint32_t adr, uint8_t val)
{
  uint8_t bank = (uint8_t)(adr >> 16);
  uint16_t a = (uint16_t)adr;
  if (bank == 0x7E || bank == 0x7F) { s->ram[((uint32_t)(bank & 1) << 16) | a] = val; return; }
  if ((bank & 0x7F) < 0x40) {
    if (a < 0x2000) { s->ram[a] = val; return; }
    if (a >= 0x2100 && a < 0x2200) { snes_writeBBus(s, (uint8_t)a, val); return; }
    if (a >= 0x4200 && a < 0x4220) { cpu_reg_write(a, val); return; }
    if (a >= 0x4300 && a < 0x4380) { dma_write(s->dma, a, val); return; }
  }
  hm_cart_write(bank, a, val);
}

/* ── The decompilation's chip calls (hm_decomp.h) ─────────────────────── */
uint8_t hm_io_read_live(uint16_t reg)
{
  if (reg >= 0x2100 && reg < 0x2200) return snes_readBBus(g_snes, (uint8_t)reg);
  if (reg >= 0x4200 && reg < 0x4220) return cpu_reg_read(reg);
  if (reg >= 0x4300 && reg < 0x4380) return dma_read(g_snes->dma, reg);
  return 0;
}
void hm_io_write_live(uint16_t reg, uint8_t v)
{
  if (reg >= 0x2100 && reg < 0x2200) snes_writeBBus(g_snes, (uint8_t)reg, v);
  else if (reg >= 0x4200 && reg < 0x4220) cpu_reg_write(reg, v);
  else if (reg >= 0x4300 && reg < 0x4380) dma_write(g_snes->dma, reg, v);
}
uint8_t hm_io_read(uint16_t reg) { return cpu_reg_read(reg); }

/* ── Start, frames ────────────────────────────────────────────────────── */
bool native_hw_init(const uint8_t *rom, uint32_t rom_size, uint8_t *sram, uint32_t sram_size)
{
  g_rom = rom; s_rom_size = rom_size; hm_rom_select(rom, rom_size);   /* USA, or another version (romver.c) */
  g_hm_sram = sram; g_hm_sram_size = sram_size;
  g_snes = calloc(1, sizeof(Snes));
  if (!g_snes) return false;
  g_snes->ram = g_ram;
  g_snes->ppu = g_ppu = ppu_init();
  g_snes->apu = apu_init();
  g_snes->dma = dma_init(g_snes);
  if (!g_ppu || !g_snes->apu || !g_snes->dma) return false;
  ppu_reset(g_ppu);
  apu_reset(g_snes->apu);
  dma_reset(g_snes->dma);
  return true;
}

/* kPpuRenderFlags_*: 1 the fast renderer, 8 no limit of sprites per line */
uint32_t g_native_ppu_flags = 1 | 8;
void native_set_pads(uint16_t pad1, uint16_t pad2) { s_pad[0] = pad1; s_pad[1] = pad2; }

/* The field: from the PPU's state as the frame's code left it, HDMA
 * started from $420C, lines 1-224 (the visible ones) into `pixels`
 * (field_w x 224, 32-bit BGRX). field_w is 256, or wider for widescreen:
 * then the 256 are in the middle and `left` / `right` columns of the
 * margins are drawn (the rest of them black). */
/* The sprites' whole X and Y (g_hm_oam_x, PrepareOAMData), as they were when the
 * picture chip's own list was sent: the game prepares the next frame's list
 * before this one is drawn, and sends it right after (the NMI). */
static int16_t s_oam_x[128], s_oam_x_next[128], s_oam_y[128], s_oam_y_next[128];
static uint32_t s_oam_sent;
void native_oam_latch(void)
{
  if (g_ppu->oamWriteCount != s_oam_sent) { memcpy(s_oam_x, s_oam_x_next, sizeof s_oam_x); memcpy(s_oam_y, s_oam_y_next, sizeof s_oam_y); }
  s_oam_sent = g_ppu->oamWriteCount;
  memcpy(s_oam_x_next, g_hm_oam_x, sizeof s_oam_x_next);
  memcpy(s_oam_y_next, g_hm_oam_y, sizeof s_oam_y_next);
  PpuSetWideOam(g_ppu, s_oam_x, 0);
  PpuSetTallOam(g_ppu, s_oam_y);
}
/* The map's columns past video memory's ring: 120 pixels beyond each side of
 * the game's 256 (the ring's 128, less the tile being replaced) come from it,
 * the rest from the map in WRAM. shift: the drawing's camera. tall: rows past
 * the 224 too (the ring has 120 pixels more above and below them as well). */
static void wide_map(int shift, bool tall)
{
  int cols, rows;
  const uint8_t *map = mods_ws_map(&cols, &rows);
  if (!map) { WsShadowSetMap(0, NULL); return; }
  int cam = (int16_t)hm_rd16(g_ram, HM_CAM_X), c = (cam & ~0x3ff) | (g_ppu->hScroll[0] & 0x3ff);
  if (c - cam > 512) c -= 1024;
  else if (cam - c > 512) c += 1024;
  WsShadowMap m = { .entries = map, .cols = cols, .rows = rows, .stride = cols, .world_x = c + shift,
                    .ring_x0 = -120 - shift, .ring_x1 = 256 + 120 - 8 - shift, .ring_y0 = 0, .ring_y1 = 1024 };
  if (tall) {
    int y = g_ppu->vScroll[0] & 0x3ff;
    m.ring_y0 = y - 120; m.ring_y1 = y + 224 + 120 - 8;
  }
  WsShadowSetMap(0, &m);
}
void native_draw_frame(uint8_t *pixels, int field_w, int left, int right)
{
  int budget = (field_w - 256) / 2;
  uint32_t flags = g_native_ppu_flags | (budget ? 1u : 0u);   /* the margins need the fast renderer */
  PpuBeginDrawing(g_ppu, pixels, (size_t)field_w * 4, flags);
  PpuSetExtraSpace(g_ppu, (uint16_t)budget);
  if (budget) {
    PpuSetExtraSideSpace(g_ppu, left, right, 0);
    /* the renderer writes only the columns it is given: black the closed
     * part of the margins, which would keep an older frame */
    for (int y = 0; y < 224; y++) {
      uint32_t *row = (uint32_t *)(pixels + (size_t)y * field_w * 4);
      for (int x = 0; x < budget - left; x++) row[x] = 0;
      for (int x = budget + 256 + right; x < field_w; x++) row[x] = 0;
    }
    wide_map(mods_ws_shift(NULL), false);
    if (left || right) PpuSetWidescreenLayerClamp(g_ppu, mods_ws_clamp());   /* kept in the 256: BG3 (the text, the clock), more on some screens */
    PpuSetWidescreenLayerMirror(g_ppu, (left || right) ? mods_ws_mirror() : 0);   /* margins reflected from the picture */
  } else {
    WsShadowSetMap(0, NULL);                        /* turned off while playing: none of the wide view's map */
  }
  Dma *dma = g_snes->dma;
  dma_startDma(dma, g_snesrecomp_last_hdmaen, true);
  dma_initHdma(dma);
  dma_primeHdmaFirstLine(dma);
  /* a panorama drawn with its camera kept inside it (mods_ws_bg1_camera);
   * the game's own scroll is put back afterwards */
  int lo, hi, keep = -1;
  /* the wide view's camera: BG1, BG2 if it goes with it, and the sprites */
  bool bg2 = false;
  int shift = budget ? mods_ws_shift(&bg2) : 0;
  uint16_t scroll[2] = { g_ppu->hScroll[0], g_ppu->hScroll[1] };
  PpuSetWideOam(g_ppu, budget ? s_oam_x : NULL, shift);
  if (budget && (left || right) && mods_ws_bg1_camera(&lo, &hi)) {
    keep = g_ppu->hScroll[0];
    int hs = keep & 0x1FF;
    if (hs < lo) hs = lo;
    if (hs > hi) hs = hi;
    g_ppu->hScroll[0] = (uint16_t)((keep & ~0x1FF) | hs);
  }
  if (shift) {
    g_ppu->hScroll[0] = (uint16_t)((g_ppu->hScroll[0] + shift) & 0x3FF);
    if (bg2) g_ppu->hScroll[1] = (uint16_t)((g_ppu->hScroll[1] + shift) & 0x3FF);
  }
  for (int line = 1; line <= 224; line++) {
    g_snes->vPos = (uint16_t)line;
    ppu_runLine(g_ppu, line);
    dma_doHdma(dma);
  }
  if (keep >= 0) g_ppu->hScroll[0] = (uint16_t)keep;
  if (shift) { g_ppu->hScroll[0] = scroll[0]; g_ppu->hScroll[1] = scroll[1]; }
}
/* anything of BG3 on the screen? (Between talks the game shows its lower
 * half, which is empty.) */
static bool text_anywhere(void)
{
  const Ppu *p = g_ppu;
  const uint16_t *v = p->vram;
  int map = PPU_bgTilemapAdr(p, 2), tiles = PPU_bgTileAdr(p, 2), last = -1;
  int wide = PPU_bgTilemapWider(p, 2) ? 63 : 31, high = PPU_bgTilemapHigher(p, 2) ? 63 : 31;
  int x0 = p->hScroll[2] >> 3, y0 = (p->vScroll[2] + 1) >> 3;
  for (int i = 0; i < 33 * 29; i++) {
    int x = (x0 + i % 33) & wide, y = (y0 + i / 33) & high;
    int at = map + (y & 31) * 32 + (x & 31) + (x & 32 ? 0x400 : 0) + (y & 32 ? (wide == 63 ? 0x800 : 0x400) : 0);
    int t = v[at & 0x7FFF] & 0x3FF;
    if (t == last) continue;
    last = t;
    uint16_t ink = 0;
    for (int j = 0; j < 8; j++) ink |= v[(tiles + t * 8 + j) & 0x7FFF];
    if (ink) return true;
  }
  return false;
}
/* The layers. The map: every line of the view, from the same registers (the
 * game has no raster effects: $420C stays 0), with BG1, the sprites and BG2
 * moved as the view asks, and without BG3. The text: BG3 alone. */
bool native_draw_view(uint32_t *map, uint32_t *text)
{
  const ModsView *v = mods_view();
  Ppu *p = g_ppu;
  int b = (v->w - 256) / 2;
  size_t pitch = (size_t)v->w * 4;
  bool bg2 = false;
  int shift = mods_ws_shift(&bg2);
  uint16_t h0 = p->hScroll[0], h1 = p->hScroll[1], v1 = p->vScroll[1];
  uint8_t screen[2] = { p->screenEnabled[0], p->screenEnabled[1] };
  enum { BG3 = 1 << 2 };

  dma_startDma(g_snes->dma, g_snesrecomp_last_hdmaen, true);
  PpuBeginDrawing(p, (uint8_t *)map, pitch, g_native_ppu_flags | 1u);
  PpuSetExtraSpace(p, (uint16_t)b);
  PpuSetExtraSideSpace(p, v->l, v->r, 0);
  PpuSetWidescreenLayerClamp(p, 0);
  PpuSetWidescreenLayerMirror(p, 0);
  wide_map(shift, true);
  PpuSetWideOam(p, s_oam_x, shift);
  p->hScroll[0] = (uint16_t)((h0 + shift) & 0x3FF);
  if (bg2) {
    p->hScroll[1] = (uint16_t)((h1 + shift) & 0x3FF);
    p->vScroll[1] = (uint16_t)((v1 + v->bg2_y) & 0x3FF);
  } else {
    p->vScroll[1] = (uint16_t)((v1 - v->y0 - (v->h - 224) / 2) & 0x3FF);   /* a still picture: in the middle */
  }
  p->screenEnabled[0] = screen[0] & ~BG3; p->screenEnabled[1] = screen[1] & ~BG3;
  PpuBeginView(p);
  for (int y = 0; y < v->h; y++) {
    uint32_t *row = map + (size_t)y * v->w;
    if (y < v->top || y >= v->bottom) { memset(row, 0, pitch); continue; }
    for (int x = 0; x < b - v->l; x++) row[x] = 0;
    for (int x = b + 256 + v->r; x < v->w; x++) row[x] = 0;
    PpuRunViewLine(p, v->y0 + y + 1, (uint8_t *)row);
  }
  WsShadowSetMap(0, NULL);
  p->hScroll[0] = h0; p->hScroll[1] = h1; p->vScroll[1] = v1;

  bool any = false;
  if (PPU_forcedBlank(p) || !(screen[0] & BG3) || !text_anywhere()) {
    p->screenEnabled[0] = screen[0]; p->screenEnabled[1] = screen[1];
    PpuSetWideOam(p, s_oam_x, 0);
    return false;
  }
  PpuBeginDrawing(p, (uint8_t *)text, 256 * 4, g_native_ppu_flags | 1u);
  PpuSetExtraSpace(p, 0);
  p->screenEnabled[0] = screen[0] & BG3; p->screenEnabled[1] = 0;
  for (int y = 0; y < 224; y++) {
    uint32_t *row = text + 256 * y;
    ppu_runLine(p, y + 1);
    for (int x = 0; x < 256; x++) {
      bool ink = (p->bgBuffers[0].data[kPpuExtraLeftRight + x] & 0xFF) != 0;
      row[x] = ink ? 0xFF000000u | row[x] : 0;
      any |= ink;
    }
  }
  p->screenEnabled[0] = screen[0]; p->screenEnabled[1] = screen[1];
  PpuSetWideOam(p, s_oam_x, 0);
  return any;
}
/* the vertical blank's own work */
void native_frame_done(void)
{
  g_snes->vPos = 225;
  ppu_checkOverscan(g_ppu);
  ppu_handleVblank(g_ppu);
  s_nmi_flag = true;
  s_wait = 0;
  snes_frame_counter++;
}

/* ── The whole machine in memory (save states, the endless game) ─────────
 * WRAM, the picture chip, the DMA unit, the sound chip (its RAM, SPC700 and
 * DSP) and the CPU's own registers. The CPU registers of the game's code
 * (HmRegs) are the host's to keep. */
typedef struct { SaveLoadInfo sli; uint8_t *p; size_t pos, cap; bool load, err; } MemSli;
static void mem_func(SaveLoadInfo *i, void *data, size_t n)
{
  MemSli *m = (MemSli *)i;
  if (m->p && m->pos + n > m->cap) { m->err = true; return; }
  if (m->p) { if (m->load) memcpy(data, m->p + m->pos, n); else memcpy(m->p + m->pos, data, n); }
  m->pos += n;
}
#define SL(m, x) mem_func(&(m)->sli, &(x), sizeof(x))
static void machine_saveload(MemSli *m)
{
  Snes *s = g_snes;
  mem_func(&m->sli, g_ram, sizeof g_ram);
  SL(m, s->ramAdr); SL(m, s->nmiEnabled); SL(m, s->hIrqEnabled); SL(m, s->vIrqEnabled);
  SL(m, s->autoJoyRead); SL(m, s->hTimer); SL(m, s->vTimer); SL(m, s->multiplyA);
  SL(m, s->multiplyResult); SL(m, s->divideA); SL(m, s->divideResult);
  SL(m, s_nmi_flag); SL(m, s_wait); SL(m, g_snesrecomp_last_hdmaen);
  ppu_saveload(g_ppu, &m->sli);
  dma_saveload(s->dma, &m->sli);
  apu_saveload(s->apu, &m->sli);
}
/* After the machine, the mods' own memory (mods_saveload: the suitors'
 * love, a scene of theirs going on...), then the crop bag's (what is in
 * it: without it a state loaded from before an egg went into the bag
 * gave the egg on the ground and in the bag), then how many of each the
 * bag's places hold, then the cows fed by hand today, then the sprites'
 * whole places (without them a person far from the original's view showed on
 * the other side of it for two frames). A part comes after the ones
 * before it, so a state saved before one was kept is the first parts
 * alone (the machine alone, or without the bag) and still loads: the mods
 * are told which parts it carried (mods_state_loaded). */
static void mods_part(MemSli *m) { mods_saveload(&m->sli); }
static void bag_part(MemSli *m) { mods_bag_saveload(&m->sli); }
static void bag_counts_part(MemSli *m) { mods_bag_counts_saveload(&m->sli); }   /* how many of each */
static void feed_part(MemSli *m) { mods_feed_saveload(&m->sli); }   /* the cows fed by hand */
static void oam_part(MemSli *m)
{
  SL(m, g_hm_oam_x); SL(m, g_hm_oam_y);
  SL(m, s_oam_x); SL(m, s_oam_x_next); SL(m, s_oam_y); SL(m, s_oam_y_next);
}
/* a state from before that part: their places as the console reads them */
static void oam_from_the_chip(void)
{
  PpuSetWideOam(g_ppu, NULL, 0); PpuSetTallOam(g_ppu, NULL);
  for (int i = 0; i < 128; i++) {
    int y = PpuOamY(g_ppu, i);
    g_hm_oam_x[i] = (int16_t)PpuOamX(g_ppu, i);
    g_hm_oam_y[i] = (int16_t)(y >= 224 || y <= -16 ? kPpuOamNowhere : y);   /* 240: a slot not in use */
  }
  memcpy(s_oam_x, g_hm_oam_x, sizeof s_oam_x); memcpy(s_oam_x_next, g_hm_oam_x, sizeof s_oam_x);
  memcpy(s_oam_y, g_hm_oam_y, sizeof s_oam_y); memcpy(s_oam_y_next, g_hm_oam_y, sizeof s_oam_y);
  PpuSetWideOam(g_ppu, s_oam_x, 0); PpuSetTallOam(g_ppu, s_oam_y);
}
static void (*const kParts[])(MemSli *) = { machine_saveload, mods_part, bag_part, bag_counts_part, feed_part, oam_part };
enum { PARTS = sizeof kParts / sizeof kParts[0] };
static size_t part_size(void (*part)(MemSli *))
{
  MemSli m = { { mem_func, NULL }, NULL, 0, 0, false, false };
  part(&m);
  return m.pos;
}
/* how many parts, from the first, a state of this size holds (0: no count fits) */
static int state_parts(size_t size)
{
  size_t sum = 0;
  for (int n = 0; n < PARTS; n++) {
    sum += part_size(kParts[n]);
    if (size == sum) return n + 1;
  }
  return 0;
}
size_t native_state_size(void)
{
  size_t sum = 0;
  for (int n = 0; n < PARTS; n++) sum += part_size(kParts[n]);
  return sum;
}
bool native_state_size_ok(size_t size) { return state_parts(size) != 0; }
bool native_state_save(uint8_t *buf, size_t cap)
{
  MemSli m = { { mem_func, NULL }, buf, 0, cap, false, false };
  for (int n = 0; n < PARTS; n++) kParts[n](&m);
  return !m.err;
}
bool native_state_load(const uint8_t *buf, size_t size)
{
  int parts = state_parts(size);
  if (!parts) return false;
  MemSli m = { { mem_func, NULL }, (uint8_t *)buf, 0, size, true, false };
  for (int n = 0; n < parts; n++) kParts[n](&m);
  if (m.err) return false;
  mods_state_loaded(parts >= 2, parts >= 3, parts >= 4, parts >= 5);
  if (parts < 6) oam_from_the_chip();
  s_oam_sent = g_ppu->oamWriteCount;
  return true;
}

/* A new start (another ROM, a reset): the chips as at power on. */
void native_hw_reset(const uint8_t *rom, uint32_t rom_size)
{
  g_rom = rom; s_rom_size = rom_size; hm_rom_select(rom, rom_size);   /* USA, or another version (romver.c) */
  memset(g_ram, 0, sizeof g_ram);
  ppu_reset(g_ppu);
  apu_reset(g_snes->apu);
  dma_reset(g_snes->dma);
  Snes *s = g_snes;
  s->ramAdr = 0; s->nmiEnabled = s->hIrqEnabled = s->vIrqEnabled = s->autoJoyRead = false;
  s->multiplyA = 0; s->multiplyResult = 0; s->divideA = 0; s->divideResult = 0;
  s_nmi_flag = false; s_wait = 0; g_snesrecomp_last_hdmaen = 0;
  s_pad[0] = s_pad[1] = 0;
}

/* tests (HM_DUMP_VRAM): VRAM, CGRAM, OAM and the high OAM, one after the other */
void native_dump_ppu(FILE *f)
{
  fwrite(g_ppu->vram, 1, sizeof g_ppu->vram, f); fwrite(g_ppu->cgram, 1, sizeof g_ppu->cgram, f);
  fwrite(g_ppu->oam, 1, sizeof g_ppu->oam, f); fwrite(g_ppu->highOam, 1, sizeof g_ppu->highOam, f);
}
