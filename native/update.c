/* update.c — see update.h.
 *
 * The check asks GitHub's own API for this repository's newest *full*
 * release (never a beta, never a draft), and only reads. If it fails for
 * any reason -- no network, no curl, a timeout -- update_available() just
 * never turns true.
 *
 * Only when the player says so (Update, on the launcher's sign) is the new
 * version put in place, on a thread of its own:
 *   1. this system's package is downloaded from the release (net.c) into
 *      WORK_NAME, beside the program, and checked against the size and
 *      the SHA-256 GitHub gives for it: anything else is thrown away;
 *   2. it is unpacked there, with the system's tar;
 *   3. each of its files takes the place of the old one, which is moved
 *      into the same folder, the program itself last (a program that is
 *      running can be moved, also on Windows). If one cannot, every file
 *      goes back where it was: never half of each version;
 *   4. the program ends and the new one starts (update_restart); its first
 *      check deletes WORK_NAME.
 * The package has nothing of the player's (config.ini, keybinds.ini, the
 * ROM, the diaries, the states, the mods), so all of that stays.
 *
 * On Android the package is the app, and only Android's installer can put
 * it in place: it asks the player, and it only takes an app signed with
 * the same key.
 *
 * Where there is no package for this system, or the program is in a copy
 * of the source (build.bat), Update opens the release's page instead. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <SDL3/SDL.h>

#include "config.h"
#include "native.h"
#include "net.h"
#include "update.h"

#if defined(_WIN32)
#include <windows.h>
#elif !defined(SDL_PLATFORM_ANDROID)
#include <limits.h>
#include <unistd.h>
#if defined(SDL_PLATFORM_APPLE)
#include <mach-o/dyld.h>
#endif
#endif

/* the repository's current name (it was RodriLoy/harvestmoonsnesdecomp;
 * GitHub still redirects that, but only until the old name is taken). The
 * tests build with others: a server of their own. */
#ifndef UPDATE_API
#define UPDATE_API      "https://api.github.com/repos/RodoLy/HarvestMoonSnesDecomp/releases/latest"
#endif
#ifndef UPDATE_DOWNLOADS
#define UPDATE_DOWNLOADS "https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download"
#endif

/* this system's package among the release's files (.github/workflows/
 * release.yml names them), and the program inside it; "" where there is none */
#ifndef UPDATE_PACKAGE
#if defined(SDL_PLATFORM_ANDROID)
#define UPDATE_PACKAGE "HarvestMoon-%s-Android.apk"
#elif defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64))
#define UPDATE_PACKAGE "HarvestMoon-%s-Windows.zip"
#elif defined(SDL_PLATFORM_APPLE)
#define UPDATE_PACKAGE "HarvestMoon-%s-Mac.zip"
#elif defined(SDL_PLATFORM_LINUX) && defined(__x86_64__)
#define UPDATE_PACKAGE "HarvestMoon-%s-Linux.tar.gz"
#else
#define UPDATE_PACKAGE ""
#endif
#endif
#if defined(_WIN32)
#define PROGRAM_NAME "HarvestMoonNative.exe"
#else
#define PROGRAM_NAME "HarvestMoonNative"
#endif
#if defined(SDL_PLATFORM_ANDROID)
#define WORK_NAME "update.apk"           /* the download, in the app's cache: UpdateProvider gives this one to the installer */
#else
#define WORK_NAME "HarvestMoon-update.tmp"           /* the folder */
#endif

static SDL_Mutex *s_lock;                 /* the four below: the check's thread writes them */
static char s_latest_ver[32], s_latest_url[256];
static char s_package[96], s_package_sha[65];
static bool s_have_latest;

static NetProgress s_download;                 /* .size: the package's */
static SDL_AtomicInt s_state;             /* an UPDATE_* */
static const char *s_error = "";          /* set before s_state says UPDATE_FAILED */
static SDL_Thread *s_thread;              /* the one putting it in place */

