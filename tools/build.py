"""Pack content + art into FX data, generate headers, validate maps."""
import os, sys, struct, subprocess, textwrap
from collections import deque
sys.path.insert(0, os.path.dirname(__file__))
import art
from content import *

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
FXDIR = os.path.join(ROOT, 'fxdata')
os.makedirs(FXDIR, exist_ok=True)
TID = art.TILE_ID
SID = art.SPR_ID
MID = {n: i for i, n in enumerate(MAP_ORDER)}

def name_bytes(s, n):
    b = s.encode('ascii')
    assert len(b) <= n, s
    return b + bytes(n - len(b))

# ------------------------------------------------------------------ text
text_blob = bytearray()
text_cache = {}
def wrap_text(s):
    words = s.split(' ')
    lines, cur = [], ''
    for w in words:
        if w == '':
            cur += ' '; continue
        cand = (cur + ' ' + w) if cur and not cur.endswith(' ') else cur + w
        if len(cand) <= 20:
            cur = cand
        else:
            lines.append(cur.rstrip()); cur = w
    if cur: lines.append(cur.rstrip())
    pages = []
    for i in range(0, len(lines), 2):
        pages.append('\n'.join(lines[i:i+2]))
    return '\f'.join(pages)

def add_text(s):
    if s in text_cache: return text_cache[s]
    for ch in s:
        assert 32 <= ord(ch) < 96, f'bad char {ch!r} in {s}'
    off = len(text_blob)
    text_blob.extend(wrap_text(s).encode('ascii') + b'\0')
    text_cache[s] = off
    return off

# ------------------------------------------------------------------ scripts
OP = dict(END=0, SAY=1, IFF=2, IFN=3, SET=4, GIVE=5, JOIN=6, INN=7, SHOP=8, BATTLE=9,
          GOLD=10, WARP=11, HEAL=12, ENDDEMO=13, JMP=14, CLR=15)

def asm(ops):
    out = bytearray()
    for op in ops:
        k = op[0]
        if k == 'say':
            o = add_text(op[1]); out += bytes([OP['SAY'], o & 255, o >> 8])
        elif k == 'if':
            then = asm(op[2]); els = asm(op[3]) if len(op) > 3 and op[3] else bytearray()
            if els:
                then += bytes([OP['JMP'], len(els)])
            out += bytes([OP['IFN'], F[op[1]], len(then)]) + then + els
        elif k == 'set': out += bytes([OP['SET'], F[op[1]]])
        elif k == 'clr': out += bytes([OP['CLR'], F[op[1]]])
        elif k == 'give': out += bytes([OP['GIVE'], ITEM[op[1]], op[2]])
        elif k == 'join': out += bytes([OP['JOIN'], op[1]])
        elif k == 'inn': out += bytes([OP['INN'], op[1]])
        elif k == 'shop': out += bytes([OP['SHOP'], op[1]])
        elif k == 'battle': out += bytes([OP['BATTLE'], EN[op[1]], op[2]])
        elif k == 'gold': out += bytes([OP['GOLD'], op[1] & 255, op[1] >> 8])
        elif k == 'warp': out += bytes([OP['WARP'], MID[op[1]], op[2], op[3]])
        elif k == 'heal': out += bytes([OP['HEAL']])
        elif k == 'end_demo': out += bytes([OP['ENDDEMO']])
        else: raise ValueError(op)
    return out

script_blob = bytearray()
script_off = {}
for name, ops in SCRIPTS.items():
    script_off[name] = len(script_blob)
    script_blob += asm(ops) + bytes([OP['END']])

# ------------------------------------------------------------------ maps
def cond_byte(c):
    if c is None: return 0xFF
    if c[0] == '+': return 0x80 | F[c[1:]]
    return F[c[1:]]

