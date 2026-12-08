/*
 * romver.c — the other versions of the ROM (see hm_decomp.h).
 *
 * For each version, two tables made by tools/rom_align.c from the two ROMs
 * (only addresses: nothing of either ROM is in them): where each part of the
 * USA ROM is in that version, and the way back. A table lists the file
 * offsets from which on the distance changes; a part that version does not
 * have keeps the distance of the part before it.
 *
 * A version is told by the checksum in its header ($FFDC-$FFDF), which is
 * the same in every good copy of it.
 *
 * Harvest Moon (Europe), PAL: the same game in English. Its code is moved a
 * few bytes here and there (the tables in banks $80-$84 with it), and some
 * of its pictures with letters are its own (bank $9F, the title's lines).
 *
 * Bokujou Monogatari (Japan): the game in Japanese, with its own text and
 * letters (two tiles wide). Its code is moved too, a few of its routines do
 * things their own way (each has its branch in the C: hm_japanese(),
 * hm_decomp.h) and part of its RAM sits $20 lower (hm_ram_usa).
 */
#include "hm_decomp.h"

int g_hm_rom_version = HM_ROM_USA;
const HmRomShift *g_hm_rom_to, *g_hm_rom_back;
unsigned g_hm_rom_to_n, g_hm_rom_back_n;

#include "romver_europe.inc"
#include "romver_japan.inc"

static const struct {
  uint16_t complement, checksum;
  const char *name;
  const HmRomShift *to, *back;
  const unsigned *to_n, *back_n;
} kVersions[] = {
  [HM_ROM_USA]    = { 0x81C3, 0x7E3C, "Harvest Moon (USA)", NULL, NULL, NULL, NULL },
  [HM_ROM_EUROPE] = { 0x9053, 0x6FAC, "Harvest Moon (Europe)",
                      kRomToEurope, kRomFromEurope, &kRomToEurope_count, &kRomFromEurope_count },
  [HM_ROM_JAPAN]  = { 0xB159, 0x4EA6, "Bokujou Monogatari (Japan)",
                      kRomToJapan, kRomFromJapan, &kRomToJapan_count, &kRomFromJapan_count },
};

int hm_rom_identify(const uint8_t *rom, uint32_t size)
{
  if (!rom || size < 0x8000) return -1;
  uint16_t complement = (uint16_t)(rom[0x7FDC] | rom[0x7FDD] << 8);
  uint16_t checksum = (uint16_t)(rom[0x7FDE] | rom[0x7FDF] << 8);
  for (int i = 0; i < (int)(sizeof kVersions / sizeof kVersions[0]); i++)
    if (kVersions[i].complement == complement && kVersions[i].checksum == checksum) return i;
  return -1;
}

int hm_rom_select(const uint8_t *rom, uint32_t size)
{
  int v = HM_ROM_USA;
  if (rom && size >= 0x8000) {
    uint16_t complement = (uint16_t)(rom[0x7FDC] | rom[0x7FDD] << 8);
    uint16_t checksum = (uint16_t)(rom[0x7FDE] | rom[0x7FDF] << 8);
    for (int i = 0; i < (int)(sizeof kVersions / sizeof kVersions[0]); i++)
      if (kVersions[i].complement == complement && kVersions[i].checksum == checksum) v = i;
  }
  g_hm_rom_version = v;
  g_hm_rom_to = kVersions[v].to;
  g_hm_rom_back = kVersions[v].back;
  g_hm_rom_to_n = kVersions[v].to_n ? *kVersions[v].to_n : 0;
  g_hm_rom_back_n = kVersions[v].back_n ? *kVersions[v].back_n : 0;
  return v;
}

const char *hm_rom_name(int version)
{
  return version >= 0 && version < (int)(sizeof kVersions / sizeof kVersions[0]) ? kVersions[version].name : "";
}

/* LoROM: banks $00-$7D / $80-$FF, addresses $8000-$FFFF, 32 KB a bank */
uint32_t hm_rom_shift(const HmRomShift *t, unsigned n, uint32_t addr)
{
  uint8_t bank = (uint8_t)(addr >> 16);
  uint16_t a = (uint16_t)addr;
  if (a < 0x8000 || (bank & 0x7F) >= 0x7E || !n) return addr;
  uint32_t off = (uint32_t)(bank & 0x3F) << 15 | (a & 0x7FFF);
  unsigned lo = 0, hi = n;                      /* the last entry with from <= off */
  while (hi - lo > 1) { unsigned m = (lo + hi) / 2; if (t[m].from <= off) lo = m; else hi = m; }
  int64_t to = (int64_t)off + t[lo].add;
  if (to < 0 || to >= 0x200000) return addr;
  return (uint32_t)(bank & 0xC0) << 16 | (uint32_t)(to >> 15) << 16 | 0x8000 | ((uint32_t)to & 0x7FFF);
}
