// What the Aether puts on its islands: worldgen/placed_feature, worldgen/configured_feature and world/feature of
// The-Aether-Team/The-Aether 1.21.1 (LGPL-3.0). Part of Aether.cpp.

void Put(Level* level, const BlockPos& pos, Block* block)
{
    level->setBlock(pos, block->defaultBlockState(), Block::UPDATE_CLIENTS, false);
}

// ---- trees

bool TreeCanReplace(Level* level, const BlockPos& pos)
{
    Material* material = level->getBlockState(pos)->getMaterial();
    return material == Material::AIR || material == Material::LEAVES || material == Material::REPLACEABLE_PLANT;
}

bool TreeFits(Level* level, const BlockPos& pos, int height, int radius)
{
    if (pos.y < 1 || pos.y + height + 1 > 255)
        return false;
    for (int y = 0; y <= height + 1; ++y)
        for (int x = -(y > 0 ? radius : 0); x <= (y > 0 ? radius : 0); ++x)
            for (int z = -(y > 0 ? radius : 0); z <= (y > 0 ? radius : 0); ++z)
            {
                const BlockPos at = pos.offset(x, y, z);
                Block* block = level->getBlock(at);
                if (!TreeCanReplace(level, at) && block != s_skyrootLog && block != s_goldenLog)
                    return false;
            }
    return true;
}

void PutLog(Level* level, const BlockPos& pos, Block* log)
{
    if (TreeCanReplace(level, pos))
        Put(level, pos, log);
}

void PutLeaves(Level* level, const BlockPos& pos, Block* leaves)
{
    if (TreeCanReplace(level, pos))
        Put(level, pos, leaves);
}

bool PlaceSkyrootTree(Level* level, Random& random, const BlockPos& pos)
{
    const int height = 4 + random.nextInt(3);
    if (!IsSoil(level->getBlock(pos.below())) || !TreeFits(level, pos, height, 1))
        return false;
    for (int i = 0; i < height; ++i)
        PutLog(level, pos.above(i), s_skyrootLog);
    for (int i = 0; i <= 3; ++i)
    {
        const int r = 1 + i / 2;
        for (int x = -r; x <= r; ++x)
            for (int z = -r; z <= r; ++z)
                if (!(abs(x) == r && abs(z) == r && (random.nextInt(2) == 0 || i == 0)))
                    PutLeaves(level, pos.offset(x, height - i, z), s_skyrootLeaves);
    }
    return true;
}

bool PlaceGoldenOak(Level* level, Random& random, const BlockPos& pos)
{
    const int height = 10;
    if (!IsSoil(level->getBlock(pos.below())) || !TreeFits(level, pos, height, 0))
        return false;
    for (int i = 0; i < height; ++i)
    {
        if (i > 4 && random.nextInt(3) > 0 && i < 9)
        {
            BlockPos branch = pos.above(i);
            const int dx = random.nextInt(3) - 1, dz = random.nextInt(3) - 1;
            for (int n = 0; n < random.nextInt(2) + 1; ++n)
            {
                branch = branch.offset(dx, i / 4 - 1, dz);
                PutLog(level, branch, s_goldenLog);
            }
        }
        PutLog(level, pos.above(i), s_goldenLog);
    }
    for (int y = 1; y >= -6; --y)
        for (int x = -4; x <= 4; ++x)
            for (int z = -4; z <= 4; ++z)
                if (x * x + (y + 2) * (y + 2) + z * z <= 12 + random.nextInt(5))
                    PutLeaves(level, pos.offset(x, height + y, z), s_goldenLeaves);
    return true;
}

void CrystalRow(Level* level, Random& random, const BlockPos& centre, int r)
{
    for (int x = -r; x <= r; ++x)
        for (int z = -r; z <= r; ++z)
            if (r == 0 || abs(x) != r || abs(z) != r)
                PutLeaves(level, centre.offset(x, 0, z), random.nextInt(5) < 4 ? s_crystalLeaves : s_fruitLeaves);
}

