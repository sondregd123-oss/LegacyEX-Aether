# Draws the placeholder textures that are not there yet. Draw over the PNGs; this never replaces one.
import math, os, random, struct, zlib
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'textures')
FOLDERS = {
    'blocks/ground': 'aether_dirt aether_grass_side aether_grass_top holystone mossy_holystone holystone_bricks icestone quicksoil',
    'blocks/ores': 'ambrosium_ore zanite_ore gravitite_ore zanite_block enchanted_gravitite',
    'blocks/trees': 'skyroot_log skyroot_log_top skyroot_leaves skyroot_planks skyroot_sapling golden_oak_log golden_oak_leaves golden_oak_sapling crystal_leaves crystal_fruit_leaves',
    'blocks/plants': 'purple_flower white_flower berry_bush berry_bush_stem',
    'blocks/clouds': 'cold_aercloud blue_aercloud golden_aercloud',
    'blocks/dungeon': 'carved_stone sentry_stone',
    'blocks/utility': 'ambrosium_torch incubator_bottom incubator_side incubator_top',
    'items/materials': 'ambrosium_shard zanite_gemstone golden_amber skyroot_stick',
    'items/food': 'blue_berry',
    'items/moa_eggs': 'blue_moa_egg white_moa_egg black_moa_egg',
    'items/keys': 'bronze_dungeon_key',
    'items/spawn_eggs': 'aerbunny_spawn_egg flying_cow_spawn_egg moa_spawn_egg phyg_spawn_egg sentry_spawn_egg sheepuff_spawn_egg slider_spawn_egg',
    'entity/aerbunny': 'aerbunny',
    'entity/phyg': 'phyg phyg_wings',
    'entity/flying_cow': 'flying_cow flying_cow_saddle flying_cow_wings',
    'entity/moa': 'blue_moa white_moa black_moa moa_saddle black_moa_saddle',
    'entity/sentry': 'sentry sentry_lit',
    'entity/sheepuff': 'sheepuff sheepuff_wool',
    'entity/slider': 'slider_asleep slider_asleep_critical slider_awake slider_awake_critical slider_awake_glow slider_awake_critical_glow',
    'blocks/portal': ' '.join(['aether_portal'] + ['aether_portal_%02d' % i for i in range(1, 16)]),
    'items/tools': ' '.join(m + '_' + k for m in ('skyroot', 'holystone', 'zanite', 'gravitite')
                            for k in ('axe', 'hoe', 'pickaxe', 'shovel', 'sword')),
}
FOLDER = {name: folder for folder, names in FOLDERS.items() for name in names.split()}
N = 16

def save(name, px):
    path = os.path.join(HERE, FOLDER[name], name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path):
        return
    raw = b''.join(b'\0' + b''.join(bytes(p) for p in row) for row in px)
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', len(px[0]), len(px), 8, 6, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))

def noise(name, colours, alpha=255):
    r = random.Random(name)
    return [[r.choice(colours) + (alpha,) for _ in range(N)] for _ in range(N)]

def spots(name, base, colours, count):
    px, r = [row[:] for row in base], random.Random(name)
    for _ in range(count):
        x, y = r.randrange(2, 13), r.randrange(2, 13)
        for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1), (r.choice((-1, 2)), 0)):
            px[y + dy][x + dx] = r.choice(colours) + (255,)
    return px

def sprite(rows, colours):
    return [[colours.get(c, (0, 0, 0, 0)) for c in row.ljust(N)] for row in (rows + [''] * N)[:N]]

DIRT = [(150, 146, 128), (138, 134, 118), (160, 156, 138), (145, 141, 124)]
STONE = [(172, 176, 170), (160, 165, 160), (182, 186, 178), (168, 172, 164)]
GRASS = [(168, 222, 180), (156, 212, 170), (180, 232, 192), (162, 218, 176)]
dirt, stone = noise('dirt', DIRT), noise('stone', STONE)
save('aether_dirt', dirt)
save('aether_grass_top', noise('grass', GRASS))
r = random.Random('side')
side = [row[:] for row in dirt]
for x in range(N):
    for y in range(3 + r.randrange(2)):
        side[y][x] = r.choice(GRASS) + (255,)
