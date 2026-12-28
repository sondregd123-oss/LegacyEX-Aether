// Test build only (EXTRA=-DAETHER_TEST). AETHER_TEST=1: light a portal, travel there, back and there again, leaving
// a gold block and a chest. AETHER_TEST=2 on the same save: they and the player are still there.
BlockPos s_doorA, s_doorB, s_gold;
int s_worldTicks = 0;

void Check(const char* what, bool ok) { Log(std::string("check ") + what + (ok ? ": ok" : ": FAILED")); }
std::string At(const boost::shared_ptr<ServerPlayer>& p)
{
    char text[96];
    snprintf(text, sizeof(text), "world %d at %.1f %.1f %.1f", p->mDimension, p->mX, p->mY, p->mZ);
    return text;
}
int ClientWorld()
{
    MultiPlayerLevel* level = Minecraft::GetInstance()->mLevel;
    return level == 0 ? 99 : IsAether(level) ? HOST_ID : level->mDimension->getType()->getId();
}
bool ClientSees(const BlockPos& pos, Block* block)
{
    MultiPlayerLevel* level = Minecraft::GetInstance()->mLevel;
    return level != 0 && level->getBlock(pos) == block;
}
void Go(const boost::shared_ptr<ServerPlayer>& p, double x, double y, double z, float yaw)
{
    p->mConnection->teleport(x, y, z, yaw, 20.0f, true, true);
}

struct Survey
{
    std::map<Block*, int> count;
    Survey(Level* level, const BlockPos& centre, int r)
    {
        for (int x = -r; x < r; ++x)
            for (int z = -r; z < r; ++z)
                if (level->hasChunkAt(centre.offset(x, 0, z)))
                    for (int y = 0; y < 160; ++y)
                        ++count[level->getBlock(BlockPos(centre.x + x, y, centre.z + z))];
    }
};

void Report(Level* level, const BlockPos& centre)
{
    const struct { const char* name; Block* block; bool must; } kinds[] = {
        {"aether grass", s_grass, true}, {"aether dirt", s_dirt, true}, {"holystone", s_holystone, true},
        {"quicksoil", s_quicksoil, true}, {"icestone", s_icestone, true}, {"ambrosium ore", s_ambrosiumOre, true},
        {"zanite ore", s_zaniteOre, true}, {"gravitite ore", s_gravititeOre, true}, {"skyroot log", s_skyrootLog, true},
        {"skyroot leaves", s_skyrootLeaves, true}, {"tall grass", Blocks::tallgrass, true},
        {"water", Blocks::water, false}, {"cold aercloud", s_coldCloud, true}, {"blue aercloud", s_blueCloud, false},
        {"golden aercloud", s_goldenCloud, false}, {"golden oak log", s_goldenLog, false},
        {"crystal leaves", s_crystalLeaves, false}, {"white flower", s_whiteFlower, false},
        {"purple flower", s_purpleFlower, false}, {"flowing water", Blocks::flowing_water, false}};
    Survey host(level, centre, 112), seen(Minecraft::GetInstance()->mLevel, centre, 48), near(level, centre, 48);
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
    {
        char text[96];
        snprintf(text, sizeof(text), "%s: %d, near %d, player's game %d", kinds[i].name, host.count[kinds[i].block],
                 near.count[kinds[i].block], seen.count[kinds[i].block]);
        if (kinds[i].must)
            Check(text, host.count[kinds[i].block] > 0);
        else
            Log(text);
    }
    char text[96];
    snprintf(text, sizeof(text), "decorated %d chunks in %d ms, %d lakes, %d springs", s_decorated, s_decorateMs, s_lakes, s_springs);
    Check(text, s_springs > 0);
}

int DropsNear(Level* level, const BlockPos& pos, Item* item)
{
    int n = 0;
    for (size_t i = 0; i < level->mEntities.size(); ++i)
    {
        ItemEntity* drop = dynamic_cast<ItemEntity*>(level->mEntities[i].get());
        if (drop != 0 && fabs(drop->mX - pos.x) < 3 && fabs(drop->mZ - pos.z) < 3 && drop->getItem()->getItem() == item)
            n += drop->getItem()->mCount;
    }
    return n;
}

