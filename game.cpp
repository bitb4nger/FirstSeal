// The First Seal - a Wellspring legend.  Arduboy FX-C party RPG (vertical slice).
#include "platform.h"
#include "data_ids.h"
#include "fx_offsets.h"
#include "font.h"

#define P(s) PSTR(s)
#define PACKED __attribute__((packed))

// ============================================================== data defs
struct PACKED ItemDef  { char name[12]; uint16_t price; uint8_t kind, who, p1, p2; };
struct PACKED EnemyDef { char name[12]; uint16_t hp; uint8_t atk, def, agi, xp, gold, steal, art, flags; };
struct PACKED CharDef  { char name[5]; uint8_t hp, hpG, mp, mpG, atk, atkG, def, defG, agi, agiG, mag, magG, weapon, armor; };
struct PACKED SpellDef { char name[9]; uint8_t mp, lvl, who, kind, pow; };
struct PACKED MapHdr   { uint8_t w, h, border, flags, encA, encB, split, nEv, exitMap, exitX, exitY, pad; uint16_t tOff, eOff; };
struct PACKED Ev       { uint8_t x, y, type, spr, a, b, c, cond; };

enum { IK_HEAL, IK_MP, IK_REVIVE, IK_BOMB, IK_KEY, IK_WEAPON, IK_ARMOR };
enum { SK_DMG1, SK_DMGALL, SK_HEAL1, SK_HEALALL, SK_WARD };
enum { EF_UNDEAD = 1, EF_BOSS = 2, EF_SPLIT = 4, EF_FLARE = 8, EF_FIRE = 16, EF_CHILL = 32 };
enum { EV_NPC, EV_WARP, EV_CHEST, EV_TRIGGER, EV_TILE };

struct PACKED Member { uint8_t lvl; uint16_t hp, mhp; uint8_t mp, mmp; uint16_t xp; uint8_t weapon, armor; };
struct PACKED Save {
  uint8_t magic, joined;
  Member m[4];
  uint16_t gold;
  uint8_t bag[BAG_SIZE];
  uint8_t flags[8];
  uint8_t map, x, y, dir, rmap, rx, ry;
};
#define SAVE_MAGIC 0x5A

static Save S;
static MapHdr H;
static Ev E[32];

// ============================================================== misc state
enum { M_TITLE, M_FIELD, M_DIALOG, M_MENU, M_SHOP, M_INN, M_BATTLE, M_END, M_STATUS };
static uint8_t mode, held, pressed, prevBtn, frame;
static uint16_t rs = 0xACE1;
static char tb[72];          // text builder (RAM messages)
static uint8_t tbn;
static uint8_t moveCnt, walk, encLimit = 18, steps;
static uint8_t sActive; static uint16_t spc;
static uint8_t hasSave, noEnc;

static uint8_t rnd8() { rs ^= rs << 7; rs ^= rs >> 9; rs ^= rs << 8; return (uint8_t)rs; }
static uint8_t rnd(uint8_t n) { return (uint8_t)(((uint16_t)rnd8() * n) >> 8); }   // 0..n-1

static uint8_t flag(uint8_t f) { return (S.flags[f >> 3] >> (f & 7)) & 1; }
static void setFlag(uint8_t f, uint8_t v) { if (v) S.flags[f >> 3] |= 1 << (f & 7); else S.flags[f >> 3] &= ~(1 << (f & 7)); }
static uint8_t joined(uint8_t i) { return (S.joined >> i) & 1; }
static uint8_t alive(uint8_t i) { return joined(i) && S.m[i].hp; }

// ============================================================== drawing
static void blit(int16_t x, int16_t y, const uint8_t *d, uint8_t w, uint8_t pages, uint8_t clear, uint8_t flip) {
  for (uint8_t p = 0; p < pages; p++) {
    int16_t yy = y + p * 8;
    int8_t row = (int8_t)(yy >> 3);
    uint8_t sh = yy & 7;
    for (uint8_t i = 0; i < w; i++) {
      int16_t xx = x + i;
      if (xx < 0 || xx > 127) continue;
      uint16_t v = (uint16_t)d[p * w + (flip ? w - 1 - i : i)] << sh;
      if (row >= 0 && row < 8) { uint8_t *t = &fb[row * 128 + xx]; if (clear) *t &= ~(uint8_t)v; else *t |= (uint8_t)v; }
      if (sh && row + 1 >= 0 && row + 1 < 8) { uint8_t *t = &fb[(row + 1) * 128 + xx]; uint8_t hb = v >> 8; if (clear) *t &= ~hb; else *t |= hb; }
    }
  }
}

static void fill(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {   // c: 0 black, 1 white, 2 invert
  for (int16_t i = x; i < x + w; i++) {
    if (i < 0 || i > 127) continue;
    for (int16_t j = y; j < y + h; j++) {
      if (j < 0 || j > 63) continue;
      uint8_t *t = &fb[(j >> 3) * 128 + i]; uint8_t b = 1 << (j & 7);
      if (c == 1) *t |= b; else if (c == 0) *t &= ~b; else *t ^= b;
    }
  }
}
static void frameRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  fill(x, y, w, 1, 1); fill(x, y + h - 1, w, 1, 1); fill(x, y, 1, h, 1); fill(x + w - 1, y, 1, h, 1);
}
static void box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t dbl) {
  fill(x, y, w, h, 0); frameRect(x, y, w, h);
  if (dbl) frameRect(x + 2, y + 2, w - 4, h - 4);
}

static void drawChar(int16_t x, int16_t y, char c, uint8_t inv) {
  uint8_t g[5]; uint8_t idx = (uint8_t)(c - 32); if (idx > 63) idx = 0;
  for (uint8_t i = 0; i < 5; i++) g[i] = pgm_read_byte(FONT + idx * 5 + i);
  blit(x, y, g, 5, 1, inv, 0);
}
static int16_t drawText(int16_t x, int16_t y, const char *s, uint8_t inv) {
  while (*s) { if (*s == '\n') { y += 9; x = 5; s++; continue; } drawChar(x, y, *s++, inv); x += 6; }
  return x;
}
static int16_t drawTextP(int16_t x, int16_t y, const char *s, uint8_t inv) {
  char c; while ((c = pgm_read_byte(s++))) { drawChar(x, y, c, inv); x += 6; }
  return x;
}
static int16_t drawTextFx(int16_t x, int16_t y, u24 a, uint8_t max, uint8_t inv) {
  for (uint8_t i = 0; i < max; i++) { char c = fx_byte(a + i); if (!c) break; drawChar(x, y, c, inv); x += 6; }
  return x;
}
static int16_t drawNum(int16_t x, int16_t y, uint16_t n, uint8_t digits, uint8_t inv) {
  char b[6]; uint8_t i = 5; b[5] = 0;
  do { b[--i] = '0' + n % 10; n /= 10; } while (n && i);
  while (5 - i < digits && i) b[--i] = ' ';
  return drawText(x, y, b + i, inv);
}

// text builder
static void tbClear() { tbn = 0; tb[0] = 0; }
static void tbC(char c) { if (tbn < sizeof(tb) - 1) { tb[tbn++] = c; tb[tbn] = 0; } }
static void tbP(const char *s) { char c; while ((c = pgm_read_byte(s++))) tbC(c); }
static void tbFx(u24 a, uint8_t max) { for (uint8_t i = 0; i < max; i++) { char c = fx_byte(a + i); if (!c) break; tbC(c); } }
static void tbNum(uint16_t n) { char b[6]; uint8_t i = 5; b[5] = 0; do { b[--i] = '0' + n % 10; n /= 10; } while (n); while (b[i]) tbC(b[i++]); }

// names
static u24 memberName(uint8_t i) { return FX_charDefs + (u24)i * CHAR_SIZE; }
static u24 itemName(uint8_t i) { return FX_itemDefs + (u24)i * ITEM_SIZE; }
static u24 spellName(uint8_t i) { return FX_spellDefs + (u24)i * SPELL_SIZE; }
static void tbMember(uint8_t i) { tbFx(memberName(i), 5); }
static void tbItem(uint8_t i) { tbFx(itemName(i), 12); }

static void itemDef(uint8_t i, ItemDef *d) { fx_read(FX_itemDefs + (u24)i * ITEM_SIZE, d, ITEM_SIZE); }
static void charDef(uint8_t i, CharDef *d) { fx_read(FX_charDefs + (u24)i * CHAR_SIZE, d, CHAR_SIZE); }
static void spellDef(uint8_t i, SpellDef *d) { fx_read(FX_spellDefs + (u24)i * SPELL_SIZE, d, SPELL_SIZE); }

// ============================================================== stats
static uint8_t grow(uint8_t base, uint8_t g2, uint8_t lvl) { return base + (uint8_t)(((uint16_t)g2 * (lvl - 1)) >> 1); }
struct Stats { uint8_t atk, def, agi, mag; };
static void stats(uint8_t i, Stats *s) {
  CharDef c; charDef(i, &c); ItemDef w, a;
  itemDef(S.m[i].weapon, &w); itemDef(S.m[i].armor, &a);
  uint8_t l = S.m[i].lvl;
  s->atk = grow(c.atk, c.atkG, l) + w.p1;
  s->def = grow(c.def, c.defG, l) + a.p1;
  s->agi = grow(c.agi, c.agiG, l);
  s->mag = grow(c.mag, c.magG, l) + w.p2 + a.p2;
}
static void recalcMax(uint8_t i) {
  CharDef c; charDef(i, &c); uint8_t l = S.m[i].lvl;
  S.m[i].mhp = c.hp + (((uint16_t)c.hpG * (l - 1)) >> 1);
  S.m[i].mmp = grow(c.mp, c.mpG, l);
}
static uint16_t xpFor(uint8_t lvl) {   // xp needed to reach lvl+1
  if (lvl > XP_LEVELS) return 65535;
  uint16_t v; fx_read(FX_xpTable + (lvl - 1) * 2, &v, 2); return v;
}
static void healAll() {
  for (uint8_t i = 0; i < 4; i++) if (joined(i)) { S.m[i].hp = S.m[i].mhp; S.m[i].mp = S.m[i].mmp; }
}
static void joinMember(uint8_t i) {
  S.joined |= 1 << i;
  Member &m = S.m[i]; m.lvl = S.m[0].lvl;
  m.xp = m.lvl > 1 ? xpFor(m.lvl - 1) : 0;
  CharDef c; charDef(i, &c); m.weapon = c.weapon; m.armor = c.armor;
  recalcMax(i); m.hp = m.mhp; m.mp = m.mmp;
}
static void addGold(uint16_t g) { S.gold = (S.gold + g > 9999) ? 9999 : S.gold + g; }

