/* update.h — a newer release on GitHub, and "what's new" after updating
 * (update.c). Desktop only (Windows, Mac, Linux); on Android this is a
 * no-op, so every function here is safe to call from anywhere. */
#pragma once
#include <stddef.h>
#include <stdbool.h>

/* Once, in the background: asks GitHub for the newest release (never the
 * ROM, never ran twice). Safe to call again; after the first call it does
 * nothing. If curl / WinHTTP is missing, or there is no network, this
 * quietly never finds anything -- no popup, no error shown to the player. */
void update_check_start(void);

/* True once a newer release than this build is known, with its version
 * (without the "v") and the page to open in the browser. Keeps returning
 * true (the same two strings) until the program ends. */
bool update_available(char *ver, size_t vlen, char *url, size_t ulen);

/* True once per run, the first time this version plays, if CHANGELOG.md
 * (next to the program) lists it and it is newer than config.ini's
 * LastSeenVersion. Fills `ver` ("1.0.0") and `text` (the section's own
 * lines, in the launcher's language, wrapped by the caller). Call
 * whatsnew_dismiss() once shown so it does not show again this version. */
bool whatsnew_pending(char *ver, size_t vlen, char *text, size_t tlen);
void whatsnew_dismiss(void);