// Trees, saplings, leaves, drops and tools, high above the portal where nothing else is.
void TestBlocks(Level* level, const BlockPos& at)
{
    Random random(5);
    const BlockPos ground = at.above(60);
    for (int x = -8; x <= 40; ++x)
        for (int z = -8; z <= 8; ++z)
            Put(level, ground.offset(x, -1, z), s_dirt);
    Check("skyroot tree grows", PlaceSkyrootTree(level, random, ground) && level->getBlock(ground) == s_skyrootLog);
    Check("golden oak grows", PlaceGoldenOak(level, random, ground.offset(12, 0, 0))
                                  && level->getBlock(ground.offset(12, 9, 0)) == s_goldenLog);
    const BlockPos island = ground.offset(24, 20, 0);
    Check("crystal island", PlaceCrystalIsland(level, random, island) && level->getBlock(island) != Blocks::air);
    const BlockPos sprout = ground.offset(34, 0, 0);
    Check("sapling stays on aether dirt", s_skyrootSapling->mayPlace(level, sprout));
    Check("oak sapling stays on aether dirt", Blocks::sapling->mayPlace(level, sprout));
    Put(level, sprout, s_skyrootSapling);
    dynamic_cast<BonemealableBlock*>(s_skyrootSapling)->performBonemeal(level, &random, sprout, s_skyrootSapling->defaultBlockState());
    Check("sapling becomes a tree", level->getBlock(sprout) == s_skyrootLog);

    BlockPos leaf = ground;
    for (int y = 0; y < 9 && level->getBlock(leaf) != s_skyrootLeaves; ++y)
        leaf = ground.offset(1, y, 0);
    const BlockState* loose = s_skyrootLeaves->defaultBlockState()->setValue(LeafBlock::CHECK_DECAY, true);
    level->setBlock(leaf, loose, Block::UPDATE_INVISIBLE, false);
    s_skyrootLeaves->tick(level, leaf, loose, &random);
    Check("leaves stay on a tree", level->getBlock(leaf) == s_skyrootLeaves);
    for (int y = 0; y < 8; ++y)
        if (level->getBlock(ground.above(y)) == s_skyrootLog)
            level->removeBlock(ground.above(y));
    Check("a cut log warns the leaves", level->getBlockState(leaf)->getValue(LeafBlock::CHECK_DECAY));
    s_skyrootLeaves->tick(level, leaf, level->getBlockState(leaf), &random);
    Check("leaves go without a log", level->getBlock(leaf) != s_skyrootLeaves);

    const BlockPos drops = ground.offset(6, 1, 6);
    s_ambrosiumOre->spawnResources(level, drops, s_ambrosiumOre->defaultBlockState(), 0);
    s_zaniteOre->spawnResources(level, drops, s_zaniteOre->defaultBlockState(), 0);
    s_grass->spawnResources(level, drops, s_grass->defaultBlockState(), 0);
    s_goldenLog->spawnResources(level, drops, s_goldenLog->defaultBlockState(), 0);
    Check("ores drop their gems", DropsNear(level, drops, s_ambrosiumShard) >= 1 && DropsNear(level, drops, s_zaniteGemstone) >= 1);
    Check("grass drops dirt, golden oak drops skyroot", DropsNear(level, drops, Item::byBlock(s_dirt)) == 1
                                                            && DropsNear(level, drops, Item::byBlock(s_skyrootLog)) == 1);
    const struct { const char* name; Block* block; bool wood, stone, iron; } tools[] = {
        {"holystone", s_holystone, true, true, true}, {"ambrosium ore", s_ambrosiumOre, true, true, true},
        {"zanite ore", s_zaniteOre, false, true, true}, {"icestone", s_icestone, false, true, true},
        {"gravitite ore", s_gravititeOre, false, false, true}};
    for (int i = 0; i < 5; ++i)
    {
        const BlockState* state = tools[i].block->defaultBlockState();
        Check((std::string("pickaxe for ") + tools[i].name).c_str(),
              Items::woodenPickaxe->canDestroySpecial(state) == tools[i].wood
                  && Items::stonePickaxe->canDestroySpecial(state) == tools[i].stone
                  && Items::ironPickaxe->canDestroySpecial(state) == tools[i].iron);
    }
    const BlockPos basin = ground.offset(-40, 0, -8);
    for (int x = 0; x < 16; ++x)
        for (int z = 0; z < 16; ++z)
            for (int y = 1; y <= 8; ++y)
                Put(level, basin.offset(x, -y, z), s_dirt);
    bool lake = false;
    for (int i = 0; i < 20 && !lake; ++i)
        lake = PlaceLake(level, random, basin);
    int water = 0, grass = 0;
    for (int x = 0; x < 16; ++x)
        for (int z = 0; z < 16; ++z)
            for (int y = 1; y <= 8; ++y)
            {
                water += level->getBlock(basin.offset(x, -y, z)) == Blocks::water;
                grass += level->getBlock(basin.offset(x, -y, z)) == s_grass;
            }
    Check(("a lake with " + std::to_string((long long)water) + " water and " + std::to_string((long long)grass) + " new grass").c_str(), lake && water > 10);
    const BlockPos wall = ground.offset(-20, 5, 0);
    for (int x = 0; x < 3; ++x)
        for (int y = 0; y < 3; ++y)
            for (int z = 0; z < 3; ++z)
                Put(level, wall.offset(x, y, z), s_holystone);
    Check("a spring", PlaceSpring(level, random, wall.offset(2, 1, 1)) && !PlaceSpring(level, random, wall.offset(1, 1, 1))
                          && level->getBlockState(wall.offset(2, 1, 1))->getMaterial() == Material::WATER);
}

