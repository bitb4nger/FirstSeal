"""1-bit art for The First Seal: tiles, field sprites, enemy art, title."""
from PIL import Image, ImageDraw, ImageFilter, ImageChops
import math

def grid(s):
    rows = s.split()
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), s
    return [[1 if c in '#1' else 0 for c in r] for r in rows]

def to_cols(px, w=8, h=8):
    """vertical-byte columns, page by page (Arduboy layout)"""
    out = bytearray()
    for page in range(h // 8):
        for x in range(w):
            b = 0
            for bit in range(8):
                if px[page*8 + bit][x]:
                    b |= 1 << bit
            out.append(b)
    return out

def img_to_px(im):
    w, h = im.size
    return [[1 if im.getpixel((x, y)) else 0 for x in range(w)] for y in range(h)]

# ---------------------------------------------------------------- tiles
TILE_ART = {}
def T(name, s, solid=False, enc=False, counter=False):
    TILE_ART[name] = dict(px=grid(s), solid=solid, enc=enc, counter=counter)

T('VOID',     "........ ........ ........ ........ ........ ........ ........ ........", solid=True)
T('GRASS',    "........ ........ ........ ........ ...#.... ........ ........ ........", enc=True)
T('GRASS2',   "........ .#...... ........ ........ ........ .....#.. ........ ........", enc=True)
T('TREE',     "..####.. .#....#. #..#...# #....#.# .#....#. ..####.. ...##... ...##...", enc=True)
T('MOUNTAIN', "...#.... ..###... ..#.##.. .#.#.##. .#..#.## #.#..#.# #..#..## ########", solid=True)
T('WATER',    "........ .##..##. #..##..# ........ ........ ..##..## ##..##.. ........", solid=True)
T('FORD',     "........ .##..... .##..##. .....##. .##..... .##..##. .....##. ........", enc=True)
T('ROAD',     "........ ........ ...##... ...##... ........ ........ ...##... ...##...", enc=True)
T('TOWN',     "...##... ..####.. .######. ######## .#....#. .#.##.#. .#.##.#. .######.")
T('CAVE',     "..####.. .######. ###..### ##....## ##....## ##....## ##....## ........")
T('CRYPT',    "#.#..#.# ###..### .######. .#....#. .#.##.#. .#.##.#. .#.##.#. .######.")
T('MARSH',    "........ ..#..#.. ..#.##.. .##..#.. ........ #....#.. #..#.#.. ........", enc=True)
T('ROCK',     "#..#..#. .#..#..# ..#..#.. #..#..#. .#..#..# ..#..#.. #..#..#. .#..#..#", solid=True)
T('CFLOOR',   "........ ........ ........ ........ ........ ........ ........ ........", enc=True)
T('STAIRS_DN',"######## #....... #.###### #.#..... #.#.#### #.#.#... #.#.#.## #.#.#.#.")
T('STAIRS_UP',"#......# ######## #......# #......# ######## #......# #......# ########")
T('CHEST',    "........ .######. #......# ######## #..##..# #..##..# #......# ########", solid=True)
T('CHEST_OPEN',".######. #......# #......# ######## #......# #......# #......# ########", solid=True)
T('BRICK',    "######## #...#... ######## ..#...#. ######## #...#... ######## ..#...#.", solid=True)
T('TFLOOR',   "........ ........ ........ ........ ...#.... ........ ........ ........")
T('PFLOOR',   "#....... ........ ........ ........ ........ ........ ........ ........", enc=True)
T('PILLAR',   ".######. ..####.. ..####.. ..#.##.. ..#.##.. ..#.##.. ..####.. .######.", solid=True)
T('BRAZIER',  "...#.... ..#.#... .#.#.#.. .#...#.. ..###... #######. .#####.. ..###...", solid=True)
T('COUNTER',  "######## #......# ######## .#....#. .#....#. .#....#. .#....#. .######.", solid=True, counter=True)
T('FENCE',    "........ #......# ######## #......# #......# ######## #......# ........", solid=True)
T('FLOWERS',  "........ .#...#.. #.#..... .#...#.. ....#.#. ..#..#.. .#.#.... ..#.....")
T('SIGN',     ".######. #......# #.####.# #......# .######. ...##... ...##... ...##...", solid=True)
T('POOL',     ".#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#.", solid=True)
T('BARREL',   "..####.. .######. ##....## .######. .######. ##....## .######. ..####..", solid=True)
T('GRAVE',    "..####.. .######. .##..##. .#....#. .##..##. .######. .######. ########", solid=True)
T('TREE_S',   "..####.. .#....#. #..#...# #....#.# .#....#. ..####.. ...##... ...##...", solid=True)
T('WATER_S',  "........ .##..##. #..##..# ........ ........ ..##..## ##..##.. ........", solid=True)

def well16():
    im = Image.new('1', (16, 16), 0); d = ImageDraw.Draw(im)
    d.rectangle([1, 0, 14, 2], outline=1)
    d.line([3, 3, 3, 8], fill=1); d.line([12, 3, 12, 8], fill=1)
    d.line([7, 3, 7, 5], fill=1); d.rectangle([6, 5, 8, 7], outline=1)
    d.ellipse([0, 7, 15, 11], fill=0, outline=1)
    d.rectangle([0, 9, 15, 15], fill=0, outline=1)
    d.line([1, 12, 14, 12], fill=1)
    for x in (5, 10): d.line([x, 9, x, 12], fill=1)
    for x in (3, 8, 13): d.line([x, 12, x, 15], fill=1)
    return im

def seal16():
    im = Image.new('1', (16, 16), 0); d = ImageDraw.Draw(im)
    d.rectangle([0, 2, 15, 15], fill=0, outline=1)
    d.arc([0, -4, 15, 8], 180, 360, fill=1)
    d.ellipse([3, 5, 12, 14], outline=1)
    d.line([7, 6, 7, 13], fill=1); d.line([8, 6, 8, 13], fill=1)
    d.line([4, 9, 11, 9], fill=1)
    for p in ((5, 7), (10, 7), (5, 12), (10, 12)): im.putpixel(p, 1)
    return im

def add_quad(prefix, im, **kw):
    px = img_to_px(im)
    for qi, (ox, oy) in enumerate(((0, 0), (8, 0), (0, 8), (8, 8))):
        TILE_ART[f'{prefix}{qi}'] = dict(px=[row[ox:ox+8] for row in px[oy:oy+8]], solid=True, enc=False, counter=False)

add_quad('WELL', well16())
add_quad('SEAL', seal16())

TILE_NAMES = list(TILE_ART.keys())
TILE_ID = {n: i for i, n in enumerate(TILE_NAMES)}

def tile_bytes():
    gfx = bytearray(); attr = bytearray()
    for n in TILE_NAMES:
        t = TILE_ART[n]
        gfx += to_cols(t['px'])
        attr.append((1 if t['solid'] else 0) | (2 if t['enc'] else 0) | (4 if t['counter'] else 0))
    return gfx, attr

# ---------------------------------------------------------------- sprites
SPR = {}
def S(name, s): SPR[name] = grid(s)
S('HERO_D0', "..####.. .######. .#.##.#. .######. ..####.. .######. #.####.# ..#..#..")
S('HERO_D1', "..####.. .######. .#.##.#. .######. ..####.. .######. #.####.# .#....#.")
S('HERO_U0', "..####.. .######. .######. .######. ..####.. .######. #.####.# ..#..#..")
S('HERO_U1', "..####.. .######. .######. .######. ..####.. .######. #.####.# .#....#.")
S('HERO_R0', "..####.. .######. .####.#. .######. ..####.. .######. ..#####. ..#..#..")
S('HERO_R1', "..####.. .######. .####.#. .######. ..####.. .######. ..#####. ...#.#..")
S('ELDER',   "...##... ..####.. ..#..#.. ..####.. .######. .####### .#####.# .#####..")
S('WOMAN',   "..####.. .######. .#.##.#. .######. ..####.. .######. ######## .######.")
S('MAN',     "..####.. ..####.. ...##... .######. #.####.# ..####.. ..#..#.. ..#..#..")
S('KID',     "........ ........ ..####.. ..####.. ...##... ..####.. ..####.. ..#..#..")
S('MERCHANT',".######. ######## ..####.. ...##... .######. ######## .######. .######.")
S('WREN',    "...##... ..####.. .######. .#.##.#. ..####.. .######. .######. ..#..#..")
S('PRIEST',  "...##... ...##... .######. ...##... ..####.. .######. .######. .######.")
S('MAYOR',   "..####.. .######. ..####.. ...##... .######. ######## .######. ..#..#..")
S('OOZE',    "........ ...##... ..####.. .#.##.#. .######. ######## ######## .######.")
S('WARDEN',  "..####.. ..#..#.. ######## #.####.# #.#..#.# #.####.# ..#..#.. .##..##.")
SPR_NAMES = list(SPR.keys())
SPR_ID = {n: i for i, n in enumerate(SPR_NAMES)}

def sprite_bytes():
    out = bytearray()
    for n in SPR_NAMES:
        px = SPR[n]
        mask = [[0]*8 for _ in range(8)]
        for y in range(8):
            for x in range(8):
                if px[y][x]:
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            if 0 <= y+dy < 8 and 0 <= x+dx < 8: mask[y+dy][x+dx] = 1
        out += to_cols(px) + to_cols(mask)
    return out

# ---------------------------------------------------------------- enemies (80x40)
def finish(mask, light=40, dense=3):
    L = mask.convert('L')
    edge = ImageChops.subtract(L, L.filter(ImageFilter.MinFilter(3)))
    out = Image.new('1', mask.size, 0)
    for y in range(mask.size[1]):
        for x in range(mask.size[0]):
            if edge.getpixel((x, y)):
                out.putpixel((x, y), 1)
            elif mask.getpixel((x, y)):
                if x < light and (x + y) % dense == 0: out.putpixel((x, y), 1)
                elif x >= light and (x - y) % 5 == 0 and y % 2 == 0: out.putpixel((x, y), 1)
    return out

def blank():
    m = Image.new('1', (80, 40), 0); return m, ImageDraw.Draw(m)

def e_rat():
    m, d = blank()
    d.ellipse([22, 14, 60, 36], fill=1)
    d.polygon([(22, 22), (8, 28), (12, 32), (26, 32)], fill=1)
    d.ellipse([14, 8, 28, 22], fill=1)
    for x in (30, 40, 50): d.rectangle([x, 33, x+3, 39], fill=1)
    out = finish(m)
    od = ImageDraw.Draw(out)
    od.ellipse([17, 11, 25, 19], fill=0, outline=1)
    od.rectangle([11, 25, 14, 28], fill=0, outline=1); out.putpixel((12, 26), 1)
    od.line([8, 29, 2, 27], fill=1); od.line([8, 30, 2, 32], fill=1); od.line([9, 30, 3, 30], fill=1)
    od.line([60, 28, 68, 24, 74, 26, 76, 32, 72, 36, 68, 34], fill=1)
    for x in (30, 40, 50): od.line([x, 39, x+4, 39], fill=1)
    return out

def e_bat():
    m, d = blank()
    for s in (-1, 1):
        d.polygon([(40, 14), (40 + s*12, 6), (40 + s*26, 2), (40 + s*38, 8), (40 + s*34, 18),
                   (40 + s*28, 14), (40 + s*24, 22), (40 + s*18, 16), (40 + s*12, 24)], fill=1)
    d.ellipse([33, 10, 47, 30], fill=1)
    d.polygon([(34, 12), (33, 4), (38, 10)], fill=1); d.polygon([(46, 12), (47, 4), (42, 10)], fill=1)
    out = finish(m, dense=2)
    od = ImageDraw.Draw(out)
    for s in (-1, 1):
        for k in (12, 24):
            od.line([40 + s*6, 14, 40 + s*k, 4 + k//6], fill=1)
    od.rectangle([35, 14, 45, 20], fill=0)
    od.line([36, 15, 38, 17], fill=1); od.line([44, 15, 42, 17], fill=1)
    od.polygon([(37, 20), (43, 20), (40, 24)], fill=0, outline=1)
    od.line([38, 21, 38, 23], fill=1); od.line([42, 21, 42, 23], fill=1)
    return out

def e_wisp():
    m, d = blank()
    d.ellipse([26, 14, 54, 38], fill=1)
    d.polygon([(28, 22), (34, 10), (38, 14), (40, 0), (44, 12), (48, 6), (52, 22)], fill=1)
    out = finish(m, dense=2)
    od = ImageDraw.Draw(out)
    od.ellipse([32, 20, 48, 34], fill=0, outline=1)
    od.ellipse([35, 24, 38, 27], fill=1); od.ellipse([42, 24, 45, 27], fill=1)
    od.arc([36, 27, 44, 32], 20, 160, fill=1)
    for (x, y) in ((16, 10), (64, 14), (20, 30), (62, 32), (12, 20), (68, 4)):
        od.line([x, y-2, x, y+2], fill=1); od.line([x-2, y, x+2, y], fill=1)
    return out

def e_crawler():
    m, d = blank()
    d.ellipse([28, 3, 52, 23], fill=1); d.ellipse([33, 20, 47, 32], fill=1)
    for s in (-1, 1):
        for k, (a, b) in enumerate(((22, 4), (24, 12), (24, 20), (22, 28))):
            x0 = 40 + s*6; y0 = 22 + k*2; kx = 40 + s*(a + 4); ky = b
            fx = 40 + s*(a + 14 - k*2); fy = 39
            d.line([x0, y0, kx, ky], fill=1, width=2); d.line([kx, ky, fx, fy], fill=1, width=2)
    out = finish(m); od = ImageDraw.Draw(out)
    od.line([40, 0, 40, 3], fill=1)
    for (x0, y0) in ((35, 8), (40, 6), (45, 8)): od.line([x0-2, y0+2, x0, y0, x0+2, y0+2], fill=1)
    for y in range(10, 20, 3): od.line([33, y, 47, y], fill=0)
    od.ellipse([35, 23, 45, 31], fill=0, outline=1)
    for p in ((38, 26), (42, 26), (39, 28), (41, 28)): out.putpixel(p, 1)
    od.line([38, 31, 37, 34], fill=1); od.line([42, 31, 43, 34], fill=1)
    return out

def e_serpent():
    m, d = blank()
    for (y, hw) in ((35, 26), (30, 21), (25, 15)): d.ellipse([40-hw, y-4, 40+hw, y+4], fill=1)
    for t in range(0, 17):
        x = 40 + 9*math.sin(t/20*math.pi*1.3) - t*0.2; y = 24 - t
        d.ellipse([x-4, y-4, x+4, y+4], fill=1)
    d.polygon([(30, 4), (44, 1), (58, 4), (60, 7), (44, 9), (32, 10)], fill=1)
    d.polygon([(34, 10), (46, 11), (60, 15), (46, 16), (36, 14)], fill=1)
    out = finish(m); od = ImageDraw.Draw(out)
    for (y, hw) in ((35, 26), (30, 21), (25, 15)): od.arc([40-hw, y-4, 40+hw, y+4], 0, 180, fill=1)
    od.polygon([(44, 9), (60, 8), (60, 14), (46, 11)], fill=0)
    od.line([44, 9, 60, 7], fill=1); od.line([46, 11, 60, 15], fill=1)
    for fx in (50, 55): od.line([fx, 8, fx, 10], fill=1); od.line([fx+1, 14, fx+1, 12], fill=1)
    od.line([58, 11, 66, 11], fill=1); od.line([66, 11, 69, 9], fill=1); od.line([66, 11, 69, 13], fill=1)
    od.rectangle([39, 3, 42, 6], fill=0, outline=1); out.putpixel((41, 4), 1)
    return out

def e_wight():
    hood = [(40,0),(46,4),(50,10),(51,17),(29,17),(30,10),(34,4)]
    body = [(30,15),(50,15),(55,25),(58,32),(60,39),(55,36),(50,39),(45,35),(40,39),(35,35),(30,39),(25,36),(20,39),(22,32),(25,25)]
    sl = [(31,17),(20,22),(11,27),(9,31),(14,30),(26,26)]; sr = [(80-x,y) for x,y in sl]
    m, md = blank()
    for p in (body, sl, sr, hood): md.polygon(p, fill=1)
    out = Image.new('1', (80, 40), 0); od = ImageDraw.Draw(out)
    for y in range(40):
        for x in range(80):
            if m.getpixel((x, y)):
                if x < 40 and (x + y) % 3 == 0: out.putpixel((x, y), 1)
                elif x >= 40 and (x - y) % 5 == 0: out.putpixel((x, y), 1)
    for p in (body, sl, sr): od.polygon(p, outline=1)
    od.polygon(hood, fill=0, outline=1)
    for y in range(17):
        for x in range(30, 40):
            if (x+y) % 2 == 0 and m.getpixel((x,y)): out.putpixel((x,y),1)
    od.polygon(hood, outline=1)
    od.ellipse([34, 6, 46, 18], fill=0, outline=1); od.rectangle([35, 13, 45, 17], fill=0)
    od.line([(36,11),(38,12)], fill=1); od.line([(44,11),(42,12)], fill=1)
    for fx in (34, 40, 46): od.line([fx, 20, fx + (fx-40)//2, 34], fill=1)
    for side, hx, hy in ((-1, 10, 30), (1, 70, 30)):
        for k in range(3): od.line([hx, hy, hx + side*(k-1)*2 - side, hy + 5 + (k==1)], fill=1)
    return out

def e_wellspawn():
    m, d = blank()
    d.ellipse([12, 8, 68, 52], fill=1)
    for (x, r) in ((16, 4), (64, 4), (30, 3), (52, 3)): d.ellipse([x-r, 36-r, x+r, 36+r], fill=1)
    d.rectangle([0, 38, 79, 39], fill=0)
    out = finish(m, dense=2); od = ImageDraw.Draw(out)
    for ex in (31, 49):
        od.ellipse([ex-6, 14, ex+6, 26], fill=0, outline=1); od.rectangle([ex-1, 19, ex+1, 22], fill=1)
    od.chord([26, 24, 54, 36], 0, 180, fill=0, outline=1)
    for x in range(29, 52, 4): od.polygon([(x, 30), (x+3, 30), (x+1, 33)], fill=1)
    for (x, y, r) in ((20, 22, 2), (60, 26, 2), (40, 12, 1)): od.ellipse([x-r, y-r, x+r, y+r], fill=0, outline=1)
    return out

def e_warden():
    m, d = blank()
    d.rectangle([33, 1, 47, 11], fill=1); d.rectangle([25, 11, 55, 29], fill=1)
    d.rectangle([12, 12, 24, 22], fill=1); d.rectangle([56, 12, 68, 22], fill=1)
    d.rectangle([10, 22, 22, 36], fill=1); d.rectangle([58, 22, 70, 36], fill=1)
    d.rectangle([28, 29, 37, 39], fill=1); d.rectangle([43, 29, 52, 39], fill=1)
    out = finish(m, dense=4); od = ImageDraw.Draw(out)
    od.rectangle([35, 5, 45, 7], fill=0); od.line([36, 6, 38, 6], fill=1); od.line([42, 6, 44, 6], fill=1)
    od.ellipse([33, 13, 47, 27], fill=1); od.ellipse([35, 15, 45, 25], fill=0)
    od.line([40, 16, 40, 24], fill=1); od.line([36, 20, 44, 20], fill=1)
    od.line([28, 26, 31, 22, 30, 18], fill=1); od.line([52, 13, 50, 17, 53, 21], fill=1)
    od.line([14, 30, 18, 33], fill=1); od.line([62, 26, 66, 29], fill=1)
    return out

ENEMY_ART = [e_rat, e_serpent, e_bat, e_crawler, e_wisp, e_wight, e_wellspawn, e_warden]

def enemy_art_bytes():
    out = bytearray(); imgs = []
    for f in ENEMY_ART:
        im = f(); imgs.append(im)
        out += to_cols(img_to_px(im), 80, 40)
    return out, imgs

# ---------------------------------------------------------------- title (128x64)
FONT5x7 = {
'A':"01110 10001 10001 11111 10001 10001 10001",'B':"11110 10001 10001 11110 10001 10001 11110",
'C':"01110 10001 10000 10000 10000 10001 01110",'D':"11100 10010 10001 10001 10001 10010 11100",
'E':"11111 10000 10000 11110 10000 10000 11111",'F':"11111 10000 10000 11110 10000 10000 10000",
'G':"01110 10001 10000 10111 10001 10001 01111",'H':"10001 10001 10001 11111 10001 10001 10001",
'I':"01110 00100 00100 00100 00100 00100 01110",'J':"00111 00010 00010 00010 00010 10010 01100",
'K':"10001 10010 10100 11000 10100 10010 10001",'L':"10000 10000 10000 10000 10000 10000 11111",
'M':"10001 11011 10101 10101 10001 10001 10001",'N':"10001 10001 11001 10101 10011 10001 10001",
'O':"01110 10001 10001 10001 10001 10001 01110",'P':"11110 10001 10001 11110 10000 10000 10000",
'Q':"01110 10001 10001 10001 10101 10010 01101",'R':"11110 10001 10001 11110 10100 10010 10001",
'S':"01111 10000 10000 01110 00001 00001 11110",'T':"11111 00100 00100 00100 00100 00100 00100",
'U':"10001 10001 10001 10001 10001 10001 01110",'V':"10001 10001 10001 10001 10001 01010 00100",
'W':"10001 10001 10001 10101 10101 10101 01010",'X':"10001 10001 01010 00100 01010 10001 10001",
'Y':"10001 10001 10001 01010 00100 00100 00100",'Z':"11111 00001 00010 00100 01000 10000 11111",
'0':"01110 10001 10011 10101 11001 10001 01110",'1':"00100 01100 00100 00100 00100 00100 01110",
'2':"01110 10001 00001 00010 00100 01000 11111",'3':"11111 00010 00100 00010 00001 10001 01110",
'4':"00010 00110 01010 10010 11111 00010 00010",'5':"11111 10000 11110 00001 00001 10001 01110",
'6':"00110 01000 10000 11110 10001 10001 01110",'7':"11111 00001 00010 00100 01000 01000 01000",
'8':"01110 10001 10001 01110 10001 10001 01110",'9':"01110 10001 10001 01111 00001 00010 01100",
' ':"00000 00000 00000 00000 00000 00000 00000",'.':"00000 00000 00000 00000 00000 01100 01100",
',':"00000 00000 00000 00000 01100 00100 01000",'!':"00100 00100 00100 00100 00100 00000 00100",
'?':"01110 10001 00001 00010 00100 00000 00100","'":"01100 00100 01000 00000 00000 00000 00000",
':':"00000 01100 01100 00000 01100 01100 00000",'-':"00000 00000 00000 11111 00000 00000 00000",
'/':"00000 00001 00010 00100 01000 10000 00000",'>':"10000 11000 11100 11110 11100 11000 10000",
'^':"00000 00000 11111 01110 00100 00000 00000",'+':"00000 00100 00100 11111 00100 00100 00000",
'(':"00010 00100 01000 01000 01000 00100 00010",')':"01000 00100 00010 00010 00010 00100 01000",
'"':"01010 01010 00000 00000 00000 00000 00000",'*':"00000 10101 01110 11111 01110 10101 00000",
'<':"00001 00011 00111 01111 00111 00011 00001",'=':"00000 00000 11111 00000 11111 00000 00000",
}

def font_bytes():
    out = bytearray()
    for c in range(32, 96):
        g = FONT5x7.get(chr(c), FONT5x7[' ']).split()
        for x in range(5):
            b = 0
            for y in range(7):
                if g[y][x] == '1': b |= 1 << y
            out.append(b)
    return out

def draw_text(im, x, y, s, scale=1):
    for ch in s:
        g = FONT5x7[ch].split()
        for r in range(7):
            for c in range(5):
                if g[r][c] == '1':
                    for dy in range(scale):
                        for dx in range(scale):
                            im.putpixel((x + c*scale + dx, y + r*scale + dy), 1)
        x += 6*scale

def title_image():
    im = Image.new('1', (128, 64), 0); d = ImageDraw.Draw(im)
    draw_text(im, (128-9*12)//2, 3, "THE FIRST", 2)
    draw_text(im, (128-4*18)//2, 19, "SEAL", 3)
    d.line([8, 44, 119, 44], fill=1)
    for x in (6, 121): d.ellipse([x-2, 42, x+2, 46], outline=1)
    draw_text(im, (128-19*6)//2, 50, "A WELLSPRING LEGEND")
    return im

def title_bytes():
    return to_cols(img_to_px(title_image()), 128, 64)
