/* update.h — a newer release on GitHub, putting it in place of this one
 * when the player says so, and "what's new" after updating (update.c). */
#pragma once
#include <stddef.h>
#include <stdbool.h>

/* Once, in the background: asks GitHub for the newest release (never the
 * ROM, never ran twice). Safe to call again; after the first call it does
 * nothing. If curl / WinHTTP is missing, or there is no network, this
 * quietly never finds anything -- no popup, no error shown to the player.
 * Started by RecompLauncher it asks nothing: that one updates the game. */
void update_check_start(void);

/* True once a newer release than this build is known, with its version
 * (without the "v") and the page to open in the browser. Keeps returning
 * true (the same two strings) until the program ends. */
bool update_available(char *ver, size_t vlen, char *url, size_t ulen);
/* That release has a package this program can put in place by itself. */
bool update_can_install(void);

/* Downloads it and puts it in place, in the background. */
enum {
  UPDATE_IDLE,         /* not asked for, or cancelled */
  UPDATE_DOWNLOADING,
  UPDATE_INSTALLING,   /* can no longer be cancelled */
  UPDATE_DONE,         /* the files are the new version's: quit and update_restart().
                          On Android: its installer is asking the player */
  UPDATE_FAILED,       /* nothing changed; update_error() says why */
};
void update_install(void);
int update_state(int *percent);          /* an UPDATE_*; how much has arrived, 0-100 */
const char *update_error(void);          /* a sentence in English, for T() */
void update_cancel(void);
bool update_cancelling(void);            /* asked to, but still waiting for the network */
void update_quit(void);                  /* before the program ends: stops it, but never with the files half changed */
void update_restart(char **argv);        /* the last thing of all: starts the new version */

/* What each version brought, from CHANGELOG.md: its versions, the newest
 * first (0 if the file is not there), and what one says, in lines (free()
 * it): NEWS_PART starts a part's name, "- " and "  - " an item, and any
 * other is a paragraph. */
#define NEWS_PART '\x01'
int news_versions(void);
const char *news_version(int i);         /* "1.0.0" */
char *news_text(int i, bool spanish);

/* The place among them of this version, the first time it opens after an
 * update (config.ini's LastSeenVersion is another), or -1. Call
 * whatsnew_dismiss() once read, so that it does not show again. */
int whatsnew_pending(void);
void whatsnew_dismiss(void);