// ============================================================== map
static void loadMap(uint8_t id) {
  fx_read(FX_mapHeaders + (u24)id * 16, &H, 16);
  fx_read(FX_mapEvents + H.eOff, E, H.nEv * 8);
  S.map = id;
}
static uint8_t evVisible(uint8_t i) {
  uint8_t c = E[i].cond;
  if (c == 0xFF) return 1;
  if (c & 0x80) return flag(c & 0x7F);
  return !flag(c);
}
static int8_t evAt(int16_t x, int16_t y, uint8_t typeMask) {
  for (uint8_t i = 0; i < H.nEv; i++)
    if (E[i].x == x && E[i].y == y && ((1 << E[i].type) & typeMask) && evVisible(i)) return i;
  return -1;
}
static uint8_t tileAt(int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= H.w || y >= H.h) return H.border;
  int8_t e = evAt(x, y, (1 << EV_CHEST) | (1 << EV_TILE));
  if (e >= 0) return E[e].type == EV_TILE ? E[e].spr : (flag(E[e].c) ? TILE_CHEST_OPEN : TILE_CHEST);
  return fx_byte(FX_mapTiles + H.tOff + (uint16_t)y * H.w + x);
}
static uint8_t tattr(uint8_t t) { return fx_byte(FX_tileAttr + t); }
static uint8_t blocked(int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= H.w || y >= H.h) return H.exitMap == 255;
  if (tattr(tileAt(x, y)) & 1) return 1;
  return evAt(x, y, 1 << EV_NPC) >= 0;
}
static void warpTo(uint8_t m, uint8_t x, uint8_t y) { loadMap(m); S.x = x; S.y = y; moveCnt = 0; }

static const int8_t DX[4] = { 0, 0, -1, 1 };
static const int8_t DY[4] = { 1, -1, 0, 0 };

static void drawSprite(int16_t x, int16_t y, uint8_t id, uint8_t flip) {
  uint8_t g[16]; fx_read(FX_spriteGfx + (u24)id * 16, g, 16);
  blit(x, y, g + 8, 8, 1, 1, flip);
  blit(x, y, g, 8, 1, 0, flip);
}

static uint8_t isqrt(uint16_t v) { uint8_t r = 0; while ((uint16_t)(r + 1) * (r + 1) <= v) r++; return r; }
static void darkness() {
  for (uint8_t x = 0; x < 128; x++) {
    int16_t dx = (int16_t)x - 60; uint16_t d2 = dx * dx;
    uint8_t h1 = d2 <= 23 * 23 ? isqrt(23 * 23 - d2) : 0, h2 = d2 <= 30 * 30 ? isqrt(30 * 30 - d2) : 0;
    uint8_t in1 = d2 <= 23 * 23, in2 = d2 <= 30 * 30;
    for (uint8_t p = 0; p < 8; p++) {
      uint8_t m = 0;
      for (uint8_t b = 0; b < 8; b++) {
        int8_t y = p * 8 + b; int8_t dy = y - 28; if (dy < 0) dy = -dy;
        if (in1 && dy <= h1) m |= 1 << b;
        else if (in2 && dy <= h2 && ((x + y) & 1)) m |= 1 << b;
      }
      fb[p * 128 + x] &= m;
    }
  }
}

static void drawField() {
  int16_t camX = S.x * 8 - DX[S.dir] * moveCnt - 56;
  int16_t camY = S.y * 8 - DY[S.dir] * moveCnt - 24;
  int16_t tx0 = camX >> 3, ty0 = camY >> 3;
  int8_t ox = camX & 7, oy = camY & 7;
  uint8_t g[8];
  for (uint8_t ty = 0; ty < 9; ty++)
    for (uint8_t tx = 0; tx < 17; tx++) {
      uint8_t t = tileAt(tx0 + tx, ty0 + ty);
      if (t == TILE_VOID) continue;
      fx_read(FX_tileGfx + (u24)t * 8, g, 8);
      blit(tx * 8 - ox, ty * 8 - oy, g, 8, 1, 0, 0);
    }
  for (uint8_t i = 0; i < H.nEv; i++)
    if (E[i].type == EV_NPC && E[i].spr != 0xFF && evVisible(i))
      drawSprite(E[i].x * 8 - camX, E[i].y * 8 - camY, E[i].spr, 0);
  uint8_t f = (moveCnt && ((moveCnt >> 2) & 1)) ? 1 : 0;
  uint8_t base = S.dir == 0 ? SPR_HERO_D0 : S.dir == 1 ? SPR_HERO_U0 : SPR_HERO_R0;
  drawSprite(56, 24, base + f, S.dir == 2);
  if (H.flags & 1) darkness();
}

// ============================================================== dialog
static u24 dAddr; static uint8_t dRam, dRet;
static uint16_t dPos; static uint8_t dShown, dLen;
static char dc(uint16_t i) { return dRam ? tb[i] : (char)fx_byte(dAddr + i); }
static void dPage() { dLen = 0; char c; while ((c = dc(dPos + dLen)) && c != '\f') dLen++; dShown = 0; }
static void openDialog(uint8_t ram, u24 a, uint8_t ret) { dRam = ram; dAddr = a; dPos = 0; dRet = ret; dPage(); mode = M_DIALOG; }
static void wrapTb() {   // word-wrap tb to 20 columns, 2 lines per page
  uint8_t start = 0, lines = 0; int16_t sp = -1;
  for (uint8_t i = 0; tb[i]; i++) {
    if (tb[i] == ' ') sp = i;
    if (i - start >= 20 && sp > (int16_t)start) { tb[sp] = (lines & 1) ? '\f' : '\n'; lines++; start = sp + 1; sp = -1; }
  }
}
static void say() { wrapTb(); openDialog(1, 0, mode == M_DIALOG ? dRet : mode); }   // show tb
static void scriptStep();
static void resume() { if (sActive) scriptStep(); }

static void drawBottomBox() { box(0, 39, 128, 25, 1); }
static void drawDialog() {
  drawBottomBox();
  int16_t x = 5, y = 43;
  for (uint8_t i = 0; i < dShown; i++) {
    char c = dc(dPos + i);
    if (c == '\n') { x = 5; y = 52; continue; }
    drawChar(x, y, c, 0); x += 6;
  }
  if (dShown >= dLen && dc(dPos + dLen) == '\f' && (frame & 16)) drawChar(117, 56, '^', 0);
}
static void updateDialog() {
  if (dShown < dLen) { dShown += 2; if (dShown > dLen) dShown = dLen; }
  if (pressed & (BTN_A | BTN_B)) {
    if (dShown < dLen) { dShown = dLen; return; }
    if (dc(dPos + dLen) == '\f') { dPos += dLen + 1; dPage(); sfx(SFX_CURSOR); return; }
    mode = dRet;
    if (mode == M_FIELD) resume();
  }
}

// ============================================================== forward decls
static void startBattle(uint8_t eid, uint8_t cnt, uint8_t scripted);
static void openShop(uint8_t id);
static void openInn(uint8_t cost);
static void openMenu();

// ============================================================== scripts
static uint8_t sb(uint16_t a) { return fx_byte(FX_scripts + a); }
static void runScript(uint16_t off) { spc = off; sActive = 1; scriptStep(); }
static void scriptStep() {
  while (sActive) {
    uint8_t op = sb(spc++);
    uint8_t a = sb(spc), b = sb(spc + 1);
    switch (op) {
      case OP_END: sActive = 0; mode = M_FIELD; return;
      case OP_SAY: spc += 2; openDialog(0, FX_texts + (a | (uint16_t)b << 8), M_FIELD); return;
      case OP_IFF: spc += 2; if (flag(a)) spc += b; break;
      case OP_IFN: spc += 2; if (!flag(a)) spc += b; break;
      case OP_SET: spc++; setFlag(a, 1); break;
      case OP_CLR: spc++; setFlag(a, 0); break;
      case OP_GIVE: spc += 2; S.bag[a] = S.bag[a] + b > 99 ? 99 : S.bag[a] + b; break;
      case OP_JOIN: spc++; joinMember(a); break;
      case OP_INN: spc++; openInn(a); return;
      case OP_SHOP: spc++; openShop(a); return;
      case OP_BATTLE: spc += 2; startBattle(a, b, 1); return;
      case OP_GOLD: spc += 2; addGold(a | (uint16_t)b << 8); break;
      case OP_WARP: { uint8_t c = sb(spc + 2); spc += 3; warpTo(a, b, c); break; }
      case OP_HEAL: healAll(); break;
      case OP_ENDDEMO: mode = M_END; return;
      case OP_JMP: spc += 1 + a; break;
      default: sActive = 0; mode = M_FIELD; return;
    }
  }
}

