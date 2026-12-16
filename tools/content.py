"""Game content for The First Seal vertical slice (2 towns, 2 dungeons)."""

# ------------------------------------------------------------------ flags
FLAGS = ['INTRO', 'ELDER', 'WREN', 'WELLSPAWN', 'KEY', 'WARDEN']
F = {n: i for i, n in enumerate(FLAGS)}
CHEST_FLAG_BASE = 16

# ------------------------------------------------------------------ party
# name, hp, hpG2, mp, mpG2, atk, atkG2, def, defG2, agi, agiG2, mag, magG2, weapon, armor
CHARS = [
    ('KAEL', 30, 14, 0, 0, 9, 5, 6, 4, 5, 2, 0, 0, 'SHORT SWORD', 'CLOTHES'),
    ('WREN', 22, 10, 0, 0, 7, 4, 4, 3, 11, 4, 0, 0, 'KNIFE', 'CLOTHES'),
    ('TOVA', 19, 8, 10, 6, 4, 2, 4, 2, 6, 2, 9, 5, 'WILLOW WAND', 'CLOTHES'),
    ('TEO',  21, 10, 8, 5, 6, 3, 4, 3, 4, 2, 6, 4, 'CUDGEL', 'CLOTHES'),
]
CLASSES = ['FIGHTER', 'THIEF', 'MAGE', 'HEALER']
SKILLS = ['GUARD', 'STEAL', 'SPELL', 'PRAY']
K, W, TV, TE = 1, 2, 4, 8

XP_TABLE = [12, 32, 62, 105, 165, 245, 345, 470, 620, 800, 1010, 1250, 1520, 1830]  # to reach lv2..

# ------------------------------------------------------------------ items
# kinds: 0 heal hp, 1 mp, 2 revive, 3 dmg all, 4 key, 5 weapon, 6 armor
ITEMS = [
    ('HERB', 8, 0, 0, 30, 0),
    ('ETHER', 40, 1, 0, 12, 0),
    ('WAKEROOT', 60, 2, 0, 25, 0),
    ('GRAVE CANDLE', 0, 3, 0, 22, 0),
    ('CRYPT KEY', 0, 4, 0, 0, 0),
    ('SHORT SWORD', 0, 5, K, 3, 0),
    ('BROAD SWORD', 75, 5, K, 7, 0),
    ('STEEL SWORD', 260, 5, K, 13, 0),
    ('KNIFE', 0, 5, W, 2, 0),
    ('KRIS', 160, 5, W, 8, 0),
    ('WILLOW WAND', 0, 5, TV, 1, 2),
    ('OAK STAFF', 60, 5, TV, 3, 5),
    ('RUNE ROD', 220, 5, TV, 5, 9),
    ('CUDGEL', 0, 5, TE, 2, 1),
    ('MACE', 65, 5, TE, 5, 2),
    ('FLAIL', 190, 5, TE, 9, 3),
    ('CLOTHES', 0, 6, K|W|TV|TE, 1, 0),
    ('LEATHER', 50, 6, K|W|TV|TE, 4, 0),
    ('CHAIN MAIL', 230, 6, K|W, 9, 0),
    ('SAGE ROBE', 170, 6, TV|TE, 6, 2),
]
ITEM = {it[0]: i for i, it in enumerate(ITEMS)}
BAG_SIZE = 5   # consumables + key live in the bag (ids 0..4)

SHOPS = [
    ['HERB', 'ETHER', 'BROAD SWORD', 'OAK STAFF', 'MACE', 'LEATHER'],
    ['HERB', 'ETHER', 'WAKEROOT', 'STEEL SWORD', 'KRIS', 'RUNE ROD', 'FLAIL', 'CHAIN MAIL', 'SAGE ROBE'],
]

