# Draws the placeholder textures that are not there yet. Draw over the PNGs; this never replaces one.
import math, os, random, struct, zlib
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'textures')
N = 16

def save(name, px):
    path = os.path.join(HERE, name + '.png')
    if os.path.exists(path):
        return
    raw = b''.join(b'\0' + b''.join(bytes(px[y][x]) for x in range(N)) for y in range(N))
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', N, N, 8, 6, 0, 0, 0))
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