// ============================================================== field
static void interact() {
  int16_t fx = S.x + DX[S.dir], fy = S.y + DY[S.dir];
  int8_t e = evAt(fx, fy, (1 << EV_NPC) | (1 << EV_CHEST));
  if (e < 0 && (tattr(tileAt(fx, fy)) & 4)) { fx += DX[S.dir]; fy += DY[S.dir]; e = evAt(fx, fy, 1 << EV_NPC); }
  if (e < 0) return;
  Ev &v = E[e];
  if (v.type == EV_CHEST) {
    tbClear();
    if (flag(v.c)) { tbP(P("IT'S EMPTY.")); }
    else {
      setFlag(v.c, 1); sfx(SFX_OPEN);
      tbP(P("FOUND "));
      if (v.a == 0xFF) { tbNum(v.b); tbP(P(" GOLD!")); addGold(v.b); }
      else { tbItem(v.a); if (v.b > 1) { tbP(P(" X")); tbNum(v.b); } tbC('!'); S.bag[v.a] += v.b; }
    }
    mode = M_FIELD; say(); return;
  }
  sfx(SFX_OK);
  runScript(v.a | (uint16_t)v.b << 8);
}

static void randomBattle() {
  uint8_t tbl = S.x < H.split ? H.encA : H.encB;
  if (tbl == 255) return;
  uint8_t t[10]; fx_read(FX_encTables + tbl * ENC_SIZE, t, ENC_SIZE);
  uint8_t k = rnd(t[0]);
  uint8_t lo = t[2 + k * 3], hi = t[3 + k * 3];
  startBattle(t[1 + k * 3], lo + rnd(hi - lo + 1), 0);
}

static void arrive() {
  if (S.x >= H.w || S.y >= H.h) { warpTo(H.exitMap, H.exitX, H.exitY); return; }
  int8_t e = evAt(S.x, S.y, (1 << EV_WARP) | (1 << EV_TRIGGER));
  if (e >= 0) {
    if (E[e].type == EV_WARP) { warpTo(E[e].a, E[e].b, E[e].c); sfx(SFX_CURSOR); }
    else runScript(E[e].a | (uint16_t)E[e].b << 8);
    return;
  }
  if (!(H.flags & 2) && !noEnc && (tattr(tileAt(S.x, S.y)) & 2)) {
    if (++steps >= encLimit) { steps = 0; encLimit = 12 + rnd(22); randomBattle(); }
  }
}

static void updateField() {
  if (moveCnt) { moveCnt--; if (!moveCnt) arrive(); if (moveCnt || mode != M_FIELD) return; }
  if (pressed & BTN_B) { openMenu(); return; }
  if (pressed & BTN_A) { interact(); return; }
  int8_t d = -1;
  if (held & BTN_DOWN) d = 0; else if (held & BTN_UP) d = 1; else if (held & BTN_LEFT) d = 2; else if (held & BTN_RIGHT) d = 3;
  if (d < 0) return;
  S.dir = d;
  int16_t nx = S.x + DX[d], ny = S.y + DY[d];
  if (nx < 0 || ny < 0 || nx >= H.w || ny >= H.h) { if (H.exitMap != 255) warpTo(H.exitMap, H.exitX, H.exitY); return; }
  if (!blocked(nx, ny)) { S.x = (uint8_t)nx; S.y = (uint8_t)ny; moveCnt = 8; }
}

// ============================================================== shared list UI
// list in the top box (0,0,128,40): 4 rows visible
static uint8_t lsel, ltop, lcount;
static uint8_t litems[12];
typedef void (*RowFn)(uint8_t idx, int16_t y, uint8_t inv);
static void drawList(RowFn fn) {
  box(0, 0, 128, 40, 1);
  if (lsel < ltop) ltop = lsel;
  if (lsel >= ltop + 4) ltop = lsel - 3;
  for (uint8_t r = 0; r < 4 && ltop + r < lcount; r++) {
    uint8_t i = ltop + r; int16_t y = 4 + r * 8;
    if (i == lsel) { drawChar(5, y, '>', 0); }
    fn(i, y, 0);
  }
  if (ltop > 0) drawChar(117, 4, '+', 0);
  if (ltop + 4 < lcount) drawChar(117, 28, '^', 0);
}
static uint8_t listNav() {   // returns 1 on A, 2 on B
  if ((pressed & BTN_DOWN) && lcount) { lsel = (lsel + 1) % lcount; sfx(SFX_CURSOR); }
  if ((pressed & BTN_UP) && lcount) { lsel = (lsel + lcount - 1) % lcount; sfx(SFX_CURSOR); }
  if (pressed & BTN_A) return 1;
  if (pressed & BTN_B) { sfx(SFX_CURSOR); return 2; }
  return 0;
}

// party list (full width) used by menus
static void drawParty(int8_t cursor, uint8_t showEquip, uint8_t equipKind) {
  box(0, 0, 128, 40, 1);
  uint8_t r = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (!joined(i)) continue;
    int16_t y = 4 + r * 8; r++;
    if (cursor == i) drawChar(5, y, '>', 0);
    drawTextFx(11, y, memberName(i), 5, 0);
    if (showEquip) {
      drawTextFx(41, y, itemName(equipKind == IK_WEAPON ? S.m[i].weapon : S.m[i].armor), 12, 0);
    } else {
      drawNum(41, y, S.m[i].hp, 3, 0); drawChar(59, y, '/', 0); drawNum(65, y, S.m[i].mhp, 3, 0);
      if (S.m[i].mmp) { drawNum(89, y, S.m[i].mp, 2, 0); drawChar(101, y, '/', 0); drawNum(107, y, S.m[i].mmp, 2, 0); }
    }
  }
}
static uint8_t partyNav(uint8_t *cur) {
  if (pressed & (BTN_DOWN | BTN_UP)) {
    int8_t d = (pressed & BTN_DOWN) ? 1 : 3;
    uint8_t c = *cur;
    do { c = (c + d) & 3; } while (!joined(c));
    *cur = c; sfx(SFX_CURSOR);
  }
  if (pressed & BTN_A) return 1;
  if (pressed & BTN_B) { sfx(SFX_CURSOR); return 2; }
  return 0;
}
static uint8_t firstJoined() { for (uint8_t i = 0; i < 4; i++) if (joined(i)) return i; return 0; }

// item use outside/inside battle. returns 1 if consumed
static uint8_t applyItem(uint8_t it, uint8_t t) {
  ItemDef d; itemDef(it, &d); Member &m = S.m[t];
  tbClear();
  if (d.kind == IK_HEAL || d.kind == IK_MP) {
    if (!m.hp) { tbMember(t); tbP(P(" IS DOWN.")); return 0; }
    if (d.kind == IK_HEAL) { uint16_t h = m.mhp - m.hp < d.p1 ? m.mhp - m.hp : d.p1; m.hp += h; tbMember(t); tbP(P(" HEALS ")); tbNum(h); tbC('.'); }
    else { uint8_t h = m.mmp - m.mp < d.p1 ? m.mmp - m.mp : d.p1; m.mp += h; tbMember(t); tbP(P(" GAINS ")); tbNum(h); tbP(P(" MP.")); }
  } else if (d.kind == IK_REVIVE) {
    if (m.hp) { tbP(P("NO EFFECT.")); return 0; }
    m.hp = (uint32_t)m.mhp * d.p1 / 100; if (!m.hp) m.hp = 1;
    tbMember(t); tbP(P(" IS BACK UP!"));
  } else { tbP(P("CAN'T USE THAT NOW.")); return 0; }
  sfx(SFX_HEAL);
  S.bag[it]--;
  return 1;
}

// ============================================================== field menu
enum { MS_MAIN, MS_ITEM, MS_ITEMT, MS_CASTER, MS_SPELL, MS_SPELLT, MS_STATUSW, MS_STATUS, MS_SAVED };
static uint8_t ms, msel, mcur, marg;

static void openMenu() { mode = M_MENU; ms = MS_MAIN; msel = 0; sfx(SFX_OK); }

static void buildBag(uint8_t battleOnly) {
  lcount = 0;
  for (uint8_t i = 0; i < BAG_SIZE; i++)
    if (S.bag[i]) {
      if (battleOnly) { ItemDef d; itemDef(i, &d); if (d.kind > IK_BOMB) continue; }
      litems[lcount++] = i;
    }
}
static void rowItem(uint8_t i, int16_t y, uint8_t inv) {
  drawTextFx(11, y, itemName(litems[i]), 12, inv);
  drawChar(95, y, 'X', inv); drawNum(101, y, S.bag[litems[i]], 2, inv);
}
static uint8_t spellCaster;
static void buildSpells(uint8_t c) {
  lcount = 0;
  for (uint8_t i = 0; i < SPELL_COUNT; i++) { SpellDef s; spellDef(i, &s); if (s.who == c && S.m[c].lvl >= s.lvl) litems[lcount++] = i; }
}
static void rowSpell(uint8_t i, int16_t y, uint8_t inv) {
  SpellDef s; spellDef(litems[i], &s);
  drawTextFx(11, y, spellName(litems[i]), 9, inv);
  drawNum(89, y, s.mp, 2, inv); drawTextP(101, y, P("MP"), inv);
}
static void itemDesc(uint8_t it) {
  ItemDef d; itemDef(it, &d);
  const char *s = P("");
  switch (d.kind) {
    case IK_HEAL: s = P("RESTORES HP."); break;
    case IK_MP: s = P("RESTORES MP."); break;
    case IK_REVIVE: s = P("REVIVES AN ALLY."); break;
    case IK_BOMB: s = P("BURNS ALL FOES."); break;
    case IK_KEY: s = P("OPENS THE CRYPT."); break;
  }
  drawTextP(5, 43, s, 0);
}