save('aether_grass_side', side)
save('holystone', stone)
save('quicksoil', noise('quicksoil', [(240, 232, 150), (232, 222, 136), (248, 242, 168)]))
save('icestone', spots('icestone', stone, [(150, 205, 240), (190, 228, 250)], 9))
save('ambrosium_ore', spots('ambrosium', stone, [(250, 215, 70), (255, 240, 140)], 6))
save('zanite_ore', spots('zanite', stone, [(120, 60, 200), (165, 105, 235)], 6))
save('gravitite_ore', spots('gravitite', stone, [(205, 70, 140), (235, 120, 180)], 6))
save('cold_aercloud', noise('cold', [(250, 252, 255), (238, 243, 250), (244, 248, 253)], 190))
save('blue_aercloud', noise('blue', [(120, 175, 245), (105, 160, 235), (140, 190, 250)], 190))
save('golden_aercloud', noise('golden', [(250, 225, 120), (240, 210, 100), (255, 236, 150)], 190))
for name, shades in (('skyroot_log', [(112, 100, 72), (98, 87, 62), (124, 112, 82)]),
                     ('golden_oak_log', [(150, 120, 60), (134, 105, 50), (205, 165, 70)])):
    r = random.Random(name)
    column = [r.choice(shades) for _ in range(N)]
    save(name, [[(column[x] if r.random() < .8 else r.choice(shades)) + (255,) for x in range(N)] for _ in range(N)])
save('skyroot_log_top', [[((112, 100, 72) if d == 0 else (176, 160, 112) if d % 2 else (156, 140, 96)) + (255,)
                          for d in (min(x, y, 15 - x, 15 - y) for x in range(N))] for y in range(N)])
def leaves(name, shades, extra=None):
    r = random.Random(name)
    px = [[(0, 0, 0, 0) if r.random() < .16 else r.choice(shades) + (255,) for _ in range(N)] for _ in range(N)]
    save(name, spots(name, px, *extra) if extra else px)
leaves('skyroot_leaves', [(150, 200, 90), (130, 182, 76), (168, 214, 108)])
leaves('golden_oak_leaves', [(236, 190, 60), (220, 170, 44), (248, 210, 90)])
CRYSTAL = [(140, 205, 240), (118, 188, 230), (170, 224, 250)]
leaves('crystal_leaves', CRYSTAL)
leaves('crystal_fruit_leaves', CRYSTAL, ([(250, 250, 255), (225, 235, 255)], 3))
G = {'g': (96, 150, 70, 255), 'w': (110, 98, 70, 255)}
FLOWER = ['', '', '', '', '', '     pp pp', '    ppppppp', '     ppypp', '    ppppppp', '     pp pp', '       g', '     g g',
          '     ggg g', '       ggg', '       g', '       g']
save('purple_flower', sprite(FLOWER, dict(G, p=(150, 90, 210, 255), y=(240, 220, 90, 255))))
save('white_flower', sprite(FLOWER, dict(G, p=(245, 245, 250, 255), y=(240, 220, 90, 255))))
SAPLING = ['', '', '      ll', '    llllll', '   lldlllll', '   llllldll', '    ldlllll', '   lllllll', '     llwl', '      ww',
           '       w', '      ww', '       w', '       w', '      www', '']
save('skyroot_sapling', sprite(SAPLING, dict(G, l=(150, 200, 90, 255), d=(120, 170, 70, 255))))
save('golden_oak_sapling', sprite(SAPLING, dict(G, l=(236, 190, 60, 255), d=(210, 160, 44, 255))))
GEM = ['', '', '', '       oo', '      ohlo', '     ohllmo', '    ohllmmo', '    ollmmdo', '    olmmddo', '     ommddo',
       '      omdo', '       oo']
