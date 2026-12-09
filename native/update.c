/* update.c — see update.h.
 *
 * The check talks to GitHub's own API (api.github.com), never anything
 * else, and only ever reads: it asks for
 * /repos/RodoLy/HarvestMoonSnesDecomp/releases/latest, which GitHub
 * already answers with the newest *full* release (never a beta, never a
 * draft), so there is no version logic to get wrong about pre-releases.
 * Windows asks it with WinHTTP (already part of Windows, so nothing new
 * to build or ship); Linux and Mac shell out to the system's own `curl`,
 * present on both by default. Either way, if it fails for any reason --
 * no network, no curl, a timeout -- update_available() just never turns
 * true. This never downloads or runs anything; opening the release page
 * is left to the player's own browser (SDL_OpenURL), and installing the
 * new build is always their own download, same as any other release. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <SDL3/SDL.h>

#include "config.h"
#include "native.h"
#include "update.h"

/* the repository's current name (it was RodriLoy/harvestmoonsnesdecomp;
 * GitHub still redirects that, but only until the old name is taken) --
 * one place, so the Windows and the curl check can't ask different ones */
#define REPO_PATH "/repos/RodoLy/HarvestMoonSnesDecomp/releases/latest"
#define REPO_API  "https://api.github.com" REPO_PATH
#define USER_AGENT "HarvestMoonNative"

#if defined(SDL_PLATFORM_ANDROID)
/* no update check, no "what's new": config_dir() is not the program's
 * folder there, and side-loaded players already go back to the page they
 * got the APK from */
void update_check_start(void) {}
bool update_available(char *ver, size_t vlen, char *url, size_t ulen) { (void)ver; (void)vlen; (void)url; (void)ulen; return false; }
bool whatsnew_pending(char *ver, size_t vlen, char *text, size_t tlen) { (void)ver; (void)vlen; (void)text; (void)tlen; return false; }
void whatsnew_dismiss(void) {}
#else

#if defined(_WIN32)
#include <windows.h>
#include <winhttp.h>
#endif

static SDL_Mutex *s_lock;
static char s_latest_ver[32], s_latest_url[256];
static bool s_have_latest;

/* a small, very deliberately dumb JSON reader: GitHub's object has both
 * fields near the start, each "name":"value" on (practically) one line,
 * so a plain substring search for the key is enough -- no library, no
 * general parser, nothing to misparse into running code */
static bool json_string(const char *json, const char *key, char *out, size_t n)
{
  char needle[64]; snprintf(needle, sizeof needle, "\"%s\"", key);
  const char *p = strstr(json, needle);
  if (!p) return false;
  p = strchr(p + strlen(needle), '"');
  if (!p) return false;
  p++;
  size_t i = 0;
  while (*p && *p != '"' && i + 1 < n) {
    if (*p == '\\' && p[1]) p++;   /* \" , \/ ... : skip the backslash, keep the next byte */
    out[i++] = *p++;
  }
  out[i] = 0;
  return i > 0;
}

/* "1.2.10" > "1.2.9": by the numbers between the dots, not as text */
static int version_cmp(const char *a, const char *b)
{
  while (*a || *b) {
    long na = strtol(a, (char **)&a, 10), nb = strtol(b, (char **)&b, 10);
    if (na != nb) return na < nb ? -1 : 1;
    if (*a == '.') a++;
    if (*b == '.') b++;
  }
  return 0;
}