static void drawMenu() {
  switch (ms) {
    case MS_MAIN: case MS_SAVED:
      drawParty(-1, 0, 0);
      drawBottomBox();
      if (ms == MS_SAVED) { drawTextP(5, 43, P("YOUR JOURNEY IS"), 0); drawTextP(5, 52, P("SAVED."), 0); break; }
      { const char *lab[4] = { P("ITEM"), P("STATUS"), P("SPELL"), P("SAVE") };
        for (uint8_t i = 0; i < 4; i++) {
          int16_t x = (i < 2) ? 5 : 53, y = (i & 1) ? 52 : 43;
          if (msel == i) drawChar(x, y, '>', 0);
          drawTextP(x + 6, y, lab[i], 0);
        } }
      drawChar(97, 52, 'G', 0); drawNum(103, 52, S.gold, 3, 0);
      break;
    case MS_ITEM:
      drawList(rowItem); drawBottomBox();
      if (lcount) itemDesc(litems[lsel]); else drawTextP(5, 43, P("NO ITEMS."), 0);
      break;
    case MS_ITEMT: case MS_SPELLT: case MS_STATUSW: case MS_CASTER:
      drawParty(mcur, 0, 0); drawBottomBox();
      drawTextP(5, 43, ms == MS_CASTER ? P("WHO CASTS?") : ms == MS_STATUSW ? P("WHOSE STATUS?") : P("ON WHOM?"), 0);
      break;
    case MS_SPELL:
      drawList(rowSpell); drawBottomBox();
      drawTextFx(5, 43, memberName(spellCaster), 5, 0); drawTextP(41, 43, P("MP"), 0);
      drawNum(59, 43, S.m[spellCaster].mp, 2, 0); drawChar(71, 43, '/', 0); drawNum(77, 43, S.m[spellCaster].mmp, 2, 0);
      break;
    case MS_STATUS: {
      box(0, 0, 128, 64, 1);
      uint8_t i = mcur; Member &m = S.m[i]; Stats s; stats(i, &s);
      int16_t x = drawTextFx(5, 4, memberName(i), 5, 0);
      drawTextFx(41, 4, FX_classNames + i * 8, 8, 0);
      drawTextP(89, 4, P("LV"), 0); drawNum(101, 4, m.lvl, 2, 0);
      drawTextP(5, 12, P("HP"), 0); drawNum(23, 12, m.hp, 3, 0); drawChar(41, 12, '/', 0); drawNum(47, 12, m.mhp, 3, 0);
      if (m.mmp) { drawTextP(71, 12, P("MP"), 0); drawNum(89, 12, m.mp, 2, 0); drawChar(101, 12, '/', 0); drawNum(107, 12, m.mmp, 2, 0); }
      drawTextP(5, 20, P("ATK"), 0); drawNum(29, 20, s.atk, 3, 0); drawTextP(59, 20, P("DEF"), 0); drawNum(83, 20, s.def, 3, 0);
      drawTextP(5, 28, P("AGI"), 0); drawNum(29, 28, s.agi, 3, 0); drawTextP(59, 28, P("MAG"), 0); drawNum(83, 28, s.mag, 3, 0);
      drawTextP(5, 36, P("NEXT"), 0);
      { uint16_t nx = xpFor(m.lvl); drawNum(35, 36, nx == 65535 ? 0 : nx - m.xp, 4, 0); drawTextP(65, 36, P("XP"), 0); }
      drawTextP(5, 44, P("W:"), 0); drawTextFx(17, 44, itemName(m.weapon), 12, 0);
      drawTextP(5, 52, P("A:"), 0); drawTextFx(17, 52, itemName(m.armor), 12, 0);
      (void)x;
      break; }
  }
}

static uint8_t useSpellField(uint8_t sp, uint8_t caster, uint8_t t) {
  SpellDef s; spellDef(sp, &s); Stats st; stats(caster, &st);
  tbClear();
  if (S.m[caster].mp < s.mp) { tbP(P("NOT ENOUGH MP.")); return 0; }
  if (s.kind == SK_HEAL1) {
    if (!S.m[t].hp) { tbP(P("NO EFFECT.")); return 0; }
    uint16_t h = s.pow + st.mag + rnd(6); if (h > S.m[t].mhp - S.m[t].hp) h = S.m[t].mhp - S.m[t].hp;
    S.m[t].hp += h; tbMember(t); tbP(P(" HEALS ")); tbNum(h); tbC('.');
  } else if (s.kind == SK_HEALALL) {
    for (uint8_t i = 0; i < 4; i++) if (alive(i)) { uint16_t h = s.pow + st.mag / 2 + rnd(4); S.m[i].hp = S.m[i].hp + h > S.m[i].mhp ? S.m[i].mhp : S.m[i].hp + h; }
    tbP(P("EVERYONE HEALS."));
  } else { tbP(P("NOT HERE.")); return 0; }
  S.m[caster].mp -= s.mp; sfx(SFX_HEAL);
  return 1;
}

static void updateMenu() {
  switch (ms) {
    case MS_SAVED: if (pressed & (BTN_A | BTN_B)) ms = MS_MAIN; break;
    case MS_MAIN:
      if (pressed & (BTN_UP | BTN_DOWN)) { msel ^= 1; sfx(SFX_CURSOR); }
      if (pressed & (BTN_LEFT | BTN_RIGHT)) { msel ^= 2; sfx(SFX_CURSOR); }
      if (pressed & BTN_B) { mode = M_FIELD; return; }
      if (pressed & BTN_A) {
        sfx(SFX_OK);
        if (msel == 0) { buildBag(0); lsel = ltop = 0; ms = MS_ITEM; }
        else if (msel == 1) { mcur = firstJoined(); ms = MS_STATUSW; }
        else if (msel == 2) { mcur = 2; ms = MS_CASTER; }
        else { S.magic = SAVE_MAGIC; save_write(&S, sizeof(S)); hasSave = 1; ms = MS_SAVED; }
      }
      break;
    case MS_ITEM: {
      uint8_t r = listNav();
      if (r == 2) ms = MS_MAIN;
      if (r == 1 && lcount) {
        ItemDef d; itemDef(litems[lsel], &d);
        if (d.kind <= IK_REVIVE) { marg = litems[lsel]; mcur = firstJoined(); ms = MS_ITEMT; sfx(SFX_OK); }
        else { tbClear(); tbP(P("CAN'T USE THAT HERE.")); sfx(SFX_DENY); say(); }
      }
      break; }
    case MS_ITEMT: {
      uint8_t r = partyNav(&mcur);
      if (r == 2) ms = MS_ITEM;
      if (r == 1) { if (!applyItem(marg, mcur)) sfx(SFX_DENY); buildBag(0); if (lsel >= lcount && lcount) lsel = lcount - 1; ms = lcount ? MS_ITEM : MS_MAIN; say(); }
      break; }
    case MS_CASTER: {
      uint8_t r = partyNav(&mcur);
      if (r == 2) ms = MS_MAIN;
      if (r == 1) {
        if (S.m[mcur].mmp && S.m[mcur].hp) { spellCaster = mcur; buildSpells(mcur); lsel = ltop = 0; ms = MS_SPELL; sfx(SFX_OK); }
        else sfx(SFX_DENY);
      }
      break; }
    case MS_SPELL: {
      uint8_t r = listNav();
      if (r == 2) ms = MS_CASTER;
      if (r == 1 && lcount) {
        SpellDef s; spellDef(litems[lsel], &s); marg = litems[lsel];
        if (s.kind == SK_HEAL1) { mcur = firstJoined(); ms = MS_SPELLT; sfx(SFX_OK); }
        else { useSpellField(marg, spellCaster, 0); if (s.kind != SK_HEALALL) sfx(SFX_DENY); say(); }
      }
      break; }
    case MS_SPELLT: {
      uint8_t r = partyNav(&mcur);
      if (r == 2) ms = MS_SPELL;
      if (r == 1) { if (!useSpellField(marg, spellCaster, mcur)) sfx(SFX_DENY); say(); }
      break; }
    case MS_STATUSW: {
      uint8_t r = partyNav(&mcur);
      if (r == 2) ms = MS_MAIN;
      if (r == 1) { ms = MS_STATUS; sfx(SFX_OK); }
      break; }
    case MS_STATUS:
      if (pressed & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
        int8_t d = (pressed & (BTN_RIGHT | BTN_DOWN)) ? 1 : 3;
        do { mcur = (mcur + d) & 3; } while (!joined(mcur));
        sfx(SFX_CURSOR);
      }
      if (pressed & (BTN_A | BTN_B)) ms = MS_STATUSW;
      break;
  }
}