def pack_event(x, y, ev):
    t = ev['type']
    if t == 'npc':
        s = script_off[ev['script']]
        spr = 0xFF if ev['spr'] is None else SID[ev['spr']]
        return bytes([x, y, 0, spr, s & 255, s >> 8, 0, cond_byte(ev.get('cond'))])
    if t == 'warp':
        return bytes([x, y, 1, 0, MID[ev['map']], ev['x'], ev['y'], cond_byte(ev.get('cond'))])
    if t == 'chest':
        it = 0xFF if ev['item'] is None else ITEM[ev['item']]
        return bytes([x, y, 2, 0, it, ev['n'], CHEST_FLAG_BASE + ev['flag'], 0xFF])
    if t == 'trigger':
        s = script_off[ev['script']]
        return bytes([x, y, 3, 0, s & 255, s >> 8, 0, cond_byte(ev.get('cond'))])
    if t == 'tile':
        return bytes([x, y, 4, TID[ev['tile']], 0, 0, 0, cond_byte(ev.get('cond'))])
    raise ValueError(t)

tiles_blob = bytearray(); events_blob = bytearray(); headers = bytearray()
map_grids = {}; map_events = {}
attr = art.tile_bytes()[1]
for mname in MAP_ORDER:
    M = MAPS[mname]
    rows = M['rows']; h = len(rows); w = len(rows[0])
    for i, r in enumerate(rows):
        assert len(r) == w, f'{mname} row {i} len {len(r)} != {w}'
    grid = [[0]*w for _ in range(h)]
    evs = []
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch in M['marks']:
                tname, ev = M['marks'][ch]
                if tname in ('WELL', 'SEAL'):
                    qx = 1 if (x > 0 and r[x-1] == ch) else 0
                    qy = 1 if (y > 0 and rows[y-1][x] == ch) else 0
                    tname = f'{tname}{qy*2+qx}'
                elif tname == 'GRASS' and (x*7 + y*13) % 5 == 0: tname = 'GRASS2'
                grid[y][x] = TID[tname]
                if ev: evs.append((x, y, ev))
            else:
                tname = M['legend'][ch]
                if tname == 'GRASS' and (x*7 + y*13) % 5 == 0: tname = 'GRASS2'
                grid[y][x] = TID[tname]
    for (x, y, ev) in M.get('extra', []): evs.append((x, y, ev))
    assert len(evs) <= 32, mname
    map_grids[mname] = grid; map_events[mname] = evs
    toff = len(tiles_blob); eoff = len(events_blob)
    for r in grid: tiles_blob.extend(r)
    for (x, y, ev) in evs: events_blob += pack_event(x, y, ev)
    ex = M['exit'] or (255, 0, 0)
    exm = MID[ex[0]] if M['exit'] else 255
    enc = M['enc']
    headers += struct.pack('<BBBBBBBBBBBBHH', w, h, TID[M['border']],
                           (1 if M['dark'] else 0) | (2 if M['town'] else 0),
                           enc[0], enc[1], M['split'], len(evs), exm, ex[1], ex[2], 0, toff, eoff)

# ---- validation: BFS from every arrival point; everything interactive reachable
def walkable(mname, x, y):
    g = map_grids[mname]
    if not (0 <= y < len(g) and 0 <= x < len(g[0])): return MAPS[mname]['exit'] is not None
    t = g[y][x]
    for (ex, ey, ev) in map_events[mname]:
        if ex == x and ey == y:
            if ev['type'] == 'tile': return not (attr[TID[ev['tile']]] & 1)
            if ev['type'] == 'npc' and ev.get('cond'): return True
            if ev['type'] in ('npc', 'chest'): return False
    return not (attr[t] & 1)

arrivals = {m: [] for m in MAP_ORDER}
arrivals[START[0]].append(START[1:]); arrivals[RESPAWN[0]].append(RESPAWN[1:])
for m in MAP_ORDER:
    for (x, y, ev) in map_events[m]:
        if ev['type'] == 'warp': arrivals[ev['map']].append((ev['x'], ev['y']))
    if MAPS[m]['exit']:
        e = MAPS[m]['exit']; arrivals[e[0]].append((e[1], e[2]))
for s in SCRIPTS.values():
    def walk(ops):
        for op in ops:
            if op[0] == 'warp': arrivals[op[1]].append((op[2], op[3]))
            if op[0] == 'if': walk(op[2]); walk(op[3] if len(op) > 3 else [])
    walk(s)