save('zanite_gemstone', sprite(GEM, {'o': (60, 25, 110, 255), 'h': (225, 195, 255, 255), 'l': (175, 120, 240, 255),
                                     'm': (140, 80, 215, 255), 'd': (105, 50, 175, 255)}))
save('ambrosium_shard', sprite(['', '', '', '         oo', '        ohlo', '       ohlo', '      ohlmo', '     ohlmo', '     olmmo',
                                '    olmdo', '    omdo', '     oo'],
                               {'o': (140, 100, 20, 255), 'h': (255, 250, 200, 255), 'l': (255, 232, 110, 255),
                                'm': (248, 208, 60, 255), 'd': (215, 165, 40, 255)}))

WOOD = [(158, 146, 104), (148, 136, 96), (168, 156, 112)]
planks = noise('planks', WOOD)
bricks = noise('bricks', STONE)
for y in range(N):
    for x in range(N):
        if y % 4 == 3:
            planks[y][x] = (112, 102, 70, 255)
        if y % 8 == 7 or (x + y // 8 * 8) % 16 == 15:
            bricks[y][x] = (128, 132, 126, 255)
save('skyroot_planks', planks)
save('holystone_bricks', bricks)
def metal(name, light, mid, dark):
    save(name, [[((light if 0 in (x, y) else dark if 15 in (x, y) else mid if (x + y) % 5 else light) + (255,))
                 for x in range(N)] for y in range(N)])
metal('zanite_block', (190, 135, 245), (150, 90, 220), (95, 45, 165))
metal('enchanted_gravitite', (250, 165, 210), (228, 110, 170), (165, 55, 115))
bush = noise('bush', [(110, 175, 95), (96, 158, 82), (126, 192, 108)])
save('berry_bush', spots('berries', bush, [(70, 90, 210), (100, 125, 235)], 6))
save('berry_bush_stem', sprite(['', '', '', '', '', '    l      l', '    ll   lll', '     ww  wl', '  l   w ww', '  llw wwww  l', '    wwwww ll',
                                '      www ww', '      wwww', '      www', '      ww', '      ww'],
                               {'w': (120, 104, 70, 255), 'l': (110, 175, 95, 255)}))
save('ambrosium_torch', sprite([''] * 6 + ['       aa', '       bb'] + ['       wv'] * 8,
                               {'a': (255, 250, 200, 255), 'b': (250, 215, 80, 255), 'w': (158, 146, 104, 255),
                                'v': (120, 108, 74, 255)}))
STICK = {'w': (158, 146, 104, 255), 'v': (104, 92, 60, 255)}
save('skyroot_stick', sprite(['', '', '            wv', '           wwv', '          wwv', '         wwv', '        wwv', '       wwv',
                              '      wwv', '     wwv', '    wwv', '   wwv', '  wwv', '  vv'], STICK))
save('golden_amber', sprite(['', '', '', '      ooo', '     ohlmo', '    ohllmmo', '    ohlllmo', '    ollllmo', '    ollmmdo',
                             '     ommdo', '      ooo'],
                            {'o': (130, 75, 15, 255), 'h': (255, 240, 170, 255), 'l': (250, 195, 70, 255),
                             'm': (235, 160, 40, 255), 'd': (195, 115, 25, 255)}))
save('blue_berry', sprite(['', '', '', '        gg', '       gg', '     ooooo', '    ohllllo', '    ohllllo', '    olllldo', '    olllddo',
                           '     ooooo'],
                          {'o': (30, 40, 110, 255), 'h': (190, 205, 255, 255), 'l': (85, 110, 225, 255),
                           'd': (60, 78, 180, 255), 'g': (96, 150, 70, 255)}))
TOOLS = {
    'sword': ['', '            ooo', '           ohlo', '          ohlo', '         ohlo', '        ohlo', '       ohlo', '  oo  ohlo',
              '  odoohlo', '   odolo', '    odo', '   wvodo', '  wv  oo', ' wv', ' v'],
    'shovel': ['', '          ooo', '         ohllo', '        ohlllo', '        olllmo', '        wlmmo', '       wvooo', '      wwv',
               '     wwv', '    wwv', '   wwv', '  wwv', '  vv'],
    'pickaxe': ['', '    ooooo', '   ohllllo w', '    oooollowv', '        ollo', '         wllo', '        wwvolo', '       wwv olo',
                '      wwv  olo', '     wwv   olo', '    wwv    omo', '   wwv      o', '  wwv', '  vv'],
    'axe': ['', '        ooo', '       ohllo', '      ohllllo', '      ollllwv', '      ollowwvo', '       oowwvmo', '       wwvoo',
            '      wwv', '     wwv', '    wwv', '   wwv', '  wwv', '  vv'],
    'hoe': ['', '      oooo', '     ohlllo', '      ooollowv', '         olwv', '         wwv', '        wwv', '       wwv',
            '      wwv', '     wwv', '    wwv', '   wwv', '  wwv', '  vv'],
}
for name, o, h, l, m in (('skyroot', (82, 72, 46), (200, 188, 140), (168, 156, 112), (140, 128, 90)),
                         ('holystone', (88, 92, 88), (215, 218, 212), (176, 180, 174), (145, 150, 144)),
                         ('zanite', (60, 25, 110), (225, 195, 255), (165, 105, 235), (120, 60, 200)),
                         ('gravitite', (110, 30, 72), (255, 205, 230), (235, 120, 180), (205, 70, 140))):
    colours = dict(STICK, o=o + (255,), h=h + (255,), l=l + (255,), m=m + (255,), d=m + (255,))
    for tool, rows in TOOLS.items():
        save(name + '_' + tool, sprite(rows, colours))

# The phyg: its picture is laid out as the pig's (64 x 32).
def sheet(name, boxes):
    r, px = random.Random(name), [[(0, 0, 0, 0)] * 64 for _ in range(32)]
    for x0, y0, w, h, shades in boxes:
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                px[y][x] = r.choice(shades) + (255,)
    return px
PINK, HOOF = [(244, 178, 190), (238, 168, 182), (250, 190, 200)], [(150, 110, 100), (140, 100, 92)]
phyg = sheet('phyg', [(8, 0, 16, 8, PINK), (0, 8, 32, 8, PINK), (28, 8, 36, 24, PINK), (0, 16, 16, 8, PINK),
                      (0, 24, 16, 2, HOOF), (16, 16, 10, 4, [(222, 130, 146), (214, 122, 140)])])
for x, c in ((8, (255, 255, 255)), (9, (40, 60, 130)), (14, (40, 60, 130)), (15, (255, 255, 255))):
    phyg[11][x] = c + (255,)
phyg[18][18] = phyg[18][21] = (120, 60, 75, 255)
save('phyg', phyg)
FEATHER = [(250, 250, 252), (236, 240, 248), (244, 246, 250)]
wings = sheet('wings', [(0, 0, 40, 24, FEATHER)])
for y in range(8, 24):
    for x in range(40):
        if (y + x // 2) % 4 == 0:
            wings[y][x] = (206, 214, 232, 255)
save('phyg_wings', wings)
save('flying_cow_wings', wings)
save('phyg_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                               '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo', '     oppwpo',
                               '      oooo'],
                              {'o': (150, 80, 100, 255), 'p': (244, 178, 190, 255), 'w': (250, 250, 252, 255)}))