// ============================================================== shop & inn
static uint8_t shopId, shopStage, shopItem, shopCur;
static void openShop(uint8_t id) {
  shopId = id; shopStage = 0; mode = M_SHOP;
  uint8_t ids[SHOP_SIZE]; fx_read(FX_shopDefs + id * SHOP_SIZE, ids, SHOP_SIZE);
  lcount = 0; for (uint8_t i = 0; i < SHOP_SIZE && ids[i] != 255; i++) litems[lcount++] = ids[i];
  lsel = ltop = 0;
}
static void rowShop(uint8_t i, int16_t y, uint8_t inv) {
  ItemDef d; itemDef(litems[i], &d);
  drawTextFx(11, y, itemName(litems[i]), 12, inv);
  drawNum(95, y, d.price, 3, inv);
}
static void drawShop() {
  if (shopStage == 0) {
    drawList(rowShop); drawBottomBox();
    ItemDef d; itemDef(litems[lsel], &d);
    if (d.kind >= IK_WEAPON) {
      drawTextP(5, 43, d.kind == IK_WEAPON ? P("ATK+") : P("DEF+"), 0); drawNum(29, 43, d.p1, 2, 0);
      if (d.p2) { drawTextP(47, 43, P("MAG+"), 0); drawNum(71, 43, d.p2, 2, 0); }
      int16_t x = 5;
      if (d.who == 15) drawTextP(5, 52, P("ANYONE"), 0);
      else for (uint8_t i = 0; i < 4; i++) if (d.who & (1 << i)) x = drawTextFx(x, 52, memberName(i), 5, 0) + 6;
    } else itemDesc(litems[lsel]);
    drawChar(89, 52, 'G', 0); drawNum(95, 52, S.gold, 4, 0);
  } else {
    ItemDef d; itemDef(shopItem, &d);
    drawParty(shopCur, 1, d.kind); drawBottomBox();
    drawTextP(5, 43, P("EQUIP ON WHOM?"), 0);
    drawChar(89, 52, 'G', 0); drawNum(95, 52, S.gold, 4, 0);
  }
}
static void updateShop() {
  if (shopStage == 0) {
    uint8_t r = listNav();
    if (r == 2) { tbClear(); tbP(P("COME BACK ANYTIME!")); mode = M_FIELD; say(); return; }
    if (r != 1) return;
    ItemDef d; itemDef(litems[lsel], &d);
    if (S.gold < d.price) { sfx(SFX_DENY); tbClear(); tbP(P("YOU CAN'T AFFORD IT.")); say(); return; }
    if (d.kind >= IK_WEAPON) {
      shopItem = litems[lsel]; shopStage = 1; shopCur = firstJoined();
      while (!(d.who & (1 << shopCur)) || !joined(shopCur)) { shopCur = (shopCur + 1) & 3; if (shopCur == firstJoined()) break; }
      if (!(d.who & (1 << shopCur)) || !joined(shopCur)) { shopStage = 0; sfx(SFX_DENY); tbClear(); tbP(P("NOBODY CAN USE THAT.")); say(); }
      else sfx(SFX_OK);
      return;
    }
    if (S.bag[litems[lsel]] >= 99) { sfx(SFX_DENY); return; }
    S.gold -= d.price; S.bag[litems[lsel]]++; sfx(SFX_OPEN);
    tbClear(); tbP(P("BOUGHT ")); tbItem(litems[lsel]); tbP(P(". YOU HAVE ")); tbNum(S.bag[litems[lsel]]); tbC('.'); say();
  } else {
    uint8_t r = partyNav(&shopCur);
    if (r == 2) shopStage = 0;
    if (r == 1) {
      ItemDef d; itemDef(shopItem, &d);
      if (!(d.who & (1 << shopCur))) { sfx(SFX_DENY); tbClear(); tbMember(shopCur); tbP(P(" CAN'T USE IT.")); say(); return; }
      S.gold -= d.price;
      if (d.kind == IK_WEAPON) S.m[shopCur].weapon = shopItem; else S.m[shopCur].armor = shopItem;
      sfx(SFX_OPEN); shopStage = 0;
      tbClear(); tbMember(shopCur); tbP(P(" EQUIPS ")); tbItem(shopItem); tbC('!'); say();
    }
  }
}

static uint8_t innCost, innSel, innFade;
static void openInn(uint8_t cost) { innCost = cost; innSel = 0; innFade = 0; mode = M_INN; }
static void drawInn() {
  if (innFade) return;   // black screen while resting
  drawBottomBox();
  int16_t x = drawTextP(5, 43, P("A NIGHT IS "), 0); x = drawNum(x, 43, innCost, 1, 0); drawTextP(x, 43, P(" GOLD."), 0);
  drawTextP(11, 52, P("REST"), 0); drawTextP(53, 52, P("LEAVE"), 0);
  drawChar(innSel ? 47 : 5, 52, '>', 0);
}
static void updateInn() {
  if (innFade) {
    if (--innFade == 0) { tbClear(); tbP(P("GOOD MORNING! YOU FEEL RESTED.")); mode = M_FIELD; say(); }
    return;
  }
  if (pressed & (BTN_LEFT | BTN_RIGHT)) { innSel ^= 1; sfx(SFX_CURSOR); }
  if (pressed & BTN_B) innSel = 1, pressed |= BTN_A;
  if (pressed & BTN_A) {
    if (innSel) { tbClear(); tbP(P("COME BACK ANYTIME.")); mode = M_FIELD; say(); return; }
    if (S.gold < innCost) { sfx(SFX_DENY); tbClear(); tbP(P("YOU'RE SHORT ON GOLD.")); mode = M_FIELD; say(); return; }
    S.gold -= innCost; healAll(); S.rmap = S.map; S.rx = S.x; S.ry = S.y; innFade = 60; sfx(SFX_HEAL);
  }
}

// ============================================================== battle
enum { BP_INTRO, BP_CMD, BP_SPELL, BP_ITEM, BP_ALLY, BP_MSG, BP_DONE };
enum { C_FIGHT, C_GUARD, C_STEAL, C_SPELL, C_ITEM, C_RUN };
struct Battle {
  EnemyDef d; uint8_t eid, cnt, cnt0; uint16_t hp[3];
  uint8_t scripted, phase, cur, csel, timer;
  uint8_t cmd[4], arg[4], tgt[4];
  uint8_t order[7], nord, oi;
  uint8_t ward, guardFor, turn, split, stolen, follow, ran, won, lvlI;
  uint8_t flashE, flashM, flashMi;
};
static Battle B;

static uint8_t enemiesAlive() { uint8_t n = 0; for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) n++; return n; }
static uint8_t partyAlive() { uint8_t n = 0; for (uint8_t i = 0; i < 4; i++) if (alive(i)) n++; return n; }
static int8_t firstEnemy() { for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) return i; return -1; }
static void tbEnemy() { tbFx(FX_enemyDefs + (u24)B.eid * ENEMY_SIZE, 12); }
static uint8_t enemyNameLen() { uint8_t n = 0; while (n < 12 && B.d.name[n]) n++; return n; }
static void bmsg(uint8_t next) { B.phase = BP_MSG; B.timer = 0; (void)next; }

static void startBattle(uint8_t eid, uint8_t cnt, uint8_t scripted) {
  memset(&B, 0, sizeof(B));
  B.eid = eid; B.cnt = B.cnt0 = cnt; B.scripted = scripted;
  fx_read(FX_enemyDefs + (u24)eid * ENEMY_SIZE, &B.d, ENEMY_SIZE);
  for (uint8_t i = 0; i < cnt; i++) B.hp[i] = B.d.hp;
  B.guardFor = 0xFF;
  mode = M_BATTLE; B.phase = BP_INTRO; B.timer = 24; sfx(SFX_ENC);
  tbClear();
  if (cnt > 1) { tbNum(cnt); tbC(' '); tbEnemy(); tbC('S'); tbP(P("\nAPPEAR!")); }
  else { tbEnemy(); tbP((B.d.flags & EF_BOSS) ? P("\nBLOCKS THE WAY!") : P("\nAPPEARS!")); }
}

static int8_t nextLiving(int8_t from) { for (int8_t i = from; i < 4; i++) if (alive(i)) return i; return -1; }
static void beginRound() {
  B.phase = BP_CMD; B.cur = nextLiving(0); B.csel = 0; B.guardFor = 0xFF;
}
static void beginExec();
static void battleAdvance();
static void nextMember() {
  int8_t n = nextLiving(B.cur + 1);
  if (n < 0) { beginExec(); battleAdvance(); } else { B.cur = n; B.csel = 0; B.phase = BP_CMD; }
}

static uint8_t speed(uint8_t a) {
  if (a < 4) { if (B.cmd[a] == C_GUARD) return 255; Stats s; stats(a, &s); return s.agi + rnd(s.agi / 2 + 2); }
  return B.d.agi + rnd(B.d.agi / 2 + 2);
}
static void beginExec() {
  uint8_t sp[7]; B.nord = 0; B.turn++;
  for (uint8_t i = 0; i < 4; i++) if (alive(i)) { B.order[B.nord] = i; sp[B.nord++] = speed(i); }
  for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) { B.order[B.nord] = 4 + i; sp[B.nord++] = speed(4 + i); }
  if ((B.d.flags & EF_BOSS) && B.cnt == 1) { B.order[B.nord] = 4; sp[B.nord++] = speed(4) / 2; }   // bosses act twice
  for (uint8_t i = 1; i < B.nord; i++)
    for (uint8_t j = i; j > 0 && sp[j] > sp[j - 1]; j--) {
      uint8_t t = sp[j]; sp[j] = sp[j - 1]; sp[j - 1] = t;
      t = B.order[j]; B.order[j] = B.order[j - 1]; B.order[j - 1] = t;
    }
  B.oi = 0;
}

static uint16_t phys(uint8_t atk, uint8_t def) {
  int16_t base = (int16_t)atk - def / 2; if (base < 2) base = 2;
  uint16_t d = base / 2 + rnd(base / 2 + 1);
  return d ? d : 1;
}
static void hitEnemy(uint8_t i, uint16_t dmg) {
  B.hp[i] = B.hp[i] > dmg ? B.hp[i] - dmg : 0; B.flashE = 14; sfx(SFX_HIT);
  if ((B.d.flags & EF_SPLIT) && !B.split && B.cnt == 1 && B.hp[0] && B.hp[0] <= B.d.hp / 2) B.follow = 1;
}
static void hitMember(uint8_t t, uint16_t dmg) {
  S.m[t].hp = S.m[t].hp > dmg ? S.m[t].hp - dmg : 0; B.flashM = 14; B.flashMi = t; sfx(SFX_HURT);
}
static void tbTakes(uint16_t dmg, uint8_t enemy, uint8_t idx) {
  tbC('\n');
  if (enemy) {
    tbEnemy();
    if (!B.hp[idx]) tbP(P(" FALLS!"));
    else if (enemyNameLen() + 9 + (dmg > 99) + (dmg > 9) <= 20) { tbP(P(" TAKES ")); tbNum(dmg); tbC('.'); }
    else { tbP(P(" -")); tbNum(dmg); }
  }
  else { tbMember(idx); if (S.m[idx].hp) { tbP(P(" TAKES ")); tbNum(dmg); tbC('.'); } else tbP(P(" FALLS!")); }
}
static uint8_t randomLiving() { uint8_t n = partyAlive(), k = rnd(n); for (uint8_t i = 0; i < 4; i++) if (alive(i) && k-- == 0) return i; return 0; }

