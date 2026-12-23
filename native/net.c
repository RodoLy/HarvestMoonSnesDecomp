/* net.c — see net.h. */
#include <stdio.h>
#include <string.h>

#include "net.h"

#define USER_AGENT "HarvestMoonNative"

#if defined(SDL_PLATFORM_ANDROID)
/* ── Android: Updater.java, through the activity ─────────────────────── */
#include <jni.h>

static NetProgress *s_progress;      /* the download that is going (one at a time) */

/* Updater.download, as the bytes arrive; false: stop */
JNIEXPORT jboolean JNICALL Java_io_github_rodriloy_harvestmoon_Updater_nativeProgress(JNIEnv *env, jclass cls, jint got)
{
  (void)env; (void)cls;
  NetProgress *p = s_progress;
  if (!p) return JNI_FALSE;
  SDL_SetAtomicInt(&p->got, got);
  return got <= p->size && !SDL_GetAtomicInt(&p->cancel) ? JNI_TRUE : JNI_FALSE;
}

/* a static method of the activity (a thread of the game's cannot look the
 * app's classes up by name; the activity's own class it can) */
static jmethodID method(JNIEnv *env, jclass *cls, const char *name, const char *signature)
{
  jobject a = (jobject)SDL_GetAndroidActivity();
  if (!env || !a) return NULL;
  *cls = (*env)->GetObjectClass(env, a);
  (*env)->DeleteLocalRef(env, a);
  jmethodID m = (*env)->GetStaticMethodID(env, *cls, name, signature);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return NULL; }
  return m;
}

bool net_get(const char *url, char *out, size_t n)
{
  JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
  jclass cls;
  jmethodID m = method(env, &cls, "updateText", "(Ljava/lang/String;I)[B");
  if (!m) return false;
  jstring u = (*env)->NewStringUTF(env, url);
  jbyteArray b = (jbyteArray)(*env)->CallStaticObjectMethod(env, cls, m, u, (jint)(n - 1));
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); b = NULL; }
  jsize len = b ? (*env)->GetArrayLength(env, b) : 0;
  if (len > 0 && (size_t)len < n) (*env)->GetByteArrayRegion(env, b, 0, len, (jbyte *)out);
  else len = 0;
  out[len] = 0;
  if (b) (*env)->DeleteLocalRef(env, b);
  (*env)->DeleteLocalRef(env, u);
  (*env)->DeleteLocalRef(env, cls);
  return len > 0;
}

bool net_download(const char *url, const char *path, NetProgress *p)
{
  JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
  jclass cls;
  jmethodID m = method(env, &cls, "updateDownload", "(Ljava/lang/String;Ljava/lang/String;)Z");
  if (!m) return false;
  s_progress = p;
  jstring u = (*env)->NewStringUTF(env, url), f = (*env)->NewStringUTF(env, path);
  jboolean ok = (*env)->CallStaticBooleanMethod(env, cls, m, u, f);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = JNI_FALSE; }
  s_progress = NULL;
  (*env)->DeleteLocalRef(env, u);
  (*env)->DeleteLocalRef(env, f);
  (*env)->DeleteLocalRef(env, cls);
  return ok == JNI_TRUE;
}

bool net_android_install(void)
{
  JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
  jclass cls;
  jmethodID m = method(env, &cls, "updateInstall", "()Z");
  if (!m) return false;
  jboolean ok = (*env)->CallStaticBooleanMethod(env, cls, m);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = JNI_FALSE; }
  (*env)->DeleteLocalRef(env, cls);
  return ok == JNI_TRUE;
}

#elif defined(_WIN32)
/* ── Windows: WinHTTP (part of Windows: nothing to ship) ─────────────── */
#include <windows.h>
#include <winhttp.h>