/* a small, very deliberately dumb JSON reader: a plain search for the key
 * from `json` on -- no library, no general parser, nothing to misparse into
 * running code. In GitHub's answer the release's own tag_name and html_url
 * come before anyone else's */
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
/* digits and dots, nothing else: it goes into names and addresses (and
 * version_cmp would never end on a letter) */
static bool version_ok(const char *v)
{
  return isdigit((unsigned char)*v) && v[strspn(v, "0123456789.")] == 0;
}

/* The package's size and SHA-256: they follow its name in GitHub's list of
 * the release's files ("name", "size", "digest": "sha256:..."). Taken from
 * the wrong file they would only make the download be refused. */
static bool find_package(const char *json, const char *ver)
{
  char name[96], quoted[100], digest[80];
  if (!UPDATE_PACKAGE[0]) return false;
  snprintf(name, sizeof name, UPDATE_PACKAGE, ver);
  snprintf(quoted, sizeof quoted, "\"%s\"", name);
  const char *p = strstr(json, quoted);
  if (!p) return false;
  const char *size = strstr(p, "\"size\"");
  if (!size || !json_string(p, "digest", digest, sizeof digest)) return false;
  size += strcspn(size, "0123456789");
  long n = strtol(size, NULL, 10);
  if (n <= 0 || n > 256L << 20 || strncmp(digest, "sha256:", 7) || strspn(digest + 7, "0123456789abcdef") != 64) return false;
  s_download.size = (int)n;
  snprintf(s_package, sizeof s_package, "%s", name);
  snprintf(s_package_sha, sizeof s_package_sha, "%.64s", digest + 7);
  return true;
}

/* ── Where the program is ────────────────────────────────────────────── */
static char s_program[1200], s_folder[1200];     /* the running program, and its folder with the last / */

static void find_program(void)
{
#if defined(SDL_PLATFORM_ANDROID)
  const char *cache = SDL_GetAndroidCachePath();
  if (cache) snprintf(s_folder, sizeof s_folder, "%s/", cache);
#else
#if defined(_WIN32)
  wchar_t w[1024];
  DWORD n = GetModuleFileNameW(NULL, w, 1024);
  if (!n || n >= 1024 || !WideCharToMultiByte(CP_UTF8, 0, w, -1, s_program, sizeof s_program, NULL, NULL)) return;
  char *cut = strrchr(s_program, '\\');
#else
#if defined(SDL_PLATFORM_APPLE)
  char found[PATH_MAX], real[PATH_MAX]; uint32_t n = sizeof found;
  if (_NSGetExecutablePath(found, &n) || !realpath(found, real)) return;
#else
  char real[PATH_MAX]; ssize_t n = readlink("/proc/self/exe", real, sizeof real - 1);
  if (n <= 0) return;
  real[n] = 0;
#endif
  if (strlen(real) >= sizeof s_program) return;
  strcpy(s_program, real);
  char *cut = strrchr(s_program, '/');
#endif
  if (cut) snprintf(s_folder, sizeof s_folder, "%.*s", (int)(cut - s_program) + 1, s_program);
#endif
}

/* a copy of the source, with the program built in it: the package's
 * README.md, CHANGELOG.md... are not to go over the source's */
static bool in_source(void)
{
  char p[1300]; snprintf(p, sizeof p, "%snative/native.h", s_folder);
  return SDL_GetPathInfo(p, NULL);
}

/* ── A folder with everything in it ──────────────────────────────────── */
static SDL_EnumerationResult SDLCALL remove_one(void *arg, const char *dir, const char *name);
static bool remove_tree(const char *path)
{
  if (SDL_RemovePath(path)) return true;       /* a file, a link, an empty folder, or nothing there */
  SDL_EnumerateDirectory(path, remove_one, NULL);
  return SDL_RemovePath(path);
}
static SDL_EnumerationResult SDLCALL remove_one(void *arg, const char *dir, const char *name)
{
  (void)arg;
  char p[2400]; snprintf(p, sizeof p, "%s%s", dir, name);
  remove_tree(p);
  return SDL_ENUM_CONTINUE;
}