// A small island of its own, with a crystal tree on it.
bool PlaceCrystalIsland(Level* level, Random& random, const BlockPos& pos)
{
    const int height = 7;
    const BlockPos tree = pos.above();
    if (!TreeFits(level, tree, height, 1))
        return false;
    static const int sides[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    for (int i = 0; i < height; ++i)
        PutLog(level, tree.above(i), s_skyrootLog);
    for (int i = 2; i < 7; i += 3)
        for (int n = 0; n < 4; ++n)
            PutLog(level, tree.offset(sides[n][0], i, sides[n][1]), s_skyrootLog);
    for (int i = 0; i <= 5; ++i)
    {
        const BlockPos row = tree.above(height - i);
        if (i == 2 || i == 4)
            for (int n = 0; n < 4; ++n)
                CrystalRow(level, random, row.offset(sides[n][0], 0, sides[n][1]), 1);
        CrystalRow(level, random, row, i == 0 ? 0 : i == 5 ? 2 : 1);
    }
    for (int i = 0; i < 3; ++i)
        for (int x = -2; x <= 2; ++x)
            for (int z = -2; z <= 2; ++z)
                if (abs(x) + abs(z) <= (i < 2 ? 2 : 1))
                    Put(level, pos.offset(x, -i, z), i == 0 ? s_grass : s_holystone);
    return true;
}

// ---- ores, springs, lakes, quicksoil

// airDiscard: the share of blocks left as they are when they would show
void PlaceVein(Level* level, Random& random, const BlockPos& pos, Block* ore, int size, float airDiscard)
{
    const float angle = random.nextFloat() * 3.1415927f;
    const float reach = size / 8.0f;
    const double x0 = pos.x + sinf(angle) * reach, x1 = pos.x - sinf(angle) * reach;
    const double z0 = pos.z + cosf(angle) * reach, z1 = pos.z - cosf(angle) * reach;
    const double y0 = pos.y + random.nextInt(3) - 2, y1 = pos.y + random.nextInt(3) - 2;
    std::set<int> done;
    for (int n = 0; n < size; ++n)
    {
        const double t = (double)n / size;
        const double x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t, z = z0 + (z1 - z0) * t;
        const double r = ((sin(3.1415927 * t) + 1.0) * random.nextDouble() * size / 16.0 + 1.0) / 2.0;
        for (int bx = (int)floor(x - r); bx <= (int)floor(x + r); ++bx)
            for (int by = (int)floor(y - r); by <= (int)floor(y + r); ++by)
                for (int bz = (int)floor(z - r); bz <= (int)floor(z + r); ++bz)
                {
                    const double dx = bx + 0.5 - x, dy = by + 0.5 - y, dz = bz + 0.5 - z;
                    if (by < 0 || by > 255 || dx * dx + dy * dy + dz * dz >= r * r)
                        continue;
                    if (!done.insert(((bx - pos.x + 32) << 14) | ((bz - pos.z + 32) << 8) | by).second)
                        continue;
                    const BlockPos at(bx, by, bz);
                    if (!IsHolystone(level->getBlock(at)))
                        continue;
                    if (airDiscard > 0.0f && random.nextFloat() < airDiscard)
                    {
                        bool shows = false;
                        for (size_t d = 0; d < Direction::VALUES.size(); ++d)
                            shows = shows || level->isEmptyBlock(at.relative(Direction::VALUES[d]));
                        if (shows)
                            continue;
                    }
                    level->setBlock(at, ore->defaultBlockState(),
                                    Block::UPDATE_INVISIBLE | Block::UPDATE_NO_OBSERVERS | Block::UPDATE_LIGHT_IF_CHANGED
                                        | Block::UPDATE_CHUNK_ONLY,
                                    false);
                }
    }
}

bool SpringRock(Level* level, const BlockPos& pos)
{
    Block* block = level->getBlock(pos);
    return block == s_holystone || block == s_dirt;
}

bool PlaceSpring(Level* level, Random& random, const BlockPos& pos)
{
    if (!SpringRock(level, pos.above()) || !SpringRock(level, pos.below())
        || !(level->isEmptyBlock(pos) || SpringRock(level, pos)))
        return false;
    const BlockPos sides[4] = {pos.offset(1, 0, 0), pos.offset(-1, 0, 0), pos.offset(0, 0, 1), pos.offset(0, 0, -1)};
    int rock = 0, hole = 0;
    for (int i = 0; i < 4; ++i)
    {
        rock += SpringRock(level, sides[i]);
        hole += level->isEmptyBlock(sides[i]);
    }
    if (rock != 3 || hole != 1)
        return false;
    const BlockState* water = Blocks::flowing_water->defaultBlockState();
    level->setBlock(pos, water, Block::UPDATE_CLIENTS, false);
    level->instaTick(pos, water, random);
    return true;
}

// The game's own lake is the same shape; it just does not know the Aether's soil.
bool PlaceLake(Level* level, Random& random, const BlockPos& corner)
{
    static LakeFeature lake(Blocks::water);
    int top = corner.y;
    while (top > 5 && level->isEmptyBlock(BlockPos(corner.x, top, corner.z)))
        --top;
    for (int x = 0; x < 16; ++x) // not into a dungeon
        for (int z = 0; z < 16; ++z)
            for (int y = top - 5; y <= top + 4; ++y)
                if (y >= 0 && IsDungeon(level->getBlock(BlockPos(corner.x + x, y, corner.z + z))))
                    return false;
    if (corner.y <= 4 || !lake.place(level, random, corner.offset(8, 0, 8)))
        return false;
    for (int x = 0; x < 16; ++x)
        for (int z = 0; z < 16; ++z)
            for (int y = corner.y - 1; y <= corner.y + 3; ++y)
            {
                const BlockPos at(corner.x + x, y, corner.z + z);
                if (level->getBlock(at) == s_dirt && level->isEmptyBlock(at.above())
                    && level->getBrightness(LightLayer::SKY, at.above()) > 0)
                    Put(level, at, s_grass);
            }
    return true;
}

void PlaceQuicksoil(Level* level, const BlockPos& corner)
{
    for (int x = corner.x; x < corner.x + 16; ++x)
        for (int z = corner.z; z < corner.z + 16; ++z)
            for (int y = 0; y < 48; ++y)
            {
                const BlockPos at(x, y, z);
                if (!level->isEmptyBlock(at) || level->getBlock(at.above()) != s_grass || !level->isEmptyBlock(at.above(2)))
                    continue;
                for (int dx = -3; dx <= 3; ++dx)
                    for (int dz = -3; dz <= 3; ++dz)
                        if (dx * dx + dz * dz <= 12 && level->isEmptyBlock(at.offset(dx, 0, dz)))
                            Put(level, at.offset(dx, 0, dz), s_quicksoil);
                break;
            }
}

// ---- where things go

BlockPos In(const BlockPos& corner, Random& random, int minY, int maxY)
{
    const int x = random.nextInt(16), z = random.nextInt(16);
    return BlockPos(corner.x + x, minY + random.nextInt(maxY - minY + 1), corner.z + z);
}

bool IsGround(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    return state->getMaterial() != Material::AIR && !state->getMaterial()->isLiquid() && !IsCloud(state->getBlock());
}

// ImprovedLayerPlacementModifier: islands lie above each other, so try the top one, then the next one down...
std::vector<BlockPos> OnEachLayer(Level* level, Random& random, const BlockPos& corner)
{
    std::vector<BlockPos> found;
    for (int layer = 0; random.nextInt(2) == 1; ++layer)
    {
        const int x = corner.x + random.nextInt(16), z = corner.z + random.nextInt(16);
        int skip = layer, y = level->getHeightmapPos(BlockPos(x, 0, z)).y;
        for (; y >= 1; --y)
        {
            const BlockPos at(x, y, z);
            if (!level->isEmptyBlock(at) || !IsGround(level, at.below()) || IsGround(level, at.above())
                || IsGround(level, at.above(2)) || IsGround(level, at.above(3)))
                continue;
            if (skip-- == 0)
                break;
        }
        if (y < 1)
            break;
        found.push_back(BlockPos(x, y, z));
    }
    return found;
}

void PlacePatch(Level* level, Random& random, const BlockPos& corner, Block* plant, int tries)
{
    const std::vector<BlockPos> places = OnEachLayer(level, random, corner);
    for (size_t i = 0; i < places.size(); ++i)
        for (int n = 0; n < tries; ++n)
        {
            const int dx = random.nextInt(8) - random.nextInt(8), dy = random.nextInt(4) - random.nextInt(4);
            const BlockPos at = places[i].offset(dx, dy, random.nextInt(8) - random.nextInt(8));
            if (!level->isEmptyBlock(at) || !IsSoil(level->getBlock(at.below())))
                continue;
            if (plant == Blocks::double_plant)
            {
                if (level->isEmptyBlock(at.above()))
                    Blocks::double_plant->placeAt(level, at, DoublePlantBlock::Variant::GRASS, Block::UPDATE_CLIENTS);
            }
            else if (plant == Blocks::tallgrass)
                level->setBlock(at, plant->defaultBlockState()->setValue(TallGrassBlock::VARIANT,
                                                                         TallGrassBlock::Variant::GRASS),
                                Block::UPDATE_CLIENTS, false);
            else
                Put(level, at, plant);
        }
}

int s_lakes = 0, s_springs = 0; // placed so far; the test reads them

// corner is the middle of a chunk: the chunks around it exist, so there is room for what reaches further.
void Decorate(Level* level, Random& random, const BlockPos& corner, AetherTerrain::Biome biome)
{
    if (random.nextInt(5) == 0)
        PlaceQuicksoil(level, corner);
    if (random.nextInt(15) == 0)
        s_lakes += PlaceLake(level, random, level->getHeightmapPos(In(corner.offset(-8, 0, -8), random, 0, 0)));

    for (int i = 0; i < 20; ++i)
        PlaceVein(level, random, In(corner, random, 0, 128), s_dirt, 33, 0.0f);
    for (int i = 0; i < 10; ++i)
        PlaceVein(level, random, In(corner, random, 0, 128), s_icestone, 32, 0.0f);
    for (int i = 0; i < 20; ++i)
        PlaceVein(level, random, In(corner, random, 0, 128), s_ambrosiumOre, 16, 0.0f);
    for (int i = 0; i < 14; ++i)
        PlaceVein(level, random, In(corner, random, 0, 75), s_zaniteOre, 5, 0.5f);
    for (int i = 0; i < 5; ++i)
        PlaceVein(level, random, In(corner, random, 0, 74), s_gravititeOre, 3, 0.5f);
    for (int i = 0; i < 7; ++i) // most often around y 8, never above 74
        PlaceVein(level, random, In(corner, random, 0, 0).above(random.nextInt(67) + random.nextInt(67) - 58),
                  s_gravititeOre, 4, 0.0f);

    for (int i = 0; i < 30; ++i)
        s_springs += PlaceSpring(level, random, In(corner, random, 8, 128));

    static const int trees[] = {1, 2, 5, 6}; // by biome; all but the meadow get one more now and then
    for (int n = trees[biome] + (biome != AetherTerrain::MEADOW && random.nextInt(10) == 0); n > 0; --n)
    {
        const std::vector<BlockPos> places = OnEachLayer(level, random, corner);
        for (size_t i = 0; i < places.size(); ++i)
            if (random.nextFloat() < 0.01f)
                PlaceGoldenOak(level, random, places[i]);
            else
                PlaceSkyrootTree(level, random, places[i]);
    }
    // shortcut: the Aether halves the grass in a few spots, by a noise of Minecraft's that this game does not have.
    for (int i = 0; i < 10; ++i)
        PlacePatch(level, random, corner, Blocks::tallgrass, 32);
    for (int i = 0; i < 7; ++i)
        if (random.nextInt(32) == 0)
            PlacePatch(level, random, corner, Blocks::double_plant, 96);
    if (random.nextInt(8) == 0)
        PlacePatch(level, random, corner, s_whiteFlower, 64);
    if (random.nextInt(16) == 0)
        PlacePatch(level, random, corner, s_purpleFlower, 64);
    if (random.nextInt(50) == 0)
        PlaceCrystalIsland(level, random, In(corner, random, 32, 96));
    if (random.nextInt(8) == 0)
        PlacePatch(level, random, corner, s_berryBush, 32);
}

// ---- clouds: long, so each chunk works out the clouds of the chunks around it and takes its own part

void PlaceCloud(Random& random, int x, int y, int z, int length, Block* cloud, const bool ground[16][16][128],
                ChunkPrimer* primer, int blockX, int blockZ)
{
    const bool back = random.nextInt(2) == 1;
    x -= random.nextInt(8);
    z += (back ? 8 : 0) - random.nextInt(8);
    for (int n = 0; n < length; ++n)
    {
        x += random.nextInt(2);
        y += random.nextInt(2) == 1 ? random.nextInt(3) - 1 : 0;
        z += back ? -random.nextInt(2) : random.nextInt(2);
        for (int bx = x; bx < x + random.nextInt(2) + 3; ++bx)
            for (int by = y; by < y + 2; ++by)
                for (int bz = z; bz < z + random.nextInt(2) + 3; ++bz)
                {
                    const bool near = bx - x + by - y + bz - z < 4 + random.nextInt(2);
                    const int lx = bx - blockX, lz = bz - blockZ;
                    if (near && lx >= 0 && lx < 16 && lz >= 0 && lz < 16 && by >= 0 && by < 256
                        && (by >= AetherTerrain::HEIGHT || !ground[lx][lz][by]))
                        primer->setState(lx, by, lz, cloud->defaultBlockState());
                }
    }
}

void PlaceClouds(long long seed, int chunkX, int chunkZ, const bool ground[16][16][128], ChunkPrimer* primer)
{
    const struct
    {
        Block* cloud;
        int rarity, length, minY, maxY;
    } kinds[] = {{s_coldCloud, 7, 16, 32, 96}, {s_blueCloud, 24, 8, 32, 96}, {s_goldenCloud, 75, 4, 96, 128}};
    for (int cx = chunkX - 2; cx <= chunkX + 1; ++cx)
        for (int cz = chunkZ - 2; cz <= chunkZ + 1; ++cz)
        {
            Random random(seed ^ (cx * 341873128712LL + cz * 132897987541LL));
            for (int k = 0; k < 3; ++k)
            {
                if (random.nextInt(kinds[k].rarity) != 0)
                    continue;
                const BlockPos at = In(BlockPos(cx * 16, 0, cz * 16), random, kinds[k].minY, kinds[k].maxY);
                PlaceCloud(random, at.x, at.y, at.z, kinds[k].length, kinds[k].cloud, ground, primer, chunkX * 16,
                           chunkZ * 16);
            }
        }
}