COW = [(226, 226, 232), (214, 214, 222), (236, 236, 240), (176, 180, 194)]
cow = sheet('flying_cow', [(6, 0, 16, 6, COW), (0, 6, 28, 8, COW), (22, 0, 4, 4, [(236, 214, 130), (224, 200, 112)]),
                           (28, 4, 24, 10, COW), (18, 14, 44, 18, COW), (52, 0, 10, 7, PINK),
                           (4, 16, 8, 4, COW), (0, 20, 16, 12, COW), (0, 30, 16, 2, HOOF), (7, 11, 6, 3, PINK)])
for x, c in ((6, (255, 255, 255)), (7, (40, 60, 130)), (12, (40, 60, 130)), (13, (255, 255, 255))):
    cow[9][x] = c + (255,)
cow[12][8] = cow[12][11] = (120, 60, 75, 255)
save('flying_cow', cow)
LEATHER = [(150, 86, 44), (142, 80, 40), (158, 92, 48)]
save('flying_cow_saddle', sheet('saddle', [(51, 16, 10, 11, LEATHER), (52, 17, 8, 2, [(112, 62, 30)]),
                                           (40, 20, 10, 2, LEATHER), (18, 20, 10, 2, LEATHER)]))
save('flying_cow_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                                     '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo',
                                     '     oppwpo', '      oooo'],
                                    {'o': (90, 94, 110, 255), 'p': (214, 214, 222, 255), 'w': (236, 214, 130, 255)}))