/* what the last update left: the old version's files (on Android,
 * the app's package). false: some are still there */
static bool clean_up(void)
{
  if (!s_folder[0]) return true;
  char work[1300]; snprintf(work, sizeof work, "%s%s", s_folder, WORK_NAME);
  return !SDL_GetPathInfo(work, NULL) || remove_tree(work);
}

/* ── The check ───────────────────────────────────────────────────────── */
static int check_thread(void *arg)
{
  (void)arg;
  bool clean = clean_up();
  /* the whole answer: the release's notes and the list of its files */
  size_t cap = 512 * 1024;
  char *body = malloc(cap);
  char tag[32], url[256];
  if (body && net_get(UPDATE_API, body, cap)
      && json_string(body, "tag_name", tag, sizeof tag) && json_string(body, "html_url", url, sizeof url)) {
    const char *v = tag[0] == 'v' ? tag + 1 : tag;
    if (version_ok(v) && version_cmp(v, HM_NATIVE_VERSION) > 0) {
      SDL_LockMutex(s_lock);
      snprintf(s_latest_ver, sizeof s_latest_ver, "%s", v);
      snprintf(s_latest_url, sizeof s_latest_url, "%s", url);
      if (!s_folder[0] || in_source() || !find_package(body, v)) s_package[0] = 0;
      s_have_latest = true;
      SDL_UnlockMutex(s_lock);
    }
  }
  free(body);
  /* Windows can keep the old program for a while: it is still ending, or
   * (on ARM) being translated. Not with a newer one to put in place: that
   * uses the folder. What is left, the next start deletes. */
  for (int i = 0; i < 120 && !clean && !s_have_latest; i++) { SDL_Delay(500); clean = clean_up(); }
  return 0;
}

void update_check_start(void)
{
  static bool started;
  if (started) return;
  started = true;
  const char *rl = SDL_getenv("RECOMPLAUNCHER");      /* set by RecompLauncher, which updates the game itself */
  if (rl && !strcmp(rl, "1")) return;
  if (!s_lock) s_lock = SDL_CreateMutex();
  if (!s_lock) return;
  find_program();
  SDL_Thread *t = SDL_CreateThread(check_thread, "update-check", NULL);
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

bool update_can_install(void)
{
  if (!s_lock) return false;
  SDL_LockMutex(s_lock);
  bool can = s_have_latest && s_package[0];
  SDL_UnlockMutex(s_lock);
  return can;
}

/* ── SHA-256 (FIPS 180-4) ────────────────────────────────────────────── */
static uint32_t ror(uint32_t x, int n) { return x >> n | x << (32 - n); }
static void sha_block(uint32_t h[8], const uint8_t *p)
{
  static const uint32_t k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
  uint32_t w[64], v[8];
  for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
  for (int i = 16; i < 64; i++)
    w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3)
         + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10);
  memcpy(v, h, sizeof v);
  for (int i = 0; i < 64; i++) {
    uint32_t a = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
    uint32_t b = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
    memmove(v + 1, v, 7 * sizeof v[0]);
    v[4] += a;
    v[0] = a + b;
  }
  for (int i = 0; i < 8; i++) h[i] += v[i];
}