# ------------------------------------------------------------------ spells
# name, mp, level, char, kind (0 dmg1,1 dmgAll,2 heal1,3 healAll,4 ward), power
SPELLS = [
    ('FLARE', 3, 1, 2, 0, 10),
    ('SPARKS', 6, 4, 2, 1, 7),
    ('MEND', 3, 1, 3, 2, 16),
    ('WARD', 4, 3, 3, 4, 0),
    ('MEND ALL', 9, 6, 3, 3, 12),
]

# ------------------------------------------------------------------ enemies
EF_UNDEAD, EF_BOSS, EF_SPLIT, EF_FLARE, EF_FIRE, EF_CHILL = 1, 2, 4, 8, 16, 32
# name, hp, atk, def, agi, xp, gold, steal, art, flags
ENEMIES = [
    ('ROOT RAT', 11, 8, 3, 5, 3, 3, 'HERB', 0, 0),
    ('MIRE SNAKE', 21, 13, 5, 4, 5, 5, 'HERB', 1, 0),
    ('GLOOM BAT', 17, 15, 4, 10, 7, 4, 'ETHER', 2, 0),
    ('TOMB CRAWLER', 40, 23, 8, 6, 13, 9, 'HERB', 3, 0),
    ('BOG WISP', 34, 30, 13, 8, 13, 10, 'ETHER', 4, EF_FIRE),
    ('BARROW WIGHT', 92, 46, 15, 5, 26, 16, 'GRAVE CANDLE', 5, EF_UNDEAD | EF_CHILL),
    ('WELLSPAWN', 300, 26, 8, 3, 90, 60, 'ETHER', 6, EF_BOSS | EF_SPLIT),
    ('SEAL WARDEN', 460, 36, 16, 4, 220, 150, 'WAKEROOT', 7, EF_BOSS | EF_FLARE),
    ('GRAVE SPIDER', 70, 42, 13, 7, 21, 14, 'HERB', 3, 0),
    ('MARSH LURKER', 48, 31, 10, 5, 14, 11, 'HERB', 1, 0),
]
EN = {e[0]: i for i, e in enumerate(ENEMIES)}

ENC_TABLES = [
    [('ROOT RAT', 1, 2), ('MIRE SNAKE', 1, 1), ('ROOT RAT', 2, 3)],
    [('MARSH LURKER', 1, 2), ('BOG WISP', 1, 2), ('MARSH LURKER', 2, 3)],
    [('GLOOM BAT', 1, 3), ('ROOT RAT', 1, 2), ('TOMB CRAWLER', 1, 1)],
    [('GLOOM BAT', 2, 3), ('TOMB CRAWLER', 1, 2), ('GLOOM BAT', 1, 2)],
    [('GRAVE SPIDER', 1, 2), ('BARROW WIGHT', 1, 1), ('BOG WISP', 1, 2)],
    [('BARROW WIGHT', 1, 2), ('GRAVE SPIDER', 2, 3), ('BARROW WIGHT', 1, 1)],
]

# ------------------------------------------------------------------ scripts
# ops: ('say', text) ('if', flag, then, else) ('set', f) ('give', item, n) ('join', c)
#      ('inn', cost) ('shop', id) ('battle', enemy, n) ('gold', n) ('warp', m, x, y)
#      ('heal',) ('end_demo',) ('clr', f)
SCRIPTS = {}
def sc(name, *ops): SCRIPTS[name] = list(ops)

sc('intro',
   ('say', "FOR SEVEN NIGHTS THE WELL IN BROOKHOLLOW HAS HUMMED."),
   ('say', "THE TWINS TOVA AND TEO HAVE NOT SLEPT. NEITHER HAS THEIR FRIEND KAEL."),
   ('say', "TEO: THE ELDER SENT FOR US. HIS HOUSE IS RIGHT HERE."),
   ('say', "(A: TALK  B: MENU)"),
   ('set', 'INTRO'))
