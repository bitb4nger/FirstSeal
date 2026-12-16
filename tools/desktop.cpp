// Desktop test harness: runs the real game code with scripted input and dumps frames.
// usage: desktop <fxdata.bin> <outdir> < script
//   script lines: "A [n]" "B [n]" "U/D/L/R [n]" (tap then wait n frames), "hold R 16", "wait 30",
//                 "shot name", "dbg <cmd>", "sim <enemy> <count> <lvl> <wren> <runs> [w0 w1 w2 w3 armor]"
#include "../platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <string>

static uint8_t fbuf[1024];
uint8_t *fb = fbuf;
static std::vector<uint8_t> fx;
static std::string outdir;

void fx_read(u24 a, void *d, uint16_t n) {
  if (a + n > fx.size()) { fprintf(stderr, "FX read out of range %u+%u\n", (unsigned)a, n); exit(2); }
  memcpy(d, &fx[a], n);
}
uint8_t fx_byte(u24 a) { if (a >= fx.size()) { fprintf(stderr, "FX byte out of range %u\n", (unsigned)a); exit(2); } return fx[a]; }
void save_write(const void *p, uint16_t n) { FILE *f = fopen((outdir + "/save.bin").c_str(), "wb"); fwrite(p, 1, n, f); fclose(f); }
uint8_t save_read(void *p, uint16_t n) {
  FILE *f = fopen((outdir + "/save.bin").c_str(), "rb"); if (!f) return 0;
  size_t r = fread(p, 1, n, f); fclose(f); return r == n;
}
void sfx(uint8_t) {}

int sim_battle(uint8_t eid, uint8_t cnt, int verbose);
void sim_setup(int lvl, int wren, int w0, int w1, int w2, int w3, int armor);
void sim_heal();
int sim_hp_pct();
int dbg_mode();
int sim_chain(int, int);
const char *dbg_path(int, int);

static void frame(uint8_t b) { memset(fbuf, 0, 1024); game_frame(b); }
static void shot(const char *name) {
  std::string p = outdir + "/" + name + ".pbm";
  FILE *f = fopen(p.c_str(), "wb");
  fprintf(f, "P4\n128 64\n");
  for (int y = 0; y < 64; y++) {
    uint8_t row[16] = {0};
    for (int x = 0; x < 128; x++) if (fbuf[(y >> 3) * 128 + x] & (1 << (y & 7))) row[x >> 3] |= 0x80 >> (x & 7);
    fwrite(row, 1, 16, f);
  }
  fclose(f);
}
static uint8_t btn(char c) {
  switch (c) { case 'A': return BTN_A; case 'B': return BTN_B; case 'U': return BTN_UP; case 'D': return BTN_DOWN; case 'L': return BTN_LEFT; case 'R': return BTN_RIGHT; }
  return 0;
}

int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  fx.resize(n); fread(fx.data(), 1, n, f); fclose(f);
  outdir = argv[2];
  game_init();
  char line[256];
  while (fgets(line, sizeof line, stdin)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!line[0] || line[0] == '#') continue;
    char cmd[32]; int a = 0;
    if (!strncmp(line, "dbg ", 4)) { game_debug(line + 4); continue; }
    if (!strncmp(line, "shot ", 5)) { shot(line + 5); continue; }
    if (!strcmp(line, "skip")) { for (int i = 0; i < 200 && dbg_mode() == 2; i++) { frame(BTN_A); frame(0); frame(0); frame(0); } continue; }
    { int gx, gy; if (sscanf(line, "go %d %d", &gx, &gy) == 2) {
        const char *p = dbg_path(gx, gy);
        if (*p == '!') { printf("NO PATH to %d,%d\n", gx, gy); continue; }
        for (; *p; p++) { for (int i = 0; i < 8; i++) frame(btn(*p)); frame(0); if (dbg_mode() != 1) { printf("interrupted at mode %d\n", dbg_mode()); break; } }
        continue; } }
    if (!strcmp(line, "autofight")) { for (int i = 0; i < 3000 && dbg_mode() >= 10; i++) { frame(BTN_A); frame(0); frame(0); frame(0); } continue; }
    if (!strcmp(line, "mode")) { printf("mode %d\n", dbg_mode()); continue; }
    if (!strncmp(line, "sim ", 4)) {
      int e, c, l, w, runs, w0 = -1, w1 = -1, w2 = -1, w3 = -1, ar = -1;
      sscanf(line + 4, "%d %d %d %d %d %d %d %d %d %d", &e, &c, &l, &w, &runs, &w0, &w1, &w2, &w3, &ar);
      int wins = 0, hp = 0;
      for (int i = 0; i < runs; i++) {
        sim_setup(l, w, w0, w1, w2, w3, ar);
        char s[16]; snprintf(s, 16, "seed %d", i * 7919 + 13); game_debug(s);
        int r = sim_battle(e, c, runs == 1);
        wins += r; if (r) hp += sim_hp_pct();
      }
      printf("sim enemy %d x%d lvl %d wren %d: win %d%% avg hp left %d%%\n", e, c, l, w, wins * 100 / runs, wins ? hp / wins : 0);
      continue;
    }
    if (!strncmp(line, "chain ", 6)) {
      int t, l, w, runs, w0 = -1, w1 = -1, w2 = -1, w3 = -1, ar = -1;
      sscanf(line + 6, "%d %d %d %d %d %d %d %d %d", &t, &l, &w, &runs, &w0, &w1, &w2, &w3, &ar);
      int tot = 0, lo = 99;
      for (int i = 0; i < runs; i++) {
        sim_setup(l, w, w0, w1, w2, w3, ar);
        char s[16]; snprintf(s, 16, "seed %d", i * 7919 + 13); game_debug(s);
        int r = sim_chain(t, 30); tot += r; if (r < lo) lo = r;
      }
      printf("chain table %d lvl %d wren %d: avg %.1f fights before wipe (worst %d)\n", t, l, w, tot / (double)runs, lo);
      continue;
    }
    if (sscanf(line, "wait %d", &a) == 1) { for (int i = 0; i < a; i++) frame(0); continue; }
    char k; int fr = 0;
    if (sscanf(line, "hold %c %d", &k, &fr) == 2) { for (int i = 0; i < fr; i++) frame(btn(k)); frame(0); continue; }
    if (sscanf(line, "%31s %d", cmd, &a) >= 1 && strlen(cmd) == 1) {
      frame(btn(cmd[0])); frame(0);
      for (int i = 0; i < a; i++) frame(0);
      continue;
    }
    fprintf(stderr, "?? %s\n", line);
  }
  return 0;
}
