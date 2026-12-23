/* net.h — a file from the internet (net.c): GitHub's answer about the newest
 * release, and that release's package. HTTPS, by each system's own means:
 * WinHTTP on Windows, curl on Linux and Mac, Java's on Android. */
#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <SDL3/SDL.h>

/* How a download goes, looked at from the drawing's thread. */
typedef struct {
  SDL_AtomicInt got;       /* bytes that have arrived */
  SDL_AtomicInt cancel;    /* 1: stop */
  int size;                /* how many there should be; more than that is an error */
} NetProgress;

/* A short text into `out` (ended with a 0). false: no network, or it did not
 * fit. Waits: never call it from the drawing's thread. */
bool net_get(const char *url, char *out, size_t n);
/* A file onto the disk. false: it did not finish (or was cancelled). */
bool net_download(const char *url, const char *path, NetProgress *p);
#ifdef SDL_PLATFORM_ANDROID
/* Opens Android's own installer, which asks the player, on the app that was
 * downloaded (update.apk in the app's cache). */
bool net_android_install(void);
#endif