sc('elder',
   ('if', 'WELLSPAWN',
     [('say', "ELDER: THE WELL IS QUIET. YOU DID WELL, CHILDREN."),
      ('say', "ELDER: BUT A THING THAT BIG DOES NOT WAKE ALONE."),
      ('say', "ELDER: MY GRANDMOTHER SPOKE OF A SEAL, EAST, PAST THE RIVER."),
      ('say', "ELDER: THE MAYOR OF FORDMERE KEEPS ITS KEY. GO TO HIM.")],
     [('if', 'ELDER',
        [('say', "ELDER: THE HOLLOW CAVE IS NORTH, UP THE OLD ROAD. REST AT THE INN FIRST.")],
        [('say', "ELDER: YOU HEAR IT TOO. THE WELL SINGS AT NIGHT."),
         ('say', "ELDER: ITS WATER RISES FROM THE HOLLOW CAVE, NORTH OF HERE."),
         ('say', "ELDER: SOMETHING STIRS AT THE SOURCE. GO AND SEE."),
         ('say', "ELDER: KAEL, KEEP THEM SAFE.  KAEL: ALWAYS."),
         ('say', "ELDER: TAKE THESE HERBS. AND THESE COINS, FOR THE SHOP."),
         ('give', 'HERB', 3), ('gold', 40),
         ('say', "GOT 3 HERBS AND 40 GOLD."),
         ('set', 'ELDER')])]))
sc('well_woman',
   ('if', 'WELLSPAWN',
     [('say', "WOMAN: THE WELL IS SILENT NOW. I ALMOST MISS THE SONG.")],
     [('say', "WOMAN: LISTEN... HEAR IT? LIKE A BELL RINGING UNDER WATER.")]))
sc('kid1',
   ('if', 'WELLSPAWN',
     [('say', "KID: YOU BEAT A REAL MONSTER? NO WAY!")],
     [('say', "KID: KAEL SAYS HE'S GONNA BE A KNIGHT SOMEDAY!")]))
sc('river_man',
   ('if', 'WELLSPAWN',
     [('say', "MAN: THE RIVER FELL! THE OLD FORD STONES ARE SHOWING AGAIN.")],
     [('say', "MAN: THE RIVER EAST IS TOO HIGH TO CROSS. IT ROSE WHEN THE WELL STARTED SINGING.")]))
sc('tip_girl',
   ('say', "GIRL: PRESS B FOR THE MENU. SUSPEND THERE SAVES YOUR SPOT, EVEN IN A CAVE."))
sc('sign_brook', ('say', "BROOKHOLLOW.  PLEASE MIND THE WELL."))
sc('shop0', ('shop', 0))
sc('shop1', ('shop', 1))
sc('inn0', ('inn', 6))
sc('inn1', ('inn', 10))
sc('cave_enter',
   ('if', 'ELDER',
     [('warp', 'CAVE_B1', 12, 15)],
     [('say', "KAEL: WE SHOULD HEAR THE ELDER OUT BEFORE WE GO IN THERE.")]))
sc('wren',
   ('say', "???: HEY! WATCH WHERE YOU SWING THAT THING."),
   ('say', "WREN: NAME'S WREN. I CAME FOR WHATEVER IS SINGING DOWN THERE."),
   ('say', "WREN: IT'S BIGGER THAN ME. FINE... FOUR IS SAFER THAN ONE."),
   ('join', 1), ('set', 'WREN'),
   ('say', "WREN JOINED THE PARTY!  SHE CAN STEAL IN BATTLE."))
sc('wellspawn',
   ('say', "THE POOL HEAVES. SOMETHING CLIMBS OUT OF THE SPRING!"),
   ('battle', 'WELLSPAWN', 1),
   ('say', "THE SPRING FALLS STILL. FAR AWAY, THE RIVER SIGHS AND SINKS."),
   ('say', "TEO: THAT THING... IT WAS MADE OF THE WELL WATER."),
   ('say', "TOVA: THEN SOMETHING MADE IT. WE SHOULD TELL THE ELDER."),
   ('set', 'WELLSPAWN'))