static void actMember(uint8_t a) {
  Stats s; stats(a, &s);
  tbClear();
  int8_t t = firstEnemy();
  switch (B.cmd[a]) {
    case C_FIGHT: {
      uint16_t d = phys(s.atk, B.d.def);
      if (rnd(16) == 0) { d = d * 3 / 2 + 1; tbMember(a); tbP(P(" LANDS A CRIT!")); }
      else { tbMember(a); tbP(P(" ATTACKS!")); }
      hitEnemy(t, d); tbTakes(d, 1, t);
      break; }
    case C_GUARD: {
      uint8_t best = 0xFF; uint16_t bestPct = 1000;
      for (uint8_t i = 1; i < 4; i++) if (alive(i)) { uint16_t pc = (uint32_t)S.m[i].hp * 100 / S.m[i].mhp; if (pc < bestPct) { bestPct = pc; best = i; } }
      B.guardFor = best; tbMember(a);
      if (best == 0xFF) tbP(P(" STANDS GUARD."));
      else { tbP(P(" GUARDS ")); tbMember(best); tbC('.'); }
      break; }
    case C_STEAL: {
      tbMember(a); tbP(P(" STEALS...\n"));
      uint8_t ch = 45 + (s.agi > B.d.agi ? (s.agi - B.d.agi) * 3 : 0); if (ch > 90) ch = 90;
      if (B.stolen || B.d.steal == 255) tbP(P("NOTHING LEFT."));
      else if (rnd(100) < ch) { B.stolen = 1; if (S.bag[B.d.steal] < 99) S.bag[B.d.steal]++; tbP(P("GOT ")); tbItem(B.d.steal); tbC('!'); sfx(SFX_OPEN); }
      else tbP(P("NO LUCK."));
      break; }
    case C_SPELL: {
      SpellDef sp; spellDef(B.arg[a], &sp);
      tbMember(a); tbP(P(" CASTS ")); tbFx(spellName(B.arg[a]), 9); tbC('!');
      if (S.m[a].mp < sp.mp) { tbP(P("\nBUT LACKS MP.")); break; }
      S.m[a].mp -= sp.mp;
      if (sp.kind == SK_DMG1) { uint16_t d = sp.pow + s.mag / 2 + rnd(5); hitEnemy(t, d); tbTakes(d, 1, t); }
      else if (sp.kind == SK_DMGALL) {
        uint8_t k = 0;
        for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) { hitEnemy(i, sp.pow + s.mag / 3 + rnd(4)); if (!B.hp[i]) k++; }
        if (k) { tbC('\n'); tbNum(k); tbP(k > 1 ? P(" FOES FALL!") : P(" FOE FALLS!")); } else tbP(P("\nSPARKS RAIN DOWN."));
      } else if (sp.kind == SK_HEAL1) {
        uint8_t tg = B.tgt[a]; tbC('\n');
        if (!S.m[tg].hp) { tbP(P("NO EFFECT.")); break; }
        uint16_t h = sp.pow + s.mag + rnd(6); if (h > S.m[tg].mhp - S.m[tg].hp) h = S.m[tg].mhp - S.m[tg].hp;
        S.m[tg].hp += h; tbMember(tg); tbP(P(" HEALS ")); tbNum(h); tbC('.'); sfx(SFX_HEAL);
      } else if (sp.kind == SK_HEALALL) {
        for (uint8_t i = 0; i < 4; i++) if (alive(i)) { uint16_t h = sp.pow + s.mag / 2 + rnd(4); S.m[i].hp = S.m[i].hp + h > S.m[i].mhp ? S.m[i].mhp : S.m[i].hp + h; }
        tbP(P("\nEVERYONE HEALS.")); sfx(SFX_HEAL);
      } else { B.ward = 1; tbP(P("\nDEFENSE RISES.")); sfx(SFX_HEAL); }
      break; }
    case C_ITEM: {
      uint8_t it = B.arg[a]; ItemDef d; itemDef(it, &d);
      if (!S.bag[it]) { tbMember(a); tbP(P(" FINDS NONE LEFT.")); break; }
      if (d.kind == IK_BOMB) {
        S.bag[it]--; tbMember(a); tbP(P(" BURNS A CANDLE!"));
        uint8_t k = 0;
        for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) { hitEnemy(i, (d.p1 + rnd(6)) * ((B.d.flags & EF_UNDEAD) ? 2 : 1)); if (!B.hp[i]) k++; }
        tbC('\n'); if (k) { tbNum(k); tbP(k > 1 ? P(" FOES FALL!") : P(" FOE FALLS!")); } else tbP(P("FOES ARE SCORCHED."));
      } else {
        char keep[24]; applyItem(it, B.tgt[a]); memcpy(keep, tb, sizeof(keep)); keep[23] = 0;
        tbClear(); tbMember(a); tbP(P(" USES ")); tbItem(it); tbC('.'); tbC('\n');
        for (uint8_t i = 0; keep[i]; i++) tbC(keep[i]);
      }
      break; }
  }
}

static void actEnemy(uint8_t e) {
  tbClear();
  uint8_t f = B.d.flags;
  if ((f & EF_FLARE) && B.turn % 3 == 0) {
    tbP(P("THE SEAL FLARES!\nTHE PARTY IS SEARED."));
    for (uint8_t i = 0; i < 4; i++) if (alive(i)) { uint8_t d = 16 + rnd(7); if (B.ward) d = d * 2 / 3; hitMember(i, d); }
    return;
  }
  uint8_t t = randomLiving();
  uint8_t shield = (B.guardFor == t && alive(0) && t != 0);
  uint8_t victim = shield ? 0 : t;
  Stats s; stats(victim, &s);
  uint16_t def = B.ward ? s.def * 3 / 2 : s.def;
  uint16_t d;
  tbEnemy();
  if ((f & EF_FIRE) && rnd(3) == 0) { tbP(P(" SPITS FIRE!")); d = B.d.atk / 2 + rnd(6); if (B.ward) d = d * 2 / 3; }
  else if ((f & EF_CHILL) && rnd(5) == 0) { tbP(P(" CHILLS!")); d = B.d.atk / 2 + rnd(6); }
  else { tbP(enemyNameLen() > 11 ? P(" LUNGES!") : P(" ATTACKS!")); d = phys(B.d.atk, def); }
  if (shield) { d = (d + 1) / 2; tbClear(); tbMember(0); tbP(P(" SHIELDS ")); tbMember(t); tbC('!'); }
  hitMember(victim, d); tbTakes(d, 0, victim);
}

static void winBattle();
static void battleAdvance() {
  // follow-up message for the split
  if (B.follow) {
    B.follow = 0; B.split = 1;
    uint16_t h = B.hp[0]; B.hp[0] = (h + 1) / 2; B.hp[1] = h / 2 + 1; B.cnt = 2;
    tbClear(); tbP(P("THE WELLSPAWN\nSPLITS IN TWO!")); B.flashE = 20; bmsg(0); return;
  }
  if (!enemiesAlive()) { winBattle(); return; }
  if (!partyAlive()) {
    B.won = 2; tbClear(); tbP(P("THE PARTY HAS\nFALLEN...")); bmsg(0); return;
  }
  while (B.oi < B.nord) {
    uint8_t a = B.order[B.oi++];
    if (a < 4) { if (!alive(a)) continue; actMember(a); bmsg(0); return; }
    if (!B.hp[a - 4]) continue;
    actEnemy(a - 4); bmsg(0); return;
  }
  beginRound();
}

static void winBattle() {
  if (B.won == 0) {
    uint16_t xp = (uint16_t)B.d.xp * B.cnt0, gold = (uint16_t)B.d.gold * B.cnt0;
    tbClear(); tbP(P("VICTORY!\n")); tbNum(xp); tbP(P(" XP  ")); tbNum(gold); tbP(P(" GOLD"));
    addGold(gold);
    for (uint8_t i = 0; i < 4; i++) if (alive(i)) { uint32_t v = (uint32_t)S.m[i].xp + xp; S.m[i].xp = v > 60000 ? 60000 : v; }
    B.won = 1; B.lvlI = 0; sfx(SFX_OK); bmsg(0); return;
  }
  for (; B.lvlI < 4; B.lvlI++) {
    uint8_t i = B.lvlI;
    if (!alive(i)) continue;
    Member &m = S.m[i];
    if (m.lvl <= XP_LEVELS && m.xp >= xpFor(m.lvl)) {
      uint16_t oh = m.mhp; uint8_t om = m.mmp;
      m.lvl++; recalcMax(i); m.hp += m.mhp - oh; m.mp += m.mmp - om;
      tbClear(); tbMember(i); tbP(P(" IS NOW LV ")); tbNum(m.lvl); tbC('!');
      for (uint8_t sp = 0; sp < SPELL_COUNT; sp++) { SpellDef s; spellDef(sp, &s); if (s.who == i && s.lvl == m.lvl) { tbC('\n'); tbP(P("LEARNED ")); tbFx(spellName(sp), 9); tbC('!'); } }
      sfx(SFX_LEVEL); bmsg(0); return;   // same member checked again next time
    }
  }
  B.phase = BP_DONE;
}