SKIN, WOOL = [(196, 206, 226), (186, 196, 218), (204, 214, 232)], [(255, 255, 255), (240, 242, 246), (248, 248, 252)]
puff = sheet('sheepuff', [(8, 0, 12, 8, SKIN), (0, 8, 28, 6, SKIN), (28, 8, 28, 22, SKIN), (4, 16, 8, 4, SKIN),
                          (0, 20, 16, 12, SKIN), (0, 30, 16, 2, HOOF)])
for x, c in ((8, (255, 255, 255)), (9, (40, 60, 130)), (12, (40, 60, 130)), (13, (255, 255, 255))):
    puff[10][x] = c + (255,)
puff[12][10] = puff[12][11] = (232, 150, 170, 255)
save('sheepuff', puff)
save('sheepuff_wool', sheet('wool', [(6, 0, 12, 6, WOOL), (0, 6, 24, 6, WOOL), (28, 8, 28, 22, WOOL), (4, 16, 8, 4, WOOL),
                                     (0, 20, 16, 6, WOOL)]))
save('sheepuff_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                                   '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo',
                                   '     oppwpo', '      oooo'],
                                  {'o': (110, 130, 170, 255), 'p': (248, 250, 255, 255), 'w': (150, 200, 240, 255)}))

FUR, INNER = [(236, 228, 214), (226, 217, 202), (244, 237, 225)], [(236, 178, 182), (228, 168, 174)]
bunny = sheet('aerbunny', [(6, 0, 8, 6, FUR), (0, 6, 20, 4, FUR), (14, 0, 6, 6, FUR), (20, 0, 8, 5, FUR), (29, 0, 28, 14, WOOL),
                           (0, 10, 24, 14, FUR), (0, 24, 16, 7, WOOL), (24, 16, 8, 4, FUR), (16, 24, 12, 6, FUR), (16, 2, 1, 4, INNER)])
bunny[7][6] = bunny[7][9] = (70, 40, 60, 255)
bunny[8][7] = bunny[8][8] = (232, 140, 156, 255)
save('aerbunny', bunny)
save('aerbunny_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                                   '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo',
                                   '     oppwpo', '      oooo'],
                                  {'o': (140, 112, 96, 255), 'p': (240, 232, 218, 255), 'w': (236, 178, 182, 255)}))