sc('pool', ('say', "THE WATER GLOWS FAINTLY. IT IS COLD AS SNOW."))
sc('mayor',
   ('if', 'KEY',
     [('say', "MAYOR: THE CRYPT LIES SOUTHEAST, IN THE MARSH. MIND THE WISPS.")],
     [('say', "MAYOR: BROOKHOLLOW FOLK? THE RIVER LET YOU THROUGH, THEN."),
      ('say', "MAYOR: THE SPRING ROSE UP AS A BEAST? ...THEN THE SEAL IS FAILING."),
      ('say', "MAYOR: TAKE THE CRYPT KEY. THE WARDEN SLEEPS BELOW. WAKE IT GENTLY."),
      ('give', 'CRYPT KEY', 1), ('set', 'KEY'),
      ('say', "GOT THE CRYPT KEY!")]))
sc('priest',
   ('say', "PRIEST: LONG AGO, FOUR HEROES SEALED A HUNGER UNDER THE EARTH."),
   ('say', "PRIEST: THEY BOUND IT WITH A CIRCLE AND A CROSS. THE SAME MARK IS ON THE CRYPT GATE."))
sc('fisher', ('say', "FISHER: WISPS IN THE MARSH AGAIN. THEY BURN WITHOUT ANY HEAT."))
sc('ford_woman', ('say', "WOMAN: THE CRYPT GATE WAS WARM TO THE TOUCH THIS MORNING. STONE ISN'T WARM."))
sc('sign_ford', ('say', "FORDMERE.  FERRY CLOSED UNTIL THE WATER CALMS."))
sc('crypt_enter',
   ('if', 'KEY',
     [('warp', 'CRYPT_1F', 11, 11)],
     [('say', "THE GATE IS LOCKED. A CIRCLE AND A CROSS ARE CARVED INTO IT.")]))
sc('crypt_sign', ('say', "HERE REST THE KEEPERS OF THE SEAL. LET THEM SLEEP."))
sc('warden',
   ('say', "A STONE GIANT STIRS BEFORE THE DOOR."),
   ('say', "WARDEN: ...WHO... COMES... TO THE SEAL..."),
   ('battle', 'SEAL WARDEN', 1),
   ('say', "THE WARDEN CRUMBLES INTO GRAVEL."),
   ('say', "BEHIND IT THE SEAL GLOWS. A CRACK RUNS THROUGH THE CROSS."),
   ('say', "TOVA: IT'S BREAKING... FROM THE INSIDE."),
   ('set', 'WARDEN'),
   ('end_demo',))
sc('seal_door',
   ('if', 'WARDEN',
     [('say', "THE SEAL IS WARM. SOMETHING ON THE OTHER SIDE IS LISTENING.")],
     [('say', "A HUGE DOOR, SEALED WITH A CIRCLE AND A CROSS.")]))

# ------------------------------------------------------------------ maps
# each map: rows, legend (char -> tile), marks (char -> (tile, event)), header
OVER_LEGEND = {'.': 'GRASS', 'T': 'TREE', 'M': 'MOUNTAIN', '~': 'WATER', ':': 'ROAD', '%': 'MARSH'}
TOWN_LEGEND = {'.': 'TFLOOR', 'T': 'TREE_S', '#': 'BRICK', 'c': 'COUNTER', '|': 'FENCE', '*': 'FLOWERS',
               'b': 'BARREL', '~': 'WATER_S', 's': 'SIGN', 'G': 'GRAVE'}
CAVE_LEGEND = {'R': 'ROCK', '.': 'CFLOOR', 'P': 'POOL'}
CRYPT_LEGEND = {'#': 'BRICK', '.': 'PFLOOR', 'I': 'PILLAR', 'B': 'BRAZIER', 'G': 'GRAVE'}