static void endBattle() {
  if (B.won == 2) {
    sActive = 0;
    S.gold /= 2; healAll(); warpTo(S.rmap, S.rx, S.ry); S.dir = 0;
    tbClear(); tbP(P("YOU WAKE AT THE INN. HALF YOUR GOLD IS GONE."));
    mode = M_FIELD; say(); return;
  }
  mode = M_FIELD;
  if (B.ran) sActive = 0;
  resume();
}

static void drawBattle() {
  uint8_t ea = enemiesAlive();
  if (ea && !(B.flashE & 2) && B.phase != BP_SPELL && B.phase != BP_ITEM) {
    for (uint8_t p = 0; p < 5; p++) fx_read(FX_enemyArt + (u24)B.d.art * 400 + p * 80, fb + p * 128 + 48, 80);
    if (ea > 1) { fill(113, 0, 15, 9, 0); drawChar(115, 1, 'X', 0); drawNum(121, 1, ea, 1, 0); }
  }
  if (B.phase == BP_SPELL) { drawList(rowSpell); }
  else if (B.phase == BP_ITEM) { drawList(rowItem); }
  else {
    box(0, 0, 48, 40, 0);
    uint8_t r = 0;
    for (uint8_t i = 0; i < 4; i++) {
      if (!joined(i)) continue;
      int16_t y = 3 + r * 9; r++;
      uint8_t hl = ((B.phase == BP_CMD) && B.cur == i) || (B.phase == BP_ALLY && B.csel == i) || (B.flashM && B.flashMi == i && (B.flashM & 2));
      if (hl) fill(2, y - 1, 44, 9, 1);
      drawTextFx(3, y, memberName(i), 4, hl);
      if (S.m[i].hp) drawNum(27, y, S.m[i].hp, 3, hl); else drawTextP(27, y, P("  -"), hl);
    }
  }
  drawBottomBox();
  if (B.phase == BP_CMD) {
    const char *lab[4] = { P("FIGHT"), 0, P("ITEM"), P("RUN") };
    for (uint8_t i = 0; i < 4; i++) {
      int16_t x = (i < 2) ? 5 : 47, y = (i & 1) ? 52 : 43;
      if (B.csel == i) drawChar(x, y, '>', 0);
      if (i == 1) drawTextFx(x + 6, y, FX_skillNames + B.cur * 6, 6, 0); else drawTextP(x + 6, y, lab[i], 0);
    }
    fill(87, 42, 37, 9, 1); drawTextFx(89, 43, memberName(B.cur), 5, 1);
    if (S.m[B.cur].mmp) { drawTextP(89, 52, P("MP"), 0); drawNum(107, 52, S.m[B.cur].mp, 2, 0); }
  } else if (B.phase == BP_ALLY) {
    drawTextP(5, 43, P("ON WHOM?"), 0);
  } else if (B.phase == BP_SPELL) {
    drawTextFx(5, 43, memberName(B.cur), 5, 0); drawTextP(41, 43, P("MP"), 0); drawNum(59, 43, S.m[B.cur].mp, 2, 0);
  } else if (B.phase == BP_ITEM) {
    if (lcount) itemDesc(litems[lsel]);
  } else {
    drawText(5, 43, tb, 0);
  }
}

static void updateBattle() {
  if (B.flashE) B.flashE--;
  if (B.flashM) B.flashM--;
  switch (B.phase) {
    case BP_INTRO:
      if (B.timer) { B.timer--; if (B.timer & 4) for (uint16_t i = 0; i < 1024; i++) fb[i] ^= 0xFF; return; }
      if (pressed & (BTN_A | BTN_B)) beginRound();
      break;
    case BP_MSG:
      B.timer++;
      if ((pressed & (BTN_A | BTN_B)) || B.timer > 150) {
        if (B.ran) { B.phase = BP_DONE; break; }
        if (B.won == 2) { B.phase = BP_DONE; break; }
        if (B.won == 1) { winBattle(); break; }
        battleAdvance();
      }
      break;
    case BP_DONE: endBattle(); break;
    case BP_CMD:
      if (pressed & (BTN_UP | BTN_DOWN)) { B.csel ^= 1; sfx(SFX_CURSOR); }
      if (pressed & (BTN_LEFT | BTN_RIGHT)) { B.csel ^= 2; sfx(SFX_CURSOR); }
      if (pressed & BTN_B) {
        int8_t p = -1; for (int8_t i = B.cur - 1; i >= 0; i--) if (alive(i)) { p = i; break; }
        if (p >= 0) { B.cur = p; B.csel = 0; sfx(SFX_CURSOR); }
      }
      if (pressed & BTN_A) {
        uint8_t c = B.cur;
        if (B.csel == 0) { B.cmd[c] = C_FIGHT; sfx(SFX_OK); nextMember(); }
        else if (B.csel == 1) {
          if (c == 0) { B.cmd[c] = C_GUARD; sfx(SFX_OK); nextMember(); }
          else if (c == 1) { B.cmd[c] = C_STEAL; sfx(SFX_OK); nextMember(); }
          else { buildSpells(c); lsel = ltop = 0; B.phase = BP_SPELL; sfx(SFX_OK); }
        } else if (B.csel == 2) {
          buildBag(1); if (!lcount) { sfx(SFX_DENY); break; }
          lsel = ltop = 0; B.phase = BP_ITEM; sfx(SFX_OK);
        } else {
          sfx(SFX_OK);
          tbClear();
          if (B.d.flags & EF_BOSS) { tbP(P("NO ESCAPE!")); }
          else {
            uint16_t pa = 0, n = 0; for (uint8_t i = 0; i < 4; i++) if (alive(i)) { Stats s; stats(i, &s); pa += s.agi; n++; }
            int16_t ch = 55 + ((int16_t)(pa / n) - B.d.agi) * 5; if (ch < 15) ch = 15; if (ch > 95) ch = 95;
            if (rnd(100) < ch) { tbP(P("THE PARTY FLEES!")); B.ran = 1; bmsg(0); return; }
            tbP(P("CAN'T GET AWAY!"));
          }
          // enemies get a free round
          for (uint8_t i = 0; i < 4; i++) B.cmd[i] = 0xFE;
          B.nord = 0; B.turn++;
          for (uint8_t i = 0; i < B.cnt; i++) if (B.hp[i]) B.order[B.nord++] = 4 + i;
          B.oi = 0; bmsg(0);
        }
      }
      break;
    case BP_SPELL: {
      uint8_t r = listNav();
      if (r == 2) B.phase = BP_CMD;
      if (r == 1 && lcount) {
        SpellDef s; spellDef(litems[lsel], &s);
        if (S.m[B.cur].mp < s.mp) { sfx(SFX_DENY); break; }
        B.cmd[B.cur] = C_SPELL; B.arg[B.cur] = litems[lsel]; sfx(SFX_OK);
        if (s.kind == SK_HEAL1) { B.phase = BP_ALLY; B.csel = firstJoined(); } else nextMember();
      }
      break; }
    case BP_ITEM: {
      uint8_t r = listNav();
      if (r == 2) B.phase = BP_CMD;
      if (r == 1) {
        ItemDef d; itemDef(litems[lsel], &d);
        B.cmd[B.cur] = C_ITEM; B.arg[B.cur] = litems[lsel]; sfx(SFX_OK);
        if (d.kind == IK_BOMB) nextMember(); else { B.phase = BP_ALLY; B.csel = firstJoined(); }
      }
      break; }
    case BP_ALLY: {
      uint8_t sel = B.csel;
      uint8_t r = partyNav(&sel); B.csel = sel;
      if (r == 2) { B.phase = BP_CMD; B.csel = 0; }
      if (r == 1) { B.tgt[B.cur] = B.csel; nextMember(); }
      break; }
  }
}

// ============================================================== title / end
static uint8_t tsel, tstage;
static void newGame() {
  memset(&S, 0, sizeof(S));
  S.magic = SAVE_MAGIC;
  S.joined = 0;
  for (uint8_t i = 0; i < 4; i++) if (i != 1) { joinMember(i); S.m[i].lvl = 1; S.m[i].xp = 0; recalcMax(i); S.m[i].hp = S.m[i].mhp; S.m[i].mp = S.m[i].mmp; }
  S.gold = 10;
  S.rmap = RESPAWN_MAP; S.rx = RESPAWN_X; S.ry = RESPAWN_Y;
  warpTo(START_MAP, START_X, START_Y); S.dir = 1;
  mode = M_FIELD;
  runScript(SCRIPT_INTRO);
}
static void drawTitle() {
  fx_read(FX_titleArt, fb, 1024);
  if (tstage) {
    fill(0, 46, 128, 18, 0);
    drawTextP(43, 48, P("NEW GAME"), 0);
    if (hasSave) drawTextP(43, 56, P("CONTINUE"), 0);
    drawChar(35, tsel ? 56 : 48, '>', 0);
  } else if (frame & 32) { fill(0, 46, 128, 18, 0); drawTextP(43, 52, P("PRESS A"), 0); }
}
static void updateTitle() {
  if (!tstage) { if (pressed & BTN_A) { tstage = 1; tsel = hasSave; sfx(SFX_OK); rs ^= frame * 251 + 7; } return; }
  if ((pressed & (BTN_UP | BTN_DOWN)) && hasSave) { tsel ^= 1; sfx(SFX_CURSOR); }
  if (pressed & BTN_A) {
    sfx(SFX_OK);
    if (tsel && save_read(&S, sizeof(S)) && S.magic == SAVE_MAGIC) { uint8_t x = S.x, y = S.y; loadMap(S.map); S.x = x; S.y = y; mode = M_FIELD; }
    else newGame();
  }
}
static void drawEnd() {
  drawTextP(16, 8, P("THE SEAL HOLDS..."), 0);
  drawTextP(46, 18, P("FOR NOW."), 0);
  drawTextP(19, 34, P("END OF THE DEMO"), 0);
  drawTextP(10, 44, P("THANKS FOR PLAYING!"), 0);
  if (frame & 32) drawTextP(43, 56, P("PRESS A"), 0);
}

