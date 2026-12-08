/*
 * achievements.c — Recomp Achievements (see achievements.h).
 *
 * Most of the list's achievements are rules on the console's memory. Two are
 * events this file fires, because with the mods on they also happen outside
 * that memory: the male suitors and the Goddess keep their hearts and their
 * weddings in the port's own variables (g_hm_suitor..., g_hm_goddess...).
 *   "heart_event": a girl's heart event (200 hearts) or a man's (his event
 *                  over, suitors.c);
 *   "married":     married to a girl, to one of the men or to the Goddess.
 * What a diary already had when it loads is told as earlier (never Ranked).
 *
 * Fair play: only the real cheats (infinite money and stamina, frozen clock,
 * full stock and bags, chosen weather) and the pause menu's states make the
 * session's unlocks Casual. The improvements, the mods that change the story
 * (male suitors, the Goddess, endless play...) and fast forward do not.
 */
#include "achievements.h"

#include <string.h>

#include "config.h"
#include "goddess.h"
#include "hm_decomp.h"
#include "hm_ram.h"
#include "hm_vars.h"
#include "native.h"
#include "rl_achievements.h"

enum { GIRL_EVENT_HEARTS = 200, SUITOR_MARRIED = 0x10 };

static bool s_on, s_diary, s_cheats_told, s_heart_told, s_married_told;

/* The SNES as RetroAchievements and the lists number it: $7E:0000-$7F:FFFF,
 * the 128 KB of WRAM, at 0x00000-0x1FFFF, which is g_ram as it is. */
static uint32_t read_wram(uint32_t address, uint8_t *buf, uint32_t n, void *ud)
{
  (void)ud;
  if (address >= sizeof g_ram || n > sizeof g_ram - address) return 0;
  memcpy(buf, g_ram + address, n);
  return n;
}

static bool cheats_on(void)
{
  const Config *c = &g_cfg;
  return c->money || c->stamina || c->freeze_clock || c->stock || c->bags || c->weather != WEATHER_STOCK;
}

static bool heart_event(const uint8_t *ram)
{
  for (int i = 0; i < 5; i++)
    if (hm_rd16(ram, HM_HEARTS_BASE + 2 * i) >= GIRL_EVENT_HEARTS) return true;
  return g_hm_suitor_events != 0;
}

static bool married(const uint8_t *ram)
{
  return (hm_rd16(ram, HM_FLAGS_66) & 0x001F) || (g_hm_suitor_wed & SUITOR_MARRIED) ||
         (g_hm_goddess_flags & GODDESS_MARRIED);
}

/* told once: live (it just happened) or earlier (the diary had it) */
static void tell(bool now, bool live, bool *told, const char *name)
{
  if (*told || !now) return;
  if (live) rl_ach_event(name);
  else rl_ach_event_earlier(name);
  *told = true;
}

void achievements_init(void)
{
  if (s_on) return;
  /* the catalog id is the launcher's (its developer hub); without it the
   * launcher goes by the game it started, so only the version is given */
  rl_ach_set_info(NULL, HM_NATIVE_VERSION);
  rl_ach_init("snes", read_wram, NULL);
  s_on = true;
}

void achievements_frame(const uint8_t *ram)
{
  if (!s_on) return;
  /* a diary loaded (the farm's data appears): the library keeps unlocks
   * right after it from counting as Ranked */
  bool diary = hm_diary_loaded(ram);
  bool loading = diary && !s_diary;
  if (loading) rl_ach_save_loaded();
  if (!diary && s_diary) s_heart_told = s_married_told = false;   /* back to the title: another diary may come */
  s_diary = diary;
  if (diary) {
    tell(heart_event(ram), !loading, &s_heart_told, "heart_event");
    tell(married(ram), !loading, &s_married_told, "married");
  }
  /* a cheat turned on, at start or later in the pause menu: once is enough,
   * the whole session is Casual from then on */
  if (!s_cheats_told && cheats_on()) {
    rl_ach_casual("cheats");
    s_cheats_told = true;
  }
  rl_ach_frame();
}

void achievements_state_loaded(void)
{
  if (!s_on) return;
  rl_ach_casual("save_state");
  rl_ach_save_loaded();
  /* the state may hold a different story: look again, as earlier */
  s_diary = false;
}

void achievements_shutdown(void)
{
  if (!s_on) return;
  rl_ach_shutdown();
  s_on = false;
}