def npc(spr, script, cond=None): return dict(type='npc', spr=spr, script=script, cond=cond)
def warp(m, x, y, cond=None): return dict(type='warp', map=m, x=x, y=y, cond=cond)
def chest(item, n, flag): return dict(type='chest', item=item, n=n, flag=flag)
def trig(script, cond=None): return dict(type='trigger', script=script, cond=cond)
def tile_if(tile, cond): return dict(type='tile', tile=tile, cond=cond)

MAPS = {}
MAP_ORDER = ['OVERWORLD', 'BROOKHOLLOW', 'CAVE_B1', 'CAVE_B2', 'FORDMERE', 'CRYPT_1F', 'CRYPT_B1']

MAPS['OVERWORLD'] = dict(
    rows=[
 "MMMMMMMMMMMMMMMMMMM~~~MMMMMMMMMMMMMMMMMM",
 "MMMMMMMMMMMMMMMMMMM~~~MMMMMMMMMMMMMMMMMM",
 "MMMMMMMMMMMMMMMMMMT~~~TMMMMMMMMMMMMMMMMM",
 "MMMMMMMMMMMMMMMTTTT~~~TTTMMMMMMMMMMMMMMM",
 "MMMMMMMOMMMMMMTTT..~~~..TTTMMMMMMMMMMMMM",
 "MMMMMMT:TMMMMTT....~~~....TTTTMMMMMMMMMM",
 "MMMMMTT:TTMMTT.....~~~.....TTTTTMMMMMMMM",
 "MMMMTT.:.TTTT......~~~......TTTTTTMMMMMM",
 "MMMTT..:.....TT....~~~.......TTTTTTMMMMM",
 "MMTT...:....TTTT...~~~.........TTTTTMMMM",
 "MMT....:.....TT....~~~..........TTTTTMMM",
 "MT.....:...........~~~...........TTTTMMM",
 "MT..TT.:...........~~~............TTTMMM",
 "MT.TTTTB:::::::::::fff:::::F......TTTTMM",
 "MT..TT.............~~~.....:......TTTTMM",
 "MTT................~~~.....:.......TTTMM",
 "MTT................~~~.....:........TTMM",
 "MMT................~~~.....:.........TMM",
 "MMTT...............~~~.....::::.......TM",
 "MMMTT..............~~~........:.......TM",
 "MMMMTT.............~~~.......%:%%.....TM",
 "MMMMMT..............~~~.....%%:%%%%...TM",
 "MMMMMTT.............~~~....%%%C%%%%%..TM",
 "MMMMMMTT.............~~~....%%%%%%%...TM",
 "MMMMMMMTT.............~~~~..........TTMM",
 "~~MMMMMTTT.............~~~~~~~~~~~~~~~~~",
 "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
 "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    ],
    legend=OVER_LEGEND,
    marks={
        'B': ('TOWN', warp('BROOKHOLLOW', 9, 12)),
        'F': ('TOWN', warp('FORDMERE', 10, 12)),
        'O': ('CAVE', trig('cave_enter')),
        'C': ('CRYPT', trig('crypt_enter')),
        'f': ('WATER', tile_if('FORD', '+WELLSPAWN')),
    },
    border='WATER', dark=False, town=False, enc=(0, 1), split=22, exit=None)

MAPS['BROOKHOLLOW'] = dict(
    rows=[
 "TTTTTTTTTTTTTTTTTTTT",
 "T..*....T..T...*...T",
 "T.####.......####..T",
 "T.#.1#.......#2.#..T",
 "T.#cc#...WW..#cc#..T",
 "T.#..#...WW..#..#..T",
 "T.##.#.....3.#.##..T",
 "T......*..........*T",
 "T.*..4..######.....T",
 "T.......#.E..#..b..T",
 "T..|||..#....#.....T",
 "T..|*|..###.##.6...T",
 "T..|||.7s.......8..T",
 "TTTTTTTTT..TTTTTTTTT",
    ],
    legend=TOWN_LEGEND,
    marks={
        '1': ('TFLOOR', npc('MERCHANT', 'shop0')),
        '2': ('TFLOOR', npc('MERCHANT', 'inn0')),
        '3': ('TFLOOR', npc('WOMAN', 'well_woman')),
        '4': ('TFLOOR', npc('KID', 'kid1')),
        'E': ('TFLOOR', npc('ELDER', 'elder')),
        '6': ('TFLOOR', npc('MAN', 'river_man')),
        '7': ('TFLOOR', npc('WOMAN', 'tip_girl')),
        's': ('SIGN', npc(None, 'sign_brook')),
        '8': ('TFLOOR', None),
        'W': ('WELL', None),
    },
    border='TREE_S', dark=False, town=True, enc=(255, 255), split=0, exit=('OVERWORLD', 7, 13))

MAPS['CAVE_B1'] = dict(
    rows=[
 "RRRRRRRRRRRRRRRRRRRRRRRR",
 "RRRRRRRRRRR..1RRRRRRRRRR",
 "RRRRR...RRR...RRRRR..RRR",
 "RRRR.....R.....RRR....RR",
 "RRR...R.......RRR...2.RR",
 "RRR..RRR..RR.RRR.....RRR",
 "RR...RRR..RR...R..RR.RRR",
 "RR..RRRR..RRR.....RRR..R",
 "RR..RR.....RRRRR..RR.w.R",
 "RRR.R..RR...RRR...R...RR",
 "RR....RRR....R...RR...RR",
 "RR..RRRRRR.......RRR.vRR",
 "RRR..RRRRRR..RRRRRRR..RR",
 "RR....RRRRR..RRRR...R.RR",
 "RR.3..RRRR...RR...R...RR",
 "RRR..RRRRRR.....RRRRRRRR",
 "RRRRRRRRRRRR^RRRRRRRRRRR",
 "RRRRRRRRRRRRRRRRRRRRRRRR",
    ],
    legend=CAVE_LEGEND,
    marks={
        '1': ('CFLOOR', chest('HERB', 2, 0)),
        '2': ('CFLOOR', chest('ETHER', 1, 1)),
        '3': ('CFLOOR', chest(None, 40, 2)),
        'w': ('CFLOOR', npc('WREN', 'wren', '-WREN')),
        'v': ('STAIRS_DN', warp('CAVE_B2', 14, 11)),
        '^': ('STAIRS_UP', warp('OVERWORLD', 7, 4)),
    },
    border='ROCK', dark=True, town=False, enc=(2, 2), split=0, exit=None)

MAPS['CAVE_B2'] = dict(
    rows=[
 "RRRRRRRRRRRRRRRRRRRR",
 "RRRRRRRPPPPPPRRRRRRR",
 "RRRRRRPPPPPPPPRRRRRR",
 "RRRRRR.PPpPPP.RRRRRR",
 "RRRRRR........RRRRRR",
 "RRRRRRR......RRRR1RR",
 "RRRRRRRR....RRRR..RR",
 "RRRRRRRRRRWRRRR...RR",
 "RRR..RRRR..RRR...RRR",
 "RR.2..RR....R...RRRR",
 "RR.............RRRRR",
 "RRRR....RRRRR..^..RR",
 "RRRRRRRRRRRRRRRRRRRR",
 "RRRRRRRRRRRRRRRRRRRR",
    ],
    legend=CAVE_LEGEND,
    marks={
        '1': ('CFLOOR', chest(None, 60, 3)),
        '2': ('CFLOOR', chest('WAKEROOT', 1, 4)),
        'W': ('CFLOOR', npc('OOZE', 'wellspawn', '-WELLSPAWN')),
        'p': ('POOL', npc(None, 'pool')),
        '^': ('STAIRS_UP', warp('CAVE_B1', 21, 10)),
    },
    border='ROCK', dark=True, town=False, enc=(3, 3), split=0, exit=None)

MAPS['FORDMERE'] = dict(
    rows=[
 "TTTTTTTTTTTTTTTTTTTTTT",
 "T~~~~.....####.....*.T",
 "T~~~~.....#.1#.......T",
 "T~~~......#cc#..####.T",
 "T~~~...*..#..#..#2.#.T",
 "T~~.......##.#..#cc#.T",
 "T~~.4...........#..#.T",
 "T~~~............#.##.T",
 "T~~~.######.....5....T",
 "T~~..#.M..#...*..b...T",
 "T~~..#....#..........T",
 "T~~~.###.##...|||..6.T",
 "T~~~~..s......|*|....T",
 "TTTTTTTTTT..TTTTTTTTTT",
    ],
    legend=TOWN_LEGEND,
    marks={
        '1': ('TFLOOR', npc('MERCHANT', 'shop1')),
        '2': ('TFLOOR', npc('MERCHANT', 'inn1')),
        'M': ('TFLOOR', npc('MAYOR', 'mayor')),
        '4': ('TFLOOR', npc('MAN', 'fisher')),
        '5': ('TFLOOR', npc('PRIEST', 'priest')),
        '6': ('TFLOOR', npc('WOMAN', 'ford_woman')),
        's': ('SIGN', npc(None, 'sign_ford')),
    },
    border='TREE_S', dark=False, town=True, enc=(255, 255), split=0, exit=('OVERWORLD', 27, 13))

MAPS['CRYPT_1F'] = dict(
    rows=[
 "######################",
 "#B......#....#......B#",
 "#..I..I.#.GG.#.I..I..#",
 "#.......#....#.......#",
 "#..1....##..##....2..#",
 "#.I..I..........I..I.#",
 "#.......##..##.......#",
 "#.......#....#.......#",
 "##.######.s..######.##",
 "#....#..........#....#",
 "#.v..#..I....I..#..3.#",
 "#....#..........#....#",
 "#B.........^........B#",
 "######################",
    ],
    legend=CRYPT_LEGEND,
    marks={
        '1': ('PFLOOR', chest('ETHER', 1, 5)),
        '2': ('PFLOOR', chest('GRAVE CANDLE', 2, 6)),
        '3': ('PFLOOR', chest('HERB', 3, 7)),
        's': ('GRAVE', npc(None, 'crypt_sign')),
        'v': ('STAIRS_DN', warp('CRYPT_B1', 2, 10)),
        '^': ('STAIRS_UP', warp('OVERWORLD', 30, 22)),
    },
    border='BRICK', dark=False, town=False, enc=(4, 4), split=0, exit=None)

MAPS['CRYPT_B1'] = dict(
    rows=[
 "####################",
 "#B.....##SS##.....B#",
 "#......##SS##......#",
 "#..I..I...W...I..I.#",
 "#..................#",
 "#1.I..I......I..I.2#",
 "#..................#",
 "#.I..I...GG...I..I.#",
 "#..................#",
 "#####.########.#####",
 "#^..............3..#",
 "####################",
    ],
    legend=CRYPT_LEGEND,
    marks={
        '1': ('PFLOOR', chest(None, 120, 8)),
        '2': ('PFLOOR', chest('WAKEROOT', 1, 9)),
        '3': ('PFLOOR', chest('HERB', 3, 10)),
        'W': ('PFLOOR', npc('WARDEN', 'warden', '-WARDEN')),
        'S': ('SEAL', None),
        '^': ('STAIRS_UP', warp('CRYPT_1F', 2, 9)),
    },
    border='BRICK', dark=False, town=False, enc=(5, 5), split=0, exit=None,
    extra=[(9, 2, npc(None, 'seal_door')), (10, 2, npc(None, 'seal_door'))])

START = ('BROOKHOLLOW', 11, 12)       # new game position (outside elder's door)
RESPAWN = ('BROOKHOLLOW', 14, 6)       # default inn spot