/* the file is the one that was published */
static bool package_ok(const char *path)
{
  size_t n = 0;
  uint8_t *d = SDL_LoadFile(path, &n);
  if (!d || n != (size_t)s_download.size) { SDL_free(d); return false; }
  uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
  size_t at = 0;
  for (; n - at >= 64; at += 64) sha_block(h, d + at);
  uint8_t end[128] = { 0 };
  size_t left = n - at, len = left < 56 ? 64 : 128;
  memcpy(end, d + at, left);
  end[left] = 0x80;
  for (int i = 0; i < 8; i++) end[len - 1 - i] = (uint8_t)((uint64_t)n * 8 >> 8 * i);
  for (size_t i = 0; i < len; i += 64) sha_block(h, end + i);
  SDL_free(d);
  char hex[65];
  for (int i = 0; i < 8; i++) snprintf(hex + 8 * i, 9, "%08x", (unsigned)h[i]);
  return !strcmp(hex, s_package_sha);
}

/* ── Putting it in place ─────────────────────────────────────────────── */
static bool stop(const char *why) { s_error = why; return false; }
/* from here on it is not cancelled any more: the state first, then the look
 * at what was asked before it (update_quit does them the other way round) */
static bool begin_install(void)
{
  SDL_SetAtomicInt(&s_state, UPDATE_INSTALLING);
  return !SDL_GetAtomicInt(&s_download.cancel);
}

#ifndef SDL_PLATFORM_ANDROID
/* the package, unpacked into work/new by the system's tar (Windows has had
 * one since 2018; it, and the Mac's, open a .zip too) */