# The moa: the beak is the front half of the head and of the jaw below it.
BEAK = [(238, 196, 92), (228, 184, 80), (246, 206, 106)]
for name, shades, dark in (('blue_moa', [(112, 160, 222), (102, 150, 212), (124, 170, 230)], [(78, 118, 180), (70, 108, 168)]),
                           ('white_moa', [(244, 244, 248), (232, 234, 240), (250, 250, 252)], [(206, 210, 222), (196, 202, 214)]),
                           ('black_moa', [(58, 56, 66), (50, 48, 58), (66, 64, 74)], [(34, 32, 42), (28, 26, 36)])):
    moa = sheet(name, [(0, 0, 22, 13, shades), (22, 0, 8, 11, BEAK), (30, 0, 14, 6, dark), (44, 0, 8, 8, shades), (52, 0, 10, 12, dark),
                       (0, 13, 24, 12, shades), (24, 13, 24, 9, shades), (8, 17, 4, 4, BEAK),
                       (4, 21, 12, 4, BEAK), (32, 17, 8, 4, BEAK), (28, 21, 12, 1, BEAK)])
    moa[22][2] = moa[22][17] = (250, 250, 250, 255)
    moa[22][3] = moa[22][16] = (150, 30, 40, 255)
    save(name, moa)
for name, seat, strap in (('moa_saddle', [(150, 92, 50), (138, 84, 44)], [(92, 56, 30)]),
                          ('black_moa_saddle', [(120, 60, 130), (108, 52, 118)], [(70, 34, 80)])):
    save(name, sheet(name, [(16, 7, 6, 4, seat), (0, 9, 16, 1, strap)]))
EGG = ['', '', '      ooo', '     opppo', '    oppsppo', '    oppppso', '   opspppppo', '   oppppsppo', '   opppppppo',
       '   osppspppo', '    opppppo', '     ooooo']
for name, p, s, o in (('blue_moa_egg', (119, 119, 255), (90, 90, 210), (60, 60, 150)),
                      ('white_moa_egg', (250, 250, 250), (206, 206, 214), (140, 140, 150)),
                      ('black_moa_egg', (52, 52, 56), (84, 84, 92), (20, 20, 24))):
    save(name, sprite(EGG, {'p': p + (255,), 's': s + (255,), 'o': o + (255,)}))
STONE = [(156, 158, 150), (146, 148, 140), (166, 168, 160)]
for name in ('incubator_side', 'incubator_top', 'incubator_bottom'):
    px = noise(name, STONE)
    for y in range(N):
        for x in range(N):
            if 0 in (x, y) or 15 in (x, y):
                px[y][x] = (112, 114, 108, 255)
            elif name == 'incubator_top' and 3 <= x <= 12 and 3 <= y <= 12:
                px[y][x] = ((222, 190, 96) if (x * 7 + y * 5) % 4 else (196, 162, 74)) + (255,)
            elif name == 'incubator_side' and 5 <= x <= 10 and 6 <= y <= 11:
                px[y][x] = ((250, 214, 96) if 6 <= x <= 9 and 7 <= y <= 10 else (84, 82, 78)) + (255,)
    save(name, px)
save('moa_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                              '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo',
                              '     oppwpo', '      oooo'],
                             {'o': (58, 92, 150, 255), 'p': (124, 170, 230, 255), 'w': (238, 196, 92, 255)}))

# The portal's swirl: aether_portal is the first of 16 pictures, shown for two ticks each.
for f in range(16):
    px = []
    for y in range(N):
        row = []
        for x in range(N):
            v = 0.0
            for s in (0, 1):
                dx = ((x - s * 8) / 16.0 * 2 + 1) % 2 - 1
                dy = ((y - s * 8) / 16.0 * 2 + 1) % 2 - 1
                d = math.hypot(dx, dy)
                a = math.atan2(dy, dx) + (f / 16.0 * 2 * math.pi - d * 10 + s * 2) * (s * 2 - 1)
                v += (math.sin(a) + 1) / 2 / (d + 1) * 0.5
            v = min(1.0, v + random.Random(y * 16 + x).random() * 0.08)
            row.append((int(70 + v * v * 170), int(130 + v * 110), int(205 + v * 50), int(150 + v * 90)))
        px.append(row)
    save('aether_portal' + ('_%02d' % f if f else ''), px)