problems = []
for m in MAP_ORDER:
    g = map_grids[m]; h = len(g); w = len(g[0])
    seen = set()
    for (ax, ay) in arrivals[m]:
        t = g[ay][ax]
        if attr[t] & 1: problems.append(f'{m}: arrival ({ax},{ay}) on solid {art.TILE_NAMES[t]}')
        q = deque([(ax, ay)]); seen.add((ax, ay))
        while q:
            x, y = q.popleft()
            for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)):
                nx, ny = x+dx, y+dy
                if (nx, ny) in seen or not (0 <= nx < w and 0 <= ny < h): continue
                # ford counts as walkable for reachability
                ok = walkable(m, nx, ny) or any(ev['type'] == 'tile' and (ex, ey) == (nx, ny) for ex, ey, ev in map_events[m])
                if ok: seen.add((nx, ny)); q.append((nx, ny))
    for (x, y, ev) in map_events[m]:
        if ev['type'] in ('warp', 'trigger', 'tile'):
            if (x, y) not in seen: problems.append(f'{m}: {ev["type"]} at ({x},{y}) unreachable')
        else:
            adj = [(x+1,y),(x-1,y),(x,y+1),(x,y-1)]
            # counters: talk across
            adj += [(x, y+2)] if 0 <= y+1 < h and attr[g[y+1][x]] & 4 else []
            if not any(a in seen for a in adj): problems.append(f'{m}: {ev["type"]} at ({x},{y}) not reachable to talk/open')
for p in problems: print('MAP PROBLEM:', p)

# ------------------------------------------------------------------ tables
items_blob = bytearray()
for (n, price, kind, who, p1, p2) in ITEMS:
    items_blob += name_bytes(n, 12) + struct.pack('<HBBBB', price, kind, who, p1, p2)
enemy_blob = bytearray()
for (n, hp, atk, df, agi, xp, gold, steal, artid, flags) in ENEMIES:
    enemy_blob += name_bytes(n, 12) + struct.pack('<HBBBBBBBB', hp, atk, df, agi, xp, gold,
                                                   ITEM[steal] if steal else 255, artid, flags)
enc_blob = bytearray()
for t in ENC_TABLES:
    b = bytearray([len(t)])
    for (e, lo, hi) in t: b += bytes([EN[e], lo, hi])
    b += bytes(10 - len(b)); enc_blob += b
char_blob = bytearray()
for c in CHARS:
    char_blob += name_bytes(c[0], 5) + bytes(c[1:13]) + bytes([ITEM[c[13]], ITEM[c[14]]])
class_blob = b''.join(name_bytes(c, 8) for c in CLASSES)
skill_blob = b''.join(name_bytes(c, 6) for c in SKILLS)
spell_blob = bytearray()
for (n, mp, lv, who, kind, pw) in SPELLS:
    spell_blob += name_bytes(n, 9) + bytes([mp, lv, who, kind, pw])
shop_blob = bytearray()
for s in SHOPS:
    b = bytes(ITEM[i] for i in s); shop_blob += b + bytes([255] * (10 - len(b)))
xp_blob = b''.join(struct.pack('<H', v) for v in XP_TABLE)

tile_gfx, tile_attr = art.tile_bytes()
spr_gfx = art.sprite_bytes()
enemy_art, enemy_imgs = art.enemy_art_bytes()
title = art.title_bytes()

blobs = [
    ('tileGfx', tile_gfx), ('tileAttr', tile_attr), ('spriteGfx', spr_gfx),
    ('enemyArt', enemy_art), ('titleArt', title), ('itemDefs', items_blob),
    ('enemyDefs', enemy_blob), ('encTables', enc_blob), ('charDefs', char_blob),
    ('classNames', class_blob), ('skillNames', skill_blob), ('spellDefs', spell_blob),
    ('shopDefs', shop_blob), ('xpTable', xp_blob), ('mapHeaders', headers),
    ('mapTiles', tiles_blob), ('mapEvents', events_blob), ('scripts', script_blob),
    ('texts', text_blob),
]
lines = ['// generated by tools/build.py']
for name, data in blobs:
    with open(os.path.join(FXDIR, f'{name}.bin'), 'wb') as f: f.write(data)
    lines.append(f'raw_t {name} = "{name}.bin"')
