/* native.h — the native build's console glue (hw.c) and host (main.c). */
#pragma once
#define HM_NATIVE_VERSION "1.5.2"
#include <stdbool.h>
#include <stdint.h>

extern uint8_t g_ram[0x20000];

bool native_hw_init(const uint8_t *rom, uint32_t rom_size, uint8_t *sram, uint32_t sram_size);
void native_set_pads(uint16_t pad1, uint16_t pad2);
/* once a frame, before anything reads the sprites the picture chip has */
void native_oam_latch(void);
void native_draw_frame(uint8_t *pixels, int field_w, int left, int right);
uint64_t native_apu_cycles(void);
void native_apu_run_to(uint64_t target);
uint32_t native_audio_samples(int16_t *out, int frames);
bool native_nmi_enabled(void);
extern void (*g_native_lag_frame)(void);
extern uint32_t g_native_ppu_flags;
#include <stddef.h>
size_t native_state_size(void);
bool native_state_size_ok(size_t size);      /* this build's, or one saved before the mods or the crop bag kept theirs */
bool native_state_save(uint8_t *buf, size_t cap);
bool native_state_load(const uint8_t *buf, size_t size);
void native_hw_reset(const uint8_t *rom, uint32_t rom_size);