// ============================================================== main
void game_init() {
  mode = M_TITLE; tstage = 0;
  Save tmp; hasSave = save_read(&tmp, sizeof(tmp)) && tmp.magic == SAVE_MAGIC;
}

void game_frame(uint8_t btn) {
  frame++;
  pressed = btn & ~prevBtn; prevBtn = btn; held = btn;
  if (pressed) rnd8();
  switch (mode) {
    case M_TITLE: updateTitle(); break;
    case M_FIELD: updateField(); break;
    case M_DIALOG: updateDialog(); break;
    case M_MENU: updateMenu(); break;
    case M_SHOP: updateShop(); break;
    case M_INN: updateInn(); break;
    case M_BATTLE: break;
    case M_END: if (pressed & BTN_A) { mode = M_FIELD; resume(); } break;
  }
  // draw
  switch (mode) {
    case M_TITLE: drawTitle(); break;
    case M_FIELD: drawField(); break;
    case M_DIALOG:
      if (dRet == M_MENU) drawMenu();
      else if (dRet == M_SHOP) drawShop();
      else if (dRet == M_BATTLE) drawBattle();
      else drawField();
      drawDialog(); break;
    case M_MENU: drawMenu(); break;
    case M_SHOP: drawShop(); break;
    case M_INN: drawField(); if (innFade) memset(fb, 0, 1024); drawInn(); break;
    case M_BATTLE: drawBattle(); updateBattle(); break;
    case M_END: drawEnd(); break;
  }
}

#ifndef ARDUINO
#include <stdio.h>
#include <stdlib.h>
void game_debug(const char *c) {
  int a, b, d;
  if (sscanf(c, "warp %d %d %d", &a, &b, &d) == 3) { warpTo(a, b, d); mode = M_FIELD; sActive = 0; }
  else if (sscanf(c, "flag %d", &a) == 1) setFlag(a, 1);
  else if (sscanf(c, "lvl %d", &a) == 1) { for (uint8_t i = 0; i < 4; i++) if (joined(i)) { S.m[i].lvl = a; S.m[i].xp = a > 1 ? xpFor(a - 1) : 0; recalcMax(i); S.m[i].hp = S.m[i].mhp; S.m[i].mp = S.m[i].mmp; } }
  else if (sscanf(c, "gold %d", &a) == 1) S.gold = a;
  else if (sscanf(c, "join %d", &a) == 1) joinMember(a);
  else if (sscanf(c, "item %d %d", &a, &b) == 2) S.bag[a] = b;
  else if (sscanf(c, "equip %d %d %d", &a, &b, &d) == 3) { S.m[a].weapon = b; S.m[a].armor = d; }
  else if (sscanf(c, "battle %d %d", &a, &b) == 2) startBattle(a, b, 0);
  else if (sscanf(c, "noenc %d", &a) == 1) noEnc = a;
  else if (sscanf(c, "seed %d", &a) == 1) rs = a ? a : 1;
  else if (!strcmp(c, "state")) {
    printf("mode=%d map=%d pos=%d,%d dir=%d gold=%d bag=%d,%d,%d,%d,%d flags=%02x%02x%02x%02x\n", mode, S.map, S.x, S.y, S.dir, S.gold,
           S.bag[0], S.bag[1], S.bag[2], S.bag[3], S.bag[4], S.flags[0], S.flags[1], S.flags[2], S.flags[3]);
    for (int i = 0; i < 4; i++) if (joined(i)) { Stats s; stats(i, &s); printf("  m%d lv%d hp%d/%d mp%d/%d xp%d atk%d def%d agi%d mag%d w%d a%d\n", i, S.m[i].lvl, S.m[i].hp, S.m[i].mhp, S.m[i].mp, S.m[i].mmp, S.m[i].xp, s.atk, s.def, s.agi, s.mag, S.m[i].weapon, S.m[i].armor); }
    if (mode == M_BATTLE) printf("  battle e%d cnt%d hp %d %d %d phase %d\n", B.eid, B.cnt, B.hp[0], B.hp[1], B.hp[2], B.phase);
  }
  else if (!strcmp(c, "text")) printf("tb: %s\n", tb);
}

// headless battle simulation for balancing: returns 1 on win. fight-only AI with healer + mage
int sim_battle(uint8_t eid, uint8_t cnt, int verbose) {
  startBattle(eid, cnt, 0);
  int rounds = 0;
  while (1) {
    if (!enemiesAlive()) return 1;
    if (!partyAlive()) return 0;
    if (++rounds > 60) return 0;
    for (uint8_t i = 0; i < 4; i++) {
      if (!alive(i)) continue;
      B.cmd[i] = C_FIGHT;
      if (i == 3) {   // Teo heals the weakest when below 45%
        uint8_t w = 0xFF; uint16_t wp = 45;
        for (uint8_t j = 0; j < 4; j++) if (alive(j)) { uint16_t pc = (uint32_t)S.m[j].hp * 100 / S.m[j].mhp; if (pc < wp) { wp = pc; w = j; } }
        if (w != 0xFF && S.m[3].mp >= 3) { B.cmd[3] = C_SPELL; B.arg[3] = 2; B.tgt[3] = w; }
      }
      if (i == 3 && (B.d.flags & EF_BOSS) && !B.ward && S.m[3].lvl >= 3 && S.m[3].mp >= 4 && B.cmd[3] == C_FIGHT) { B.cmd[3] = C_SPELL; B.arg[3] = 3; }
      if (i == 2 && S.m[2].mp >= 3 && (B.d.flags & EF_BOSS || B.d.hp > 20)) { B.cmd[2] = C_SPELL; B.arg[2] = (B.cnt > 1 && S.m[2].lvl >= 4 && S.m[2].mp >= 6) ? 1 : 0; }
    }
    beginExec();
    while (B.oi < B.nord || B.follow) {
      if (B.follow) { B.follow = 0; B.split = 1; uint16_t h = B.hp[0]; B.hp[0] = (h + 1) / 2; B.hp[1] = h / 2 + 1; B.cnt = 2; continue; }
      if (!enemiesAlive() || !partyAlive()) break;
      uint8_t a = B.order[B.oi++];
      if (a < 4) { if (alive(a)) { actMember(a); if (verbose) printf("  %s\n", tb); } }
      else if (B.hp[a - 4]) { actEnemy(a - 4); if (verbose) printf("  %s\n", tb); }
    }
  }
}
void sim_setup(int lvl, int wren, int w0, int w1, int w2, int w3, int armor) {
  newGame(); sActive = 0; mode = M_FIELD;
  if (wren) joinMember(1);
  for (uint8_t i = 0; i < 4; i++) if (joined(i)) { S.m[i].lvl = lvl; recalcMax(i); S.m[i].hp = S.m[i].mhp; S.m[i].mp = S.m[i].mmp; }
  int ws[4] = { w0, w1, w2, w3 };
  for (uint8_t i = 0; i < 4; i++) { if (ws[i] >= 0) S.m[i].weapon = ws[i]; if (armor >= 0) S.m[i].armor = armor; }
}
void sim_heal() { healAll(); }
int sim_hp_pct() { uint32_t a = 0, b = 0; for (int i = 0; i < 4; i++) if (joined(i)) { a += S.m[i].hp; b += S.m[i].mhp; } return (int)(a * 100 / b); }
int sim_mp(int i) { return S.m[i].mp; }
const char *dbg_path(int tx, int ty) {
  static char out[512]; static int16_t prev[64 * 64]; static uint8_t pd[64 * 64];
  for (int i = 0; i < 64 * 64; i++) prev[i] = -2;
  int q[64 * 64], qh = 0, qt = 0; int st = S.y * 64 + S.x; prev[st] = -1; q[qt++] = st;
  while (qh < qt) {
    int c = q[qh++]; int cx = c & 63, cy = c >> 6;
    if (cx == tx && cy == ty) break;
    for (int d = 0; d < 4; d++) {
      int nx = cx + DX[d], ny = cy + DY[d];
      if (nx < 0 || ny < 0 || nx >= H.w || ny >= H.h) continue;
      int n = ny * 64 + nx; if (prev[n] != -2) continue;
      if (blocked(nx, ny)) continue;
      int8_t e = evAt(nx, ny, (1 << EV_WARP) | (1 << EV_TRIGGER)); if (e >= 0 && !(nx == tx && ny == ty)) continue;
      prev[n] = c; pd[n] = d; q[qt++] = n;
    }
  }
  int c = ty * 64 + tx; if (prev[c] == -2) { out[0] = '!'; out[1] = 0; return out; }
  int len = 0; char tmp[512];
  while (prev[c] != -1) { tmp[len++] = "DULR"[pd[c]]; c = prev[c]; }
  for (int i = 0; i < len; i++) out[i] = tmp[len - 1 - i];
  out[len] = 0; return out;
}
int sim_chain(int tbl, int maxFights) {   // fights survived in a row, no resting
  int n = 0;
  while (n < maxFights) {
    uint8_t t[10]; fx_read(FX_encTables + tbl * ENC_SIZE, t, ENC_SIZE);
    uint8_t k = rnd(t[0]); uint8_t lo = t[2 + k * 3], hi = t[3 + k * 3];
    if (!sim_battle(t[1 + k * 3], lo + rnd(hi - lo + 1), 0)) break;
    n++;
  }
  return n;
}
int dbg_mode() { return mode == M_BATTLE ? 10 + B.phase : mode; }
#endif
