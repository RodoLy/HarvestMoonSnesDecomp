/*
 * achievements.h — Recomp Achievements, RecompLauncher's achievements
 * (third_party/rl_achievements).
 *
 * The list of achievements lives on recomplauncher.com, written as rules on
 * the console's memory (WRAM, as an emulator sees it: g_ram). The game only
 * lets the library read that memory once a frame and says when a save was
 * loaded or a cheat is on. Started without RecompLauncher it does nothing.
 *
 * Logros de RecompLauncher: la lista está en recomplauncher.com, como reglas
 * sobre la memoria de la consola. Sin RecompLauncher no hace nada.
 */
#pragma once

#include <stdint.h>

void achievements_init(void);
/* once per frame, at the end of the game's frame */
void achievements_frame(const uint8_t *ram);
/* the player loaded a state of the pause menu (not the endless mod's own) */
void achievements_state_loaded(void);
void achievements_shutdown(void);