/* the body, to memory (out, n) or to a file (p: how it goes) */
static bool fetch(const char *url, char *out, size_t n, FILE *file, NetProgress *p)
{
  wchar_t wurl[1024], host[256], path[1024];
  if (!MultiByteToWideChar(CP_UTF8, 0, url, -1, wurl, 1024)) return false;
  URL_COMPONENTS u = { .dwStructSize = sizeof u, .lpszHostName = host, .dwHostNameLength = 256,
                       .lpszUrlPath = path, .dwUrlPathLength = 1024 };
  if (!WinHttpCrackUrl(wurl, 0, 0, &u)) return false;
  HINTERNET hs = WinHttpOpen(L"" USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                             WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!hs) return false;
  int wait = p ? 15000 : 4000;             /* the check gives up soon: nobody is waiting for it */
  WinHttpSetTimeouts(hs, wait, wait, wait, wait);
  bool ok = false;
  size_t got = 0;
  HINTERNET hc = WinHttpConnect(hs, host, u.nPort, 0);
  HINTERNET hr = hc ? WinHttpOpenRequest(hc, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : NULL;
  if (hr && WinHttpSendRequest(hr, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
      && WinHttpReceiveResponse(hr, NULL)) {
    DWORD status = 0, len = sizeof status;
    WinHttpQueryHeaders(hr, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &len, WINHTTP_NO_HEADER_INDEX);
    static char piece[65536];              /* only the update's one thread comes here */
    while (status == 200) {
      DWORD read = 0;
      if (!WinHttpReadData(hr, piece, sizeof piece, &read)) break;
      if (!read) { ok = got > 0; break; }  /* the end */
      if (file) {
        if (got + read > (size_t)p->size || fwrite(piece, 1, read, file) != read) break;
      } else {
        if (got + read >= n) break;
        memcpy(out + got, piece, read);
      }
      got += read;
      if (p) { SDL_SetAtomicInt(&p->got, (int)got); if (SDL_GetAtomicInt(&p->cancel)) break; }
    }
  }
  if (out) out[ok ? got : 0] = 0;
  if (hr) WinHttpCloseHandle(hr);
  if (hc) WinHttpCloseHandle(hc);
  WinHttpCloseHandle(hs);
  return ok;
}

bool net_get(const char *url, char *out, size_t n) { return fetch(url, out, n, NULL, NULL); }

bool net_download(const char *url, const char *path, NetProgress *p)
{
  wchar_t w[1024];
  if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024)) return false;
  FILE *f = _wfopen(w, L"wb");
  if (!f) return false;
  bool ok = fetch(url, NULL, 0, f, p);
  return fclose(f) == 0 && ok;
}

#else
/* ── Linux and Mac: the system's own curl ────────────────────────────── */

bool net_get(const char *url, char *out, size_t n)
{
  const char *args[] = { "curl", "-fsSL", "-m", "8", "-A", USER_AGENT, url, NULL };
  SDL_PropertiesID props = SDL_CreateProperties();
  SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
  SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
  SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
  SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
  SDL_Process *c = SDL_CreateProcessWithProperties(props);
  SDL_DestroyProperties(props);
  if (!c) return false;
  size_t got = 0;
  int code = -1;
  char *text = SDL_ReadProcess(c, &got, &code);
  bool ok = text && code == 0 && got > 0 && got < n;
  if (ok) memcpy(out, text, got);
  out[ok ? got : 0] = 0;
  SDL_free(text);
  SDL_DestroyProcess(c);
  return ok;
}

bool net_download(const char *url, const char *path, NetProgress *p)
{
  /* no more than its size, and given up when nothing arrives for 15 seconds */
  char most[16]; snprintf(most, sizeof most, "%d", p->size);
  const char *args[] = { "curl", "-fsSL", "-A", USER_AGENT, "--connect-timeout", "15", "--speed-time", "15",
                         "--speed-limit", "1", "--max-filesize", most, "-o", path, url, NULL };
  SDL_Process *c = SDL_CreateProcess(args, false);
  if (!c) return false;
  int code = -1;
  while (!SDL_WaitProcess(c, false, &code)) {
    SDL_PathInfo info;
    if (SDL_GetPathInfo(path, &info)) SDL_SetAtomicInt(&p->got, (int)info.size);
    if (SDL_GetAtomicInt(&p->cancel)) {      /* by force: SDL's threads block SIGTERM, and curl inherits that */
      SDL_KillProcess(c, true);
      SDL_WaitProcess(c, true, &code);
      code = -1;
      break;
    }
    SDL_Delay(50);
  }
  SDL_DestroyProcess(c);
  return code == 0;
}
#endif