lines += ['', 'savesection', 'uint16_t 0xFFFF']
open(os.path.join(FXDIR, 'fxdata.txt'), 'w').write('\n'.join(lines) + '\n')
r = subprocess.run([sys.executable, os.environ.get('FXDATA_BUILD', os.path.join(os.path.dirname(__file__), 'fxdata-build.py')), os.path.join(FXDIR, 'fxdata.txt')],
                   capture_output=True, text=True)
if r.returncode: print(r.stdout, r.stderr); sys.exit(1)

# ------------------------------------------------------------------ headers
def cname(s): return ''.join(c if c.isalnum() else '_' for c in s.upper())
H = ['#pragma once', '// generated by tools/build.py - do not edit', '#include <stdint.h>', '']
def d(n, v): H.append(f'#define {n} {v}')
for n, i in F.items(): d(f'FLAG_{n}', i)
d('CHEST_FLAG_BASE', CHEST_FLAG_BASE)
for i, it in enumerate(ITEMS): d(f'IT_{cname(it[0])}', i)
d('ITEM_COUNT', len(ITEMS)); d('BAG_SIZE', BAG_SIZE)
d('ITEM_SIZE', 18); d('ENEMY_SIZE', 22); d('CHAR_SIZE', 19); d('SPELL_SIZE', 14); d('ENC_SIZE', 10); d('SHOP_SIZE', 10)
d('ENEMY_COUNT', len(ENEMIES)); d('SPELL_COUNT', len(SPELLS)); d('XP_LEVELS', len(XP_TABLE))
for i, e in enumerate(ENEMIES): d(f'EN_{cname(e[0])}', i)
for n in ('CHEST', 'CHEST_OPEN', 'VOID', 'FORD'): d(f'TILE_{n}', TID[n])
d('TILE_COUNT', len(art.TILE_NAMES))
for n in ('HERO_D0', 'HERO_U0', 'HERO_R0'): d(f'SPR_{n}', SID[n])
for n, i in MID.items(): d(f'MAP_{n}', i)
d('MAP_COUNT', len(MAP_ORDER))
for n, v in OP.items(): d(f'OP_{n}', v)
d('START_MAP', MID[START[0]]); d('START_X', START[1]); d('START_Y', START[2])
d('RESPAWN_MAP', MID[RESPAWN[0]]); d('RESPAWN_X', RESPAWN[1]); d('RESPAWN_Y', RESPAWN[2])
d('SCRIPT_INTRO', script_off['intro'])
open(os.path.join(ROOT, 'data_ids.h'), 'w').write('\n'.join(H) + '\n')

fb = art.font_bytes()
FH = ['#pragma once', '// generated by tools/build.py', '#include "platform.h"',
      'static const uint8_t FONT[] PROGMEM = {']
for i in range(0, len(fb), 20): FH.append('  ' + ','.join(str(b) for b in fb[i:i+20]) + ',')
FH.append('};')
open(os.path.join(ROOT, 'font.h'), 'w').write('\n'.join(FH) + '\n')

total = sum(len(b) for _, b in blobs)
print(f'FX data: {total} bytes; text {len(text_blob)}; scripts {len(script_blob)}; tiles {len(art.TILE_NAMES)}; sprites {len(art.SPR_NAMES)}')
print('problems:', len(problems))

# offsets header usable on both AVR and desktop
import re
src = open(os.path.join(FXDIR, 'fxdata.h')).read()
O = ['#pragma once', '// generated by tools/build.py from fxdata/fxdata.h']
for name, val in re.findall(r'constexpr uint24_t (\w+) = (0x[0-9A-Fa-f]+);', src):
    O.append(f'#define FX_{name} {val}UL')
open(os.path.join(ROOT, 'fx_offsets.h'), 'w').write('\n'.join(O) + '\n')