#if defined(_WIN32)
static bool http_get(const char *url, char *out, size_t n)
{
  bool ok = false;
  HINTERNET hs = WinHttpOpen(L"" USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!hs) return false;
  WinHttpSetTimeouts(hs, 4000, 4000, 4000, 4000);
  HINTERNET hc = WinHttpConnect(hs, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
  if (hc) {
    HINTERNET hr = WinHttpOpenRequest(hc, L"GET", L"" REPO_PATH,
                                       NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (hr) {
      if (WinHttpSendRequest(hr, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
          && WinHttpReceiveResponse(hr, NULL)) {
        size_t got = 0;
        for (;;) {
          DWORD avail = 0;
          if (!WinHttpQueryDataAvailable(hr, &avail) || !avail) break;
          if (got + avail >= n) avail = (DWORD)(n - 1 - got);
          DWORD read = 0;
          if (!avail || !WinHttpReadData(hr, out + got, avail, &read) || !read) break;
          got += read;
          if (got + 1 >= n) break;
        }
        out[got] = 0;
        ok = got > 0;
      }
      WinHttpCloseHandle(hr);
    }
    WinHttpCloseHandle(hc);
  }
  WinHttpCloseHandle(hs);
  (void)url;   /* the host/path above are fixed, not built from this */
  return ok;
}
#else
static bool http_get(const char *url, char *out, size_t n)
{
  char cmd[512];
  snprintf(cmd, sizeof cmd, "curl -fsSL -m 6 -A '%s' '%s' 2>/dev/null", USER_AGENT, url);
  FILE *p = popen(cmd, "r");
  if (!p) return false;
  size_t got = fread(out, 1, n - 1, p);
  out[got] = 0;
  int rc = pclose(p);
  return rc == 0 && got > 0;
}
#endif

static int update_thread(void *arg)
{
  (void)arg;
  static char body[8192];
  if (http_get(REPO_API, body, sizeof body)) {
    char tag[32], url[256];
    if (json_string(body, "tag_name", tag, sizeof tag) && json_string(body, "html_url", url, sizeof url)) {
      const char *v = tag[0] == 'v' ? tag + 1 : tag;
      if (version_cmp(v, HM_NATIVE_VERSION) > 0) {
        SDL_LockMutex(s_lock);
        snprintf(s_latest_ver, sizeof s_latest_ver, "%s", v);
        snprintf(s_latest_url, sizeof s_latest_url, "%s", url);
        s_have_latest = true;
        SDL_UnlockMutex(s_lock);
      }
    }
  }
  return 0;
}

void update_check_start(void)
{
  static bool started;
  if (started) return;
  started = true;
  if (!s_lock) s_lock = SDL_CreateMutex();
  if (!s_lock) return;
  SDL_Thread *t = SDL_CreateThread(update_thread, "update-check", NULL);
  if (t) SDL_DetachThread(t);
}

bool update_available(char *ver, size_t vlen, char *url, size_t ulen)
{
  if (!s_lock) return false;
  SDL_LockMutex(s_lock);
  bool have = s_have_latest;
  if (have) { snprintf(ver, vlen, "%s", s_latest_ver); snprintf(url, ulen, "%s", s_latest_url); }
  SDL_UnlockMutex(s_lock);
  return have;
}

/* ── What's new ──────────────────────────────────────────────────────── */

/* CHANGELOG.md: "## 1.2.3" starts a version's own lines, in two languages
 * split by a line that is just "---"; the Spanish half repeats the same
 * "## 1.2.3" headers. Keeps only the bullets ("- ..."), the rest of the
 * file (the title line, the intro paragraph under a version) is prose for
 * a human reading the file, not for the few lines this shows in-game. */
static bool section(const char *md, bool spanish, const char *ver, char *out, size_t n)
{
  const char *half = spanish ? strstr(md, "\n---\n") : md;
  if (spanish) { if (!half) return false; half += 5; } else if (!half) return false;
  char needle[40]; snprintf(needle, sizeof needle, "\n## %s\n", ver);
  const char *p = strstr(half, needle);
  if (!p) return false;
  p += strlen(needle);
  const char *stop1 = strstr(p, "\n## "), *stop2 = strstr(p, "\n---");
  const char *stop = stop1 && (!stop2 || stop1 < stop2) ? stop1 : stop2;
  size_t len = stop ? (size_t)(stop - p) : strlen(p);
  size_t o = 0;
  const char *line = p, *end = p + len;
  bool any = false;
  while (line < end && o + 1 < n) {
    const char *nl = memchr(line, '\n', (size_t)(end - line));
    size_t ll = nl ? (size_t)(nl - line) : (size_t)(end - line);
    if (ll >= 2 && line[0] == '-' && line[1] == ' ') {
      const char *s = line + 2; size_t sl = ll - 2;
      if (any && o + 1 < n) out[o++] = '\n';
      if (o + 2 < n) { out[o++] = '-'; out[o++] = ' '; }
      while (sl && o + 1 < n) {               /* "**bold**" -> bold; "[t](u)" -> t */
        if (*s == '*') { s++; sl--; continue; }
        if (*s == '[') {
          const char *c = memchr(s, ']', sl);
          if (c) { size_t tl = (size_t)(c - s - 1); for (size_t i = 0; i < tl && o + 1 < n; i++) out[o++] = s[1 + i];
                    const char *rp = strchr(c, ')'); if (rp) { sl -= (size_t)(rp - s) + 1; s = rp + 1; continue; } }
        }
        /* the launcher's own font has no glyph for these two (only the
         * markdown file's human readers needed them): swap in the plain
         * ASCII a changelog writer would've used instead of '?' showing
         * up mid-sentence in the "what's new" box */
        if (sl >= 3 && (unsigned char)s[0] == 0xE2 && (unsigned char)s[1] == 0x86 && (unsigned char)s[2] == 0x92) {
          if (o + 2 < n) { out[o++] = '-'; out[o++] = '>'; }
          s += 3; sl -= 3; continue;
        }
        if (sl >= 3 && (unsigned char)s[0] == 0xE2 && (unsigned char)s[1] == 0x80 && (unsigned char)s[2] == 0x94) {
          out[o++] = '-';
          s += 3; sl -= 3; continue;
        }
        out[o++] = *s++; sl--;
      }
      any = true;
    }
    line = nl ? nl + 1 : end;
  }
  out[o] = 0;
  return any;
}

bool whatsnew_pending(char *ver, size_t vlen, char *text, size_t tlen)
{
  static bool done;
  if (done) return false;
  if (!strcmp(g_cfg.last_seen_version, HM_NATIVE_VERSION)) return false;   /* nothing skipped */
  char path[1100]; snprintf(path, sizeof path, "%sCHANGELOG.md", config_dir());
  FILE *f = fopen(path, "rb");
  if (!f) { done = true; return false; }   /* no file next to the program: say nothing, not wrongly */
  /* all of it: the Spanish half comes after the English one, past the
   * first 16 KB since 1.5.0 (a fixed buffer cut its notes short) */
  long size = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
  char *md = size > 0 && fseek(f, 0, SEEK_SET) == 0 ? malloc((size_t)size + 1) : NULL;
  size_t got = md ? fread(md, 1, (size_t)size, f) : 0;
  fclose(f);
  if (!md) { done = true; return false; }
  size_t o = 0;                            /* CRLF (a copy made on Windows) reads as LF */
  for (size_t i = 0; i < got; i++) if (md[i] != '\r') md[o++] = md[i];
  md[o] = 0;
  bool spanish = !strcmp(g_cfg.language, "es");
  bool ok = section(md, spanish, HM_NATIVE_VERSION, text, tlen);
  free(md);
  if (!ok) { done = true; return false; }
  snprintf(ver, vlen, "%s", HM_NATIVE_VERSION);
  return true;
}

void whatsnew_dismiss(void)
{
  snprintf(g_cfg.last_seen_version, sizeof g_cfg.last_seen_version, "%s", HM_NATIVE_VERSION);
  config_save();
}
#endif
