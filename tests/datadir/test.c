/* tests/datadir: where the settings are kept (platform/webos/datadir.h), read and written by core/store.c, over folders of its own.
   test <empty folder> : run as a plain user (a folder closed to it stands for one that belongs to root) */
#include "platform/webos/datadir.h"
#include "core/store.h"
#include <sys/wait.h>
#include <utime.h>
#include <time.h>
#include <SDL2/SDL_stdinc.h>
void plat_thread_background(int n) { (void)n; }
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
static char c[4][1024]; static int bad; static const char *T;
static void ok(const char *n, int v) { printf("%s%s\n", v ? "ok    " : "FAIL  ", n); bad += !v; }
static void put(const char *d, const char *f, const char *t, int ago) { char p[1100]; snprintf(p, sizeof p, "%s/%s", d, f); FILE *o = fopen(p, "wb"); fputs(t, o); fclose(o); struct utimbuf u = { time(0) - ago, time(0) - ago }; utime(p, &u); }
/* one run of the app: picks its folder, reads, writes, and is killed (the TV cut), answering whether it was signed in */
static int run(const char *key, const char *val) {
  fflush(stdout); pid_t p = fork(); if (!p) { int u = datadir_pick(c, 4); if (u < 0) _exit(9); store_init(c[u]);
    int in = store_get("authKey", "")[0] != 0; if (key) { store_set(key, val); store_flush(); } _exit(in); }
  int s; waitpid(p, &s, 0); return WIFEXITED(s) ? WEXITSTATUS(s) : 8; }
int main(int n, char **a) {
  if (n < 2 || !getuid()) return 2; T = a[1]; const char *N[4] = { "root", "storage", "data", "temp" };
  for (int i = 0; i < 4; i++) { snprintf(c[i], 1024, "%s/%s", T, N[i]); mkdir(c[i], 0755); }
  chmod(c[0], 0555);
  ok("a folder closed to the app is passed over, the next one used", datadir_pick(c, 4) == 1);
  ok("first start: not signed in", run("authKey", "K") == 0); ok("after a power cut: signed in", run("zoom", "2") == 1);
  chmod(c[1], 0555); ok("an early start that does not reach it: a new state elsewhere", run("y", "1") == 0 && datadir_pick(c, 4) == 2); chmod(c[1], 0755);
  ok("... the next start finds the sign-in again", run(NULL, NULL) == 1);
  put(c[3], "state.json", "{\"zoom\":\"1\"}", -600); ok("a newer state with no sign-in does not hide it", run(NULL, NULL) == 1);
  put(c[3], "state.json", "{\"authKey\":\"K\",\"li", -900); ok("nor one cut short", datadir_pick(c, 4) == 1);
  for (int i = 1; i < 4; i++) chmod(c[i], 0555); ok("nowhere to write: said so", datadir_pick(c, 4) == -1); for (int i = 0; i < 4; i++) chmod(c[i], 0755);
  printf(bad ? "%d FAILED\n" : "all good\n", bad); return bad > 0; }