static bool unpack(const char *work, const char *package)
{
#if defined(_WIN32)
  /* in its folder, by plain names: the folder's own may have any letter */
  wchar_t tar[MAX_PATH + 16], dir[1300], line[200];
  UINT n = GetSystemDirectoryW(tar, MAX_PATH);
  if (!n || n >= MAX_PATH || !MultiByteToWideChar(CP_UTF8, 0, work, -1, dir, 1300)) return false;
  wcscat(tar, L"\\tar.exe");
  swprintf(line, 200, L"tar -xf \"%hs\" -C new", package);
  STARTUPINFOW si = { .cb = sizeof si };
  PROCESS_INFORMATION pi;
  if (!CreateProcessW(tar, line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, dir, &si, &pi)) return false;
  DWORD code = 1;
  if (WaitForSingleObject(pi.hProcess, 120000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
  else TerminateProcess(pi.hProcess, 1);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return code == 0;
#else
  char from[1500], to[1400];
  snprintf(from, sizeof from, "%s/%s", work, package);
  snprintf(to, sizeof to, "%s/new", work);
  const char *args[] = { "tar", "-xf", from, "-C", to, NULL };
  SDL_Process *t = SDL_CreateProcess(args, false);
  if (!t) return false;
  int code = -1;
  SDL_WaitProcess(t, true, &code);
  SDL_DestroyProcess(t);
  return code == 0;
#endif
}

/* one of the package's files, and where it goes */
typedef struct { char from[1600], to[1600], old[1400]; bool had, moved; } Move;
typedef struct { Move *m; int n, cap; const char *top; bool ok; } Moves;    /* top: the package's folder, with its / */

static SDL_EnumerationResult SDLCALL list_one(void *arg, const char *dir, const char *name)
{
  Moves *all = arg;
  char p[1600]; SDL_PathInfo info;
  if ((size_t)snprintf(p, sizeof p, "%s%s", dir, name) >= sizeof p || !SDL_GetPathInfo(p, &info)) { all->ok = false; return SDL_ENUM_FAILURE; }
  if (info.type == SDL_PATHTYPE_DIRECTORY) return SDL_EnumerateDirectory(p, list_one, all) ? SDL_ENUM_CONTINUE : SDL_ENUM_FAILURE;
  if (all->n == all->cap) {
    int cap = all->cap ? 2 * all->cap : 32;
    Move *m = realloc(all->m, (size_t)cap * sizeof *m);
    if (!m) { all->ok = false; return SDL_ENUM_FAILURE; }
    all->m = m; all->cap = cap;
  }
  Move *m = &all->m[all->n++];
  const char *rel = p + strlen(all->top);
  memset(m, 0, sizeof *m);
  snprintf(m->from, sizeof m->from, "%s", p);
  if (!strcmp(rel, PROGRAM_NAME)) snprintf(m->to, sizeof m->to, "%s", s_program);   /* whatever name the player gave it */
  else snprintf(m->to, sizeof m->to, "%s%s", s_folder, rel);
  return SDL_ENUM_CONTINUE;
}

/* an antivirus may be looking at a file that has just appeared: some tries */
static bool rename_patient(const char *from, const char *to)
{
  for (int i = 0; i < 20; i++) {
    if (SDL_RenamePath(from, to)) return true;
    SDL_Delay(100);
  }
  return false;
}

static bool swap_files(const char *work, const char *top)
{
  Moves all = { .top = top, .ok = true };
  bool ok = SDL_EnumerateDirectory(top, list_one, &all) && all.ok;
  int program = -1;
  for (int i = 0; i < all.n; i++) if (!strcmp(all.m[i].to, s_program)) program = i;
  if (!ok || program < 0) { free(all.m); return stop("The package could not be unpacked."); }
  Move last = all.m[program]; all.m[program] = all.m[all.n - 1]; all.m[all.n - 1] = last;     /* the program, the last */
  for (int i = 0; i < all.n && ok; i++) {
    Move *m = &all.m[i];
    snprintf(m->old, sizeof m->old, "%s/old/%d", work, i);
    char dir[1600]; snprintf(dir, sizeof dir, "%s", m->to);
    for (char *c = dir + strlen(dir); c > dir; c--) if (*c == '/' || *c == '\\') { *c = 0; break; }
    SDL_CreateDirectory(dir);
    m->had = SDL_GetPathInfo(m->to, NULL);
    if (m->had && !rename_patient(m->to, m->old)) { m->had = false; ok = false; break; }
    m->moved = rename_patient(m->from, m->to);
    ok = m->moved;
  }
  if (!ok)
    for (int i = all.n - 1; i >= 0; i--) {     /* back as it was */
      Move *m = &all.m[i];
      if (m->moved) SDL_RemovePath(m->to);
      if (m->had) rename_patient(m->old, m->to);
    }
  free(all.m);
  return ok || stop("The new files could not be put in place.");
}
#endif

static bool install(void)
{
  char ver[32], package[96], work[1300], path[1500], url[400];
  SDL_LockMutex(s_lock);
  snprintf(ver, sizeof ver, "%s", s_latest_ver);
  snprintf(package, sizeof package, "%s", s_package);
  SDL_UnlockMutex(s_lock);
  snprintf(url, sizeof url, "%s/v%s/%s", UPDATE_DOWNLOADS, ver, package);
#ifdef SDL_PLATFORM_ANDROID
  (void)work;
  snprintf(path, sizeof path, "%s%s", s_folder, WORK_NAME);
  if (!net_download(url, path, &s_download) || !begin_install()) return stop("The download did not finish.");
  if (!package_ok(path)) return stop("What arrived is not the published file.");
  return net_android_install() || stop("Android did not open its installer.");
#else
  char dir[1500];
  snprintf(work, sizeof work, "%s%s", s_folder, WORK_NAME);
  remove_tree(work);
  const char *const kFolders[] = { "new", "old" };
  for (int i = 0; i < 2; i++) {
    snprintf(dir, sizeof dir, "%s/%s", work, kFolders[i]);
    if (!SDL_CreateDirectory(dir)) return stop("The program's folder cannot be written to.");
  }
  snprintf(path, sizeof path, "%s/%s", work, package);
  if (!net_download(url, path, &s_download) || !begin_install()) return stop("The download did not finish.");
  if (!package_ok(path)) return stop("What arrived is not the published file.");
  if (!unpack(work, package)) return stop("The package could not be unpacked.");
  /* the package's one folder: its name without .zip or .tar.gz */
  char *cut = strstr(package, ".zip");
  if (!cut) cut = strstr(package, ".tar");
  if (cut) *cut = 0;
  snprintf(dir, sizeof dir, "%s/new/%s/", work, package);
  return swap_files(work, dir);
#endif
}

static int install_thread(void *arg)
{
  (void)arg;
  bool ok = install();
#ifndef SDL_PLATFORM_ANDROID
  if (!ok) {
    char work[1300]; snprintf(work, sizeof work, "%s%s", s_folder, WORK_NAME);
    remove_tree(work);
  }
#endif
  SDL_SetAtomicInt(&s_state, ok ? UPDATE_DONE : SDL_GetAtomicInt(&s_download.cancel) ? UPDATE_IDLE : UPDATE_FAILED);
  return 0;
}

void update_install(void)
{
  int now = SDL_GetAtomicInt(&s_state);
  if (now == UPDATE_DOWNLOADING || now == UPDATE_INSTALLING || !update_can_install()) return;
  if (s_thread) SDL_WaitThread(s_thread, NULL);       /* an earlier try, ended already */
  SDL_SetAtomicInt(&s_download.got, 0);
  SDL_SetAtomicInt(&s_download.cancel, 0);
  SDL_SetAtomicInt(&s_state, UPDATE_DOWNLOADING);
  s_error = "The download did not finish.";
  s_thread = SDL_CreateThread(install_thread, "update", NULL);
  if (!s_thread) SDL_SetAtomicInt(&s_state, UPDATE_FAILED);
}

int update_state(int *percent)
{
  if (percent) *percent = s_download.size > 0 ? (int)((int64_t)SDL_GetAtomicInt(&s_download.got) * 100 / s_download.size) : 0;
  return SDL_GetAtomicInt(&s_state);
}
const char *update_error(void) { return s_error; }
void update_cancel(void) { SDL_SetAtomicInt(&s_download.cancel, 1); }
bool update_cancelling(void) { return SDL_GetAtomicInt(&s_download.cancel) && SDL_GetAtomicInt(&s_state) == UPDATE_DOWNLOADING; }

void update_quit(void)
{
  if (!s_thread) return;
  update_cancel();
  /* never in the middle of changing the files; a download can be left as
   * it is (the next start deletes it), it may be waiting for the network */
  for (int i = 0; i < 20 && SDL_GetAtomicInt(&s_state) == UPDATE_DOWNLOADING; i++) SDL_Delay(25);
  if (SDL_GetAtomicInt(&s_state) == UPDATE_DOWNLOADING) return;
  SDL_WaitThread(s_thread, NULL);
  s_thread = NULL;
}

void update_restart(char **argv)
{
#if defined(_WIN32)
  (void)argv;                              /* the same command line, as it came */
  wchar_t w[1200];
  STARTUPINFOW si = { .cb = sizeof si };
  PROCESS_INFORMATION pi;
  if (MultiByteToWideChar(CP_UTF8, 0, s_program, -1, w, 1200)
      && CreateProcessW(w, GetCommandLineW(), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
  }
#elif !defined(SDL_PLATFORM_ANDROID)
  execv(s_program, argv);                  /* the new one takes this one's place */
#else
  (void)argv;
#endif
}

/* ── What each version brought ───────────────────────────────────────── */

/* CHANGELOG.md, read once: beside the program, or inside the app on Android
 * (SDL looks there for a path on its own). "## 1.2.3" starts a version, the
 * newest first, "### " a part of it. It has two halves, English and then
 * Spanish with the same versions, split by a line that is just "---". */
static char *s_news;
static const char *s_news_es;                    /* its Spanish half, or NULL */
static char s_news_ver[64][24];
static int s_nnews = -1;                         /* not read yet */

int news_versions(void)
{
  if (s_nnews >= 0) return s_nnews;
  s_nnews = 0;
#ifdef SDL_PLATFORM_ANDROID
  const char *path = "CHANGELOG.md";
#else
  char path[1100]; snprintf(path, sizeof path, "%sCHANGELOG.md", config_dir());
#endif
  s_news = SDL_LoadFile(path, NULL);             /* with a 0 at its end */
  if (!s_news) return 0;
  char *o = s_news;                              /* CRLF (a copy made on Windows) reads as LF */
  for (const char *p = s_news; *p; p++) if (*p != '\r') *o++ = *p;
  *o = 0;
  char *split = strstr(s_news, "\n---\n");
  if (split) { *split = 0; s_news_es = split + 4; }
  for (const char *p = s_news; (p = strstr(p, "\n## ")) != NULL && s_nnews < (int)SDL_arraysize(s_news_ver); ) {
    p += 4;
    size_t n = strcspn(p, "\n");
    if (isdigit((unsigned char)*p) && n < sizeof s_news_ver[0]) { memcpy(s_news_ver[s_nnews], p, n); s_news_ver[s_nnews++][n] = 0; }
  }
  return s_nnews;
}
const char *news_version(int i) { return i >= 0 && i < news_versions() ? s_news_ver[i] : ""; }

/* words without the file's marks: **bold**, `code`, [a link](its address);
 * and in plain letters the two signs the launcher's font does not have.
 * Never longer than they were. */
static char *news_plain(char *o, const char *s, const char *end)
{
  while (s < end) {
    const char *close, *to;
    if (*s == '*' || *s == '`') s++;
    else if (*s == '[' && (close = memchr(s, ']', (size_t)(end - s))) && close + 1 < end && close[1] == '(' &&
             (to = memchr(close, ')', (size_t)(end - close)))) { o = news_plain(o, s + 1, close); s = to + 1; }
    else if (end - s >= 3 && !memcmp(s, "\xE2\x86\x92", 3)) { *o++ = '-'; *o++ = '>'; s += 3; }
    else if (end - s >= 3 && !memcmp(s, "\xE2\x80\x94", 3)) { *o++ = '-'; s += 3; }
    else *o++ = *s++;
  }
  return o;
}

char *news_text(int i, bool spanish)
{
  char head[40]; snprintf(head, sizeof head, "\n## %s\n", news_version(i));
  const char *p = NULL;
  if (i < 0 || i >= news_versions()) return NULL;
  if (spanish && s_news_es) p = strstr(s_news_es, head);
  if (!p) p = strstr(s_news, head);
  p += strlen(head);
  const char *stop = strstr(p, "\n## ");
  if (!stop) stop = p + strlen(p);
  char *text = malloc((size_t)(stop - p) + 2), *o = text;
  if (!text) return NULL;
  bool prose = false;                            /* a paragraph, cut in lines in the file: one line here */
  while (p < stop) {
    const char *end = memchr(p, '\n', (size_t)(stop - p));
    if (!end) end = stop;
    bool part = !strncmp(p, "### ", 4), item = !strncmp(p, "- ", 2) || !strncmp(p, "  - ", 4);
    if (end == p) prose = false;
    else {
      if (o > text) *o++ = prose && !part && !item ? ' ' : '\n';
      if (part) { *o++ = NEWS_PART; p += 4; }
      o = news_plain(o, p, end);
      prose = !part && !item;
    }
    p = end < stop ? end + 1 : stop;
  }
  *o = 0;
  return text;
}

int whatsnew_pending(void)
{
  if (!strcmp(g_cfg.last_seen_version, HM_NATIVE_VERSION)) return -1;   /* nothing skipped */
  for (int i = 0; i < news_versions(); i++) if (!strcmp(s_news_ver[i], HM_NATIVE_VERSION)) return i;
  return -1;
}

void whatsnew_dismiss(void)
{
  if (!strcmp(g_cfg.last_seen_version, HM_NATIVE_VERSION)) return;
  snprintf(g_cfg.last_seen_version, sizeof g_cfg.last_seen_version, "%s", HM_NATIVE_VERSION);
  config_save();
}