CARVED = [(112, 116, 124), (104, 108, 116), (120, 124, 132)]
carved = noise('carved', CARVED)
for i in range(N): # a frame, and a square cut into the middle
    for x, y, c in ((i, 0, 136), (0, i, 136), (i, 15, 78), (15, i, 78)):
        carved[y][x] = (c, c + 4, c + 12, 255)
    if 4 <= i <= 11:
        for x, y, c in ((i, 4, 78), (4, i, 78), (i, 11, 136), (11, i, 136)):
            carved[y][x] = (c, c + 4, c + 12, 255)
save('carved_stone', carved)
lit = [row[:] for row in carved]
for y in range(6, 10):
    for x in range(6, 10):
        lit[y][x] = (150, 225, 255, 255) if 6 < x < 9 and 6 < y < 9 else (70, 150, 215, 255)
save('sentry_stone', lit)
save('mossy_holystone', spots('moss', stone, [(110, 160, 110), (128, 178, 122)], 9))
def sentry(name, eye):
    px = sheet(name, [(8, 0, 16, 8, CARVED), (0, 8, 32, 8, CARVED)])
    for y in range(10, 14):
        for x in range(10, 14):
            px[y][x] = eye + (255,)
    save(name, px)
sentry('sentry', (50, 54, 62))
sentry('sentry_lit', (120, 215, 255))
save('sentry_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     owpppo', '    oppppwpo', '    oppppppo',
                                 '   oppwppppwo', '   oppppppppo', '   opppwppppo', '   owppppppwo', '    oppppppo',
                                 '     oppwpo', '      oooo'],
                                {'o': (52, 56, 66, 255), 'p': (112, 116, 124, 255), 'w': (120, 215, 255, 255)}))

# The slider: a stone cube of two blocks, the same face on every side of it, with an eye that lights up.
def slider(name, eye, cracked, glow=False):
    r, px = random.Random('slider'), [[(0, 0, 0, 0)] * 128 for _ in range(64)]
    for left, top in ((32, 0), (64, 0), (0, 32), (32, 32), (64, 32), (96, 32)):
        for y in range(32):
            for x in range(32):
                edge, d = min(x, y, 31 - x, 31 - y), abs(x - 15.5) + abs(y - 15.5)
                colour = r.choice(CARVED)
                if edge < 2:
                    colour = (70, 74, 82) if edge else (136, 140, 148)
                elif edge in (6, 7):
                    colour = (84, 88, 96)
                shown = d < 7 and eye is not None
                if d < 9:
                    colour = eye if shown else (58, 62, 70)
                if cracked and top == 32 and (x * 3 + y * 5) % 23 < 2 and edge > 1 and d >= 9:
                    colour, shown = eye or (48, 50, 56), eye is not None
                if not glow or shown:
                    px[top + y][left + x] = colour + (255,)
    save(name, px)
slider('slider_asleep', None, False)
slider('slider_asleep_critical', None, True)
slider('slider_awake', (120, 190, 235), False)
slider('slider_awake_critical', (235, 90, 70), True)
slider('slider_awake_glow', (60, 95, 118), False, True)
slider('slider_awake_critical_glow', (118, 45, 35), True, True)
save('bronze_dungeon_key', sprite(['', '', '   ooo', '  obbbo', ' obo obo', ' obo obo', '  obbbbo', '   oooobo', '       obo', '        obo',
                                   '       oobbo', '       obobbo', '        o obo', '          oo'],
                                  {'o': (92, 56, 28, 255), 'b': (196, 134, 74, 255)}))
save('slider_spawn_egg', sprite(['', '       oo', '      oppo', '     oppppo', '     opwppo', '    opppppwo', '    oppppppo',
                                 '   opwpppwppo', '   oppppppppo', '   oppppwpppo', '   opwppppppo', '    opppwppo',
                                 '     oppppo', '      oooo'],
                                {'o': (52, 56, 66, 255), 'p': (112, 116, 124, 255), 'w': (235, 90, 70, 255)}))