void PutClouds(Level* level, const BlockPos& at)
{
    for (int x = -3; x <= 3; ++x)
        for (int z = -3; z <= 3; ++z)
        {
            Put(level, at.offset(x, 40, 60 + z), s_coldCloud);
            Put(level, at.offset(x + 12, 40, 60 + z), s_blueCloud);
        }
}

float s_topY = 0.0f;
void TestTick()
{
    if (gMinecraftServer == 0 || gMinecraftServer->getPlayers()->getPlayers()->empty())
        return;
    boost::shared_ptr<ServerPlayer> p = (*gMinecraftServer->getPlayers()->getPlayers())[0];
    Level* level = p->mLevel;
    const char* mode = getenv("AETHER_TEST");
    const int t = ++s_worldTicks;
    if (mode != 0 && mode[0] == '2')
    {
        ServerLevel* aether = gMinecraftServer->getLevel(HOST_ID);
        if (t == 120)
        {
            Log("reloaded: " + At(p));
            Check("player still in the Aether", p->mDimension == HOST_ID && IsAether(level));
            Check("player's game shows the Aether", ClientWorld() == HOST_ID);
            int golds = 0, chests = 0;
            for (int x = (int)p->mX - 24; x < p->mX + 24; ++x)
                for (int z = (int)p->mZ - 24; z < p->mZ + 24; ++z)
                    for (int y = 40; y < 130; ++y)
                    {
                        Block* b = level->getBlock(BlockPos(x, y, z));
                        if (b == Blocks::gold_block)
                        {
                            s_gold = BlockPos(x, y, z);
                            ++golds;
                        }
                        chests += b == Blocks::chest;
                    }
            Check("gold block and chest kept", golds == 1 && chests == 1);
            Check("player's game sees the gold block", ClientSees(s_gold, Blocks::gold_block));
            Check("no gold in the Overworld there",
                  gMinecraftServer->getLevel(0)->getBlock(s_gold) != Blocks::gold_block);
        }
        // the other worlds, through the End's place in the player's game and back
        const struct { int at, go; } trips[] = {{130, 0}, {230, END_ID}, {340, 0}, {440, -1}, {550, 0}, {650, HOST_ID}};
        for (int i = 0; i < 6; ++i)
        {
            if (t == trips[i].at - 5 && (trips[i].go == -1 || p->mDimension == -1))
            {
                // the game's own portal code needs to know which portal the player went into
                const BlockPos at((int)floor(p->mX) + 1, (int)floor(p->mY), (int)floor(p->mZ));
                for (int dx = -1; dx <= 2; ++dx)
                    for (int dy = -1; dy <= 3; ++dy)
                        level->setBlockAndUpdate(at.offset(dx, dy, 0),
                                                 (dx == -1 || dx == 2 || dy == -1 || dy == 3 ? Blocks::obsidian
                                                                                             : Blocks::air)
                                                     ->defaultBlockState());
                Blocks::portal->trySpawnPortal(level, at, true);
                p->handleInsidePortal(at);
            }
            if (trips[i].go == HOST_ID && t == trips[i].at - 3)
                Go(p, s_gold.x + 1, 120, s_gold.z + 4, 180.0f); // go in where the gold block is
            if (t == trips[i].at)
                p->changeDimension(trips[i].go);
            if (i > 2 && t == trips[i].at + 20) // out of the portal, or it takes the player back
                Go(p, p->mX, p->mY + 6, p->mZ + 5, 180.0f);
            if (t == trips[i].at + 95)
            {
                char text[64];
                Log(At(p));
                snprintf(text, sizeof(text), "world %d on both sides", trips[i].go);
                Check(text, p->mDimension == trips[i].go && ClientWorld() == trips[i].go);
                MultiPlayerLevel* seen = Minecraft::GetInstance()->mLevel;
                int same = 0, solid = 0;
                for (int x = -20; x < 20; ++x)
                    for (int z = -20; z < 20; ++z)
                        for (int y = 30; y < 120; y += 3)
                        {
                            const BlockPos at((int)p->mX + x, y, (int)p->mZ + z);
                            same += level->getBlock(at) == seen->getBlock(at);
                            solid += !seen->isEmptyBlock(at);
                        }
                snprintf(text, sizeof(text), "  its blocks (%d of 48000 same, %d solid)", same, solid);
                Check(text, same > 47900 && solid > 100);
            }
        }
        if (t == 750)
            Check("gold block after the End", aether->getBlock(s_gold) == Blocks::gold_block
                                                  && ClientSees(s_gold, Blocks::gold_block));
        if (t == 760)
        {
            p->setGameMode(GameType::SURVIVAL);
            Go(p, s_gold.x + 0.5, 12, s_gold.z + 40.5, 0.0f);
        }
        if (t == 880)
        {
            Log("fell: " + At(p));
            Check("nothing to stand on below the islands", p->mY < 0);
        Check("falling out kills", p->getHealth() <= 0.0f);
            Minecraft::GetInstance()->mPlayer->respawn();
        }
        if (t == 980)
        {
            Log("respawned: " + At(p));
            Check("alive in the Overworld", p->getHealth() > 0.0f && p->mDimension == 0 && ClientWorld() == 0);
        }
        return;
    }
    if (t == 60)
    {
        const int x = (int)p->mX + 4, z = (int)p->mZ;
        const int y = level->getHeightmapPos(BlockPos(x, 0, z)).y + 1;
        for (int dx = -1; dx <= 2; ++dx)
            for (int dy = -1; dy <= 3; ++dy)
            {
                const bool edge = dx == -1 || dx == 2 || dy == -1 || dy == 3;
                level->setBlockAndUpdate(BlockPos(x + dx, y + dy, z),
                                         (edge ? Blocks::glowstone : Blocks::air)->defaultBlockState());
            }
        s_doorA = BlockPos(x, y, z);
        not_null_ptr<ItemInstance> bucket(new ItemInstance(Items::waterBucket));
        static_cast<BucketItem*>(Items::waterBucket)->emptyBucket(p, level, s_doorA.above(), bucket);
        Check("water lights the frame", level->getBlock(s_doorA) == s_portal
                                            && level->getBlock(s_doorA.offset(1, 2, 0)) == s_portal);
        level->setBlockAndUpdate(BlockPos(x, y, z + 6), Blocks::glowstone->defaultBlockState());
        level->setBlockAndUpdate(BlockPos(x, y, z + 7), Blocks::air->defaultBlockState());
        static_cast<BucketItem*>(Items::waterBucket)->emptyBucket(p, level, BlockPos(x, y, z + 7), bucket);
        Check("water without a frame is water", level->getBlock(BlockPos(x, y, z + 7))->defaultBlockState()->getMaterial()
                                                    == Material::WATER);
        Go(p, x + 0.5, y, z + 4.5, 180.0f);
    }
    if (t == 610 || t == 912) // an item goes through on its own
        Block::popResource(level, t == 610 ? s_doorA : s_doorB, not_null_ptr<ItemInstance>(new ItemInstance(Items::diamond)));
    if (t == 660)
        Check("an item goes to the Aether", DropsNear(gMinecraftServer->getLevel(HOST_ID), s_doorB, Items::diamond) == 1
                                                && DropsNear(level, s_doorA, Items::diamond) == 0);
    if (t == 960)
        Check("an item comes back", DropsNear(gMinecraftServer->getLevel(0), s_doorA, Items::diamond) >= 1);
    if (t == 755)
        p->setGameMode(GameType::SURVIVAL);
    if (t == 825)
    {
        Check("in Survival the portal takes a while", p->mDimension == 0);
        Check("the screen wobbles meanwhile", Minecraft::GetInstance()->mPlayer->mPortalEffectIntensity > 0.3f && s_blueSwirl);
    }
    if (t == 865)
        Check("then it takes you", p->mDimension == HOST_ID);
    if (t == 902)
        p->setGameMode(GameType::CREATIVE);
    if (t == 160 || t == 760)
        Go(p, s_doorA.x + 0.5, s_doorA.y, s_doorA.z + 0.5, 180.0f);
    if (t == 300)
    {
        Log("arrived: " + At(p));
        Check("in the Aether", p->mDimension == HOST_ID && IsAether(level));
        Check("player's game shows the Aether", ClientWorld() == HOST_ID);
        Check("stands in a portal", FindPortal(level, (int)floor(p->mX), (int)floor(p->mZ), &s_doorB));
        Check("no bouncing back", s_stays[p->getId()].spent);
        s_gold = s_doorB.offset(4, 0, 0);
        level->setBlockAndUpdate(s_gold, Blocks::gold_block->defaultBlockState());
        level->setBlockAndUpdate(s_doorB.offset(-4, 0, 0), Blocks::chest->defaultBlockState());
        PutClouds(level, s_doorB);
        Put(level, s_doorB.offset(4, 2, 5), s_coldCloud); // the picture is taken from here
        Go(p, s_doorB.x + 4.5, s_doorB.y + 2.5, s_doorB.z + 5.5, 145.0f);
    }
    if (t == 420)
        Check("player's game sees a block placed there", ClientSees(s_gold, Blocks::gold_block));
    if (t == 1000)
        Report(level, s_doorB);
    if (t == 1003)
    {
        Random random(7);
        int tries = 0, lakes = 0;
        for (int i = 0; i < 4000 && tries < 300; ++i)
        {
            const BlockPos pos = level->getHeightmapPos(s_doorB.offset(random.nextInt(200) - 100, 0, random.nextInt(200) - 100));
            if (pos.y < 5 || fabs(pos.x - s_doorB.x) + fabs(pos.z - s_doorB.z) < 40)
                continue;
            ++tries;
            lakes += PlaceLake(level, random, pos);
        }
        char text[64];
        snprintf(text, sizeof(text), "%d of %d lakes fit on the islands", lakes, tries);
        Check(text, lakes > 0);
    }
    if (t == 1005)
        TestBlocks(level, s_doorB);
    if (t == 1010) // fall 30 blocks onto a cold cloud
    {
        p->setGameMode(GameType::SURVIVAL);
        p->setHealth(p->getMaxHealth());
        Go(p, s_doorB.x + 0.5, s_doorB.y + 70, s_doorB.z + 60.5, 0.0f);
    }
    if (t == 1110)
    {
        char health[32];
        snprintf(health, sizeof(health), ", health %.1f", p->getHealth());
        Log("on the cloud: " + At(p) + health);
        Check("a cloud breaks the fall", p->getHealth() >= 19.0f && fabs(p->mY - (s_doorB.y + 40)) < 1.2);
        Go(p, s_doorB.x + 12.5, s_doorB.y + 45, s_doorB.z + 60.5, 0.0f);
    }
    if (t > 1112 && t < 1170 && p->mY > s_topY)
        s_topY = p->mY;
    if (t == 1170)
    {
        Log("highest on the blue cloud: " + At(p));
        Check("a blue cloud throws you up", s_topY > s_doorB.y + 50);
        p->setGameMode(GameType::CREATIVE);
        Go(p, s_gold.x + 0.5, s_gold.y + 1, s_gold.z + 0.5, 180.0f);
    }
    if (t == 460)
        Go(p, s_doorB.x + 0.5, s_doorB.y, s_doorB.z + 0.5, 0.0f);
    if (t == 600)
    {
        Log("back: " + At(p));
        Check("back in the Overworld", p->mDimension == 0 && ClientWorld() == 0);
        Check("at the same portal", fabs(p->mX - s_doorA.x) < 3 && fabs(p->mZ - s_doorA.z) < 3);
        Check("player's game sees the Overworld portal", ClientSees(s_doorA, s_portal));
        Go(p, s_doorA.x + 0.5, s_doorA.y, s_doorA.z + 4.5, 180.0f);
    }
    if (t == 900)
    {
        Log("again: " + At(p));
        Check("in the Aether again", p->mDimension == HOST_ID && ClientWorld() == HOST_ID);
        Check("same Aether portal", fabs(p->mX - s_doorB.x) < 3 && fabs(p->mZ - s_doorB.z) < 3);
        Check("gold block still there", level->getBlock(s_gold) == Blocks::gold_block
                                            && ClientSees(s_gold, Blocks::gold_block));
        Go(p, s_doorB.x + 0.5, s_doorB.y, s_doorB.z + 5.5, 180.0f);
    }
    if (t == 1190)
    {
        gApp.SetXuiServerAction(gProfile->GetPrimaryPad(), eXuiServerAction_AutoSaveGame, 0);
        Log("saving");
    }
}
