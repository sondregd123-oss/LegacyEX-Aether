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
        {"purple flower", s_purpleFlower, false}, {"berry bush", s_berryBush, true}, {"flowing water", Blocks::flowing_water, false}};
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

// how many of an item one mined block drops
int Mine(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at, Block* block, not_null_ptr<ItemInstance> tool, Item* drop)
{
    Level* level = p->mLevel;
    const int before = DropsNear(level, at, drop);
    Put(level, at, block);
    const BlockState* state = level->getBlockState(at);
    level->removeBlock(at);
    block->playerDestroy(level, p, at, state, boost::shared_ptr<BlockEntity>(), tool);
    return DropsNear(level, at, drop) - before;
}

// The things of 0.4: recipes, tools, bushes.
void TestSurvival(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at)
{
    Level* level = p->mLevel;
    Random random(9);
    const BlockPos ground = at.offset(0, 60, 40);
    for (int x = -2; x <= 30; ++x)
        for (int z = -3; z <= 3; ++z)
            Put(level, ground.offset(x, -1, z), s_dirt);

    std::vector<Recipe*>* recipes = Recipes::getInstance()->getRecipes(Recipes::eRecipeCategory_Crafting);
    std::map<Item*, int> made;
    for (size_t i = 0; i < recipes->size(); ++i)
        if ((*recipes)[i]->getResultItem() != 0)
            ++made[(*recipes)[i]->getResultItem()->getItem()];
    bool all = true;
    for (int m = 0; m < MATERIALS; ++m)
        for (int k = 0; k < KINDS; ++k)
            all = all && s_tools[m][k] != 0 && made[s_tools[m][k]] == 1;
    Check("a recipe for each of the 20 tools", all);
    Check("recipes for planks, sticks, torches, bricks, zanite",
          made[Item::byBlock(s_planks)] == 2 && made[s_skyrootStick] == 1 && made[Item::byBlock(s_torch)] == 1
              && made[Item::byBlock(s_bricks)] == 1 && made[Item::byBlock(s_zaniteBlock)] == 1 && made[s_zaniteGemstone] == 1);
    Check("second recipes for table, chest, furnace",
          made[Item::byBlock(Blocks::crafting_table)] >= 2 && made[Item::byBlock(Blocks::chest)] >= 2
              && made[Item::byBlock(Blocks::furnace)] >= 2);
    ItemInstance* baked = FurnaceRecipes::getInstance()->getResult(not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(s_gravititeOre))));
    Check("a furnace enchants gravitite", baked != 0 && baked->getItem() == Item::byBlock(s_enchantedGravitite));

    Item* pick = s_tools[ZANITE][PICKAXE];
    not_null_ptr<ItemInstance> zanite(new ItemInstance(pick)), worn(new ItemInstance(pick));
    worn->setAuxValue(worn->getMaxDamage() - 1);
    const float fresh = pick->getDestroySpeed(zanite, s_holystone->defaultBlockState());
    const float old = pick->getDestroySpeed(worn, s_holystone->defaultBlockState());
    char text[96];
    snprintf(text, sizeof(text), "zanite is faster when worn: %.2f to %.2f", fresh, old);
    Check(text, fresh > 2.9f && fresh < 3.1f && old > 14.0f && old < 15.1f);
    const struct { int material; bool zaniteOre, gravitite; } levels[] = {{SKYROOT, false, false}, {HOLYSTONE, true, false},
                                                                          {ZANITE, true, true}, {GRAVITITE, true, true}};
    for (int i = 0; i < 4; ++i)
        Check((std::string(TOOL_IDS[i]) + " pickaxe mines what it should").c_str(),
              s_tools[i][PICKAXE]->canDestroySpecial(s_holystone->defaultBlockState())
                  && s_tools[i][PICKAXE]->canDestroySpecial(s_zaniteOre->defaultBlockState()) == levels[i].zaniteOre
                  && s_tools[i][PICKAXE]->canDestroySpecial(s_gravititeOre->defaultBlockState()) == levels[i].gravitite);
    Check("shovels dig aether dirt fast", Items::ironShovel->getDestroySpeed(not_null_ptr<ItemInstance>(new ItemInstance(Items::ironShovel)), s_dirt->defaultBlockState()) > 5.0f
              && s_tools[SKYROOT][SHOVEL]->getDestroySpeed(not_null_ptr<ItemInstance>(new ItemInstance(s_tools[SKYROOT][SHOVEL])), s_quicksoil->defaultBlockState()) == 2.0f);
    Check("zanite repairs zanite tools", pick->isValidRepairItem(zanite, not_null_ptr<ItemInstance>(new ItemInstance(s_zaniteGemstone)))
              && !pick->isValidRepairItem(zanite, not_null_ptr<ItemInstance>(new ItemInstance(Items::diamond))));

    not_null_ptr<ItemInstance> skyroot(new ItemInstance(s_tools[SKYROOT][PICKAXE])), axe(new ItemInstance(s_tools[ZANITE][AXE]));
    const int single = Mine(p, ground.offset(2, 0, 0), s_ambrosiumOre, zanite, s_ambrosiumShard);
    const int twice = Mine(p, ground.offset(2, 0, 0), s_ambrosiumOre, skyroot, s_ambrosiumShard);
    snprintf(text, sizeof(text), "skyroot doubles ambrosium: %d, %d", single, twice);
    Check(text, single == 1 && twice == 2);
    const int amber = Mine(p, ground.offset(9, 0, 0), s_goldenLog, axe, s_goldenAmber);
    Check("a zanite axe gets golden amber", amber >= 1 && amber <= 2);
    Check("a skyroot pickaxe does not", Mine(p, ground.offset(9, 0, 0), s_goldenLog, skyroot, s_goldenAmber) == 0);
    int shards = 0;
    not_null_ptr<ItemInstance> holy(new ItemInstance(s_tools[HOLYSTONE][PICKAXE]));
    for (int i = 0; i < 600; ++i)
    {
        holy->setAuxValue(0);
        const int before = DropsNear(level, ground.offset(16, 0, 0), s_ambrosiumShard);
        Put(level, ground.offset(16, 0, 0), s_holystone);
        s_tools[HOLYSTONE][PICKAXE]->mineBlock(holy, level, s_holystone->defaultBlockState(), ground.offset(16, 0, 0), p);
        shards += DropsNear(level, ground.offset(16, 0, 0), s_ambrosiumShard) - before;
    }
    snprintf(text, sizeof(text), "holystone finds a shard now and then: %d of 600", shards);
    Check(text, shards >= 2 && shards <= 30);

    const BlockPos bush = ground.offset(23, 0, 0);
    not_null_ptr<ItemInstance> hand(new ItemInstance(Items::stick));
    const int berries = Mine(p, bush, s_berryBush, hand, s_blueBerry);
    Check("a bush gives berries and leaves its stem", berries >= 1 && berries <= 3 && level->getBlock(bush) == s_berryStem);
    dynamic_cast<BonemealableBlock*>(s_berryStem)->performBonemeal(level, &random, bush, s_berryStem->defaultBlockState());
    Check("the stem grows a bush", level->getBlock(bush) == s_berryBush);
    Put(level, bush, s_berryStem);
    for (int i = 0; i < 2000 && level->getBlock(bush) == s_berryStem; ++i)
        s_berryStem->tick(level, bush, s_berryStem->defaultBlockState(), &random);
    Check("in time also by itself", level->getBlock(bush) == s_berryBush);
    not_null_ptr<ItemInstance> silk(new ItemInstance(Items::diamondPickaxe));
    silk->enchant(Enchantments::SILK_TOUCH, 1);
    Check("silk touch takes the bush", Mine(p, bush, s_berryBush, silk, Item::byBlock(s_berryBush)) == 1 && level->isEmptyBlock(bush));

    const BlockPos soil = ground.offset(27, -1, 0);
    p->mInventory->setItem(p->mInventory->m_selected, not_null_ptr<ItemInstance>(new ItemInstance(s_tools[SKYROOT][HOE])));
    s_tools[SKYROOT][HOE]->useOn(p, level, soil, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
    Check("a hoe tills aether dirt", level->getBlock(soil) == Blocks::farmland);
    Put(level, ground.offset(29, 0, 0), s_torch);
    Check("a torch gives light", s_torch->mLightEmission == 14);
}

std::vector<Phyg*> Phygs(Level* level)
{
    std::vector<Phyg*> all;
    for (size_t i = 0; i < level->mEntities.size(); ++i)
        if (Phyg* phyg = dynamic_cast<Phyg*>(level->mEntities[i].get()))
            all.push_back(phyg);
    return all;
}

int CountMobs(Level* level, unsigned long long type, bool babies, bool saddled)
{
    int count = 0;
    for (size_t i = 0; i < level->mEntities.size(); ++i)
    {
        Entity* mob = level->mEntities[i].get();
        count += mob->GetType() == type && (!babies || static_cast<Animal*>(mob)->isBaby())
                 && (!saddled || static_cast<Phyg*>(mob)->hasSaddle());
    }
    return count;
}

template <class T> void PutPair(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at);
boost::shared_ptr<Sheepuff> s_floater;
float s_floatFastest = 0.0f;
BlockPos s_meadow;
void TestSheepuff(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at)
{
    Level* level = p->mLevel;
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    Item* wool = Item::byBlock(Blocks::wool);
    char text[128];
    s_meadow = at;
    for (int x = -3; x <= 20; ++x)
        for (int z = -3; z <= 3; ++z)
            Put(level, at.offset(x, -1, z), s_grass);
    boost::shared_ptr<Sheepuff> puff(new Sheepuff(level));
    puff->moveTo(at.x + 0.5, at.y, at.z + 0.5, 0.0f, 0.0f);
    puff->setNoAi(true);
    level->addEntity(puff);
    snprintf(text, sizeof(text), "a sheepuff has %.0f health", puff->getHealth());
    Check(text, puff->getHealth() == 8.0f && puff->GetType() == s_puffType && !puff->Puffed());
    puff->ate();
    const bool early = puff->Puffed();
    puff->ate();
    Check("it puffs up after two meals", !early && puff->Puffed());
    const not_null_ptr<ItemInstance> before = p->getItemInHand(hand);
    p->setGameMode(GameType::SURVIVAL);
    p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::dye, 3, DyeColor::PINK->getItemData())));
    puff->mobInteract(p, hand);
    Check("puffed it takes two dyes", puff->getColor() == DyeColor::PINK && p->getItemInHand(hand)->getCount() == 1);
    p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::shears)));
    puff->mobInteract(p, hand);
    const int first = DropsNear(level, at, wool);
    Check("shears take the puff first", !puff->Puffed() && !puff->isSheared());
    puff->mobInteract(p, hand);
    const int second = DropsNear(level, at, wool) - first;
    snprintf(text, sizeof(text), "then the wool: %d and %d", first, second);
    Check(text, puff->isSheared() && first >= 2 && first <= 4 && second >= 1 && second <= 3);
    puff->ate();
    Check("the wool grows back", !puff->isSheared() && !puff->Puffed());
    p->setItemInHand(hand, before);
    p->setGameMode(GameType::CREATIVE);
    for (int i = 0; i < 10; ++i)
        puff->dropAllDeathLoot(false, 0, DamageSource::GENERIC);
    snprintf(text, sizeof(text), "10 sheepuffs drop %d wool, %d mutton", DropsNear(level, at, wool) - first - second, DropsNear(level, at, Items::mutton));
    Check(text, DropsNear(level, at, wool) - first - second == 10 && DropsNear(level, at, Items::mutton) >= 10);
    puff->SetPuffed(true); // the reload test looks for a pink, puffed one
    PutPair<Sheepuff>(p, at.offset(6, 0, -2));
    for (int i = 0; i < 30; ++i) // many, as each eats at a random moment
    {
        boost::shared_ptr<Sheepuff> baby(new Sheepuff(level));
        baby->moveTo(at.x + 11 + i % 6 + 0.5, at.y, at.z + 0.5, 0.0f, 0.0f);
        baby->setAge(-20000);
        level->addEntity(baby);
    }
    s_floater.reset(new Sheepuff(level));
    s_floater->moveTo(at.x + 0.5, at.y + 30, at.z + 2.5, 0.0f, 0.0f);
    s_floater->SetPuffed(true);
    level->addEntity(s_floater);
    int white = 0;
    for (int i = 0; i < 200; ++i)
    {
        puff.reset(new Sheepuff(level));
        puff->finalizeMobSpawn(level->getCurrentDifficultyAt(at), 0, L"");
        white += puff->getColor() == DyeColor::WHITE;
    }
    snprintf(text, sizeof(text), "%d of 200 are white", white);
    Check(text, white > 130 && white < 195);
}

void TestSheepuffLater(Level* level, float fastest)
{
    int eaten = 0;
    for (int x = -3; x <= 20; ++x)
        for (int z = -3; z <= 3; ++z)
            eaten += level->getBlock(s_meadow.offset(x, -1, z)) == s_dirt;
    char text[96];
    snprintf(text, sizeof(text), "sheepuffs ate %d grass", eaten);
    Check(text, eaten > 0);
    snprintf(text, sizeof(text), "a puffed one floats: fastest %.2f, health %.0f", fastest, s_floater->getHealth());
    Check(text, fastest < -0.02f && fastest >= -0.14f && s_floater->getHealth() == 8.0f);
    snprintf(text, sizeof(text), "sheepuffs have a child: %d young", CountMobs(level, s_puffType, true, false));
    Check(text, CountMobs(level, s_puffType, true, false) == 31);
    s_floater->mYd = 0.0;
    s_floater->jumpFromGround();
    Check("and jumps high", s_floater->mYd > 2.0);
}

// Two of each in love, side by side: each kind has to find its own.
template <class T> void PutPair(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at)
{
    for (int i = 0; i < 2; ++i)
    {
        boost::shared_ptr<T> mob(new T(p->mLevel));
        mob->moveTo(at.x + 0.5, at.y, at.z + i * 3 + 0.5, 0.0f, 0.0f);
        p->mLevel->addEntity(mob);
        mob->setInLove(p);
    }
}

template <class T> bool EggWorks(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& ground)
{
    Item* egg = 0;
    for (int id = 256; id < 32000 && egg == 0; ++id)
        egg = dynamic_cast<SpawnEgg<T>*>(Item::byId(id));
    if (egg == 0)
        return false;
    const unsigned long long type = T(p->mLevel).GetType();
    const int before = CountMobs(p->mLevel, type, false, false);
    p->mInventory->setItem(p->mInventory->m_selected, not_null_ptr<ItemInstance>(new ItemInstance(egg, 2)));
    egg->useOn(p, p->mLevel, ground, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
    return CountMobs(p->mLevel, type, false, false) == before + 1
           && p->getItemInHand(InteractionHand::eInteractionHand_MainHand)->getCount() == 1;
}

Phyg* s_glider = 0;
float s_fastest = 0.0f;
void TestMobs(const boost::shared_ptr<ServerPlayer>& p, const BlockPos& at)
{
    Level* level = p->mLevel;
    char text[96];
    snprintf(text, sizeof(text), "animals came by themselves: %d", (int)Phygs(level).size() + CountMobs(level, s_puffType, false, false));
    Check(text, Phygs(level).size() + CountMobs(level, s_puffType, false, false) >= 3);
    snprintf(text, sizeof(text), "of them phygs %d, flying cows %d, sheepuffs %d", CountMobs(level, s_phygType, false, false), CountMobs(level, s_cowType, false, false), CountMobs(level, s_puffType, false, false));
    Log(text);
    int none = 0;
    for (size_t i = 0; i < level->mEntities.size(); ++i)
        none += (level->mEntities[i]->GetType() & EntityType::MONSTER) == EntityType::MONSTER;
    Check("no Overworld monsters", none == 0);
    const BlockPos ground = at.offset(0, 60, 70);
    for (int x = -3; x <= 12; ++x)
        for (int z = -3; z <= 3; ++z)
            Put(level, ground.offset(x, -1, z), s_grass);
    boost::shared_ptr<Phyg> phyg(new Phyg(level));
    phyg->moveTo(ground.x + 0.5, ground.y, ground.z + 0.5, 0.0f, 0.0f);
    level->addEntity(phyg);
    Check("a phyg has 10 health", phyg->getHealth() == 10.0f && phyg->GetType() == s_phygType);
    not_null_ptr<ItemInstance> berry(new ItemInstance(s_blueBerry)), carrot(new ItemInstance(Items::carrot));
    Check("it eats blue berries, not carrots", phyg->isFood(berry) && !phyg->isFood(carrot));
    Check("its child is a phyg", dynamic_cast<Phyg*>(phyg->getBreedOffspring(phyg).get()) != 0);
    int feathers = 0;
    for (int i = 0; i < 20; ++i)
        phyg->dropAllDeathLoot(false, 0, DamageSource::GENERIC);
    feathers = DropsNear(level, ground, Items::feather);
    snprintf(text, sizeof(text), "20 phygs drop %d pork, %d feathers", DropsNear(level, ground, Items::porkchop), feathers);
    Check(text, DropsNear(level, ground, Items::porkchop) >= 20 && feathers >= 3 && feathers <= 17);
    phyg->setSaddle(true); // the reload test looks for it
    boost::shared_ptr<FlyingCow> cow(new FlyingCow(level));
    cow->moveTo(ground.x + 4.5, ground.y, ground.z - 1.5, 0.0f, 0.0f);
    level->addEntity(cow);
    snprintf(text, sizeof(text), "a flying cow is %.1f high, %.0f health, speed %.2f", cow->mBbHeight, cow->getHealth(),
             cow->getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->getValue());
    Check(text, fabs(cow->mBbHeight - 1.4f) < 0.01f && cow->getHealth() == 10.0f && cow->GetType() == s_cowType);
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    const not_null_ptr<ItemInstance> held = p->getItemInHand(hand);
    p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::bucket)));
    Check("a flying cow gives milk", cow->mobInteract(p, hand) && p->getItemInHand(hand)->getItem() == Items::milkBucket);
    p->setItemInHand(hand, held);
    for (int i = 0; i < 20; ++i)
        cow->dropAllDeathLoot(false, 0, DamageSource::GENERIC);
    snprintf(text, sizeof(text), "20 flying cows drop %d beef, %d leather", DropsNear(level, ground.offset(4, 0, -2), Items::beef), DropsNear(level, ground.offset(4, 0, -2), Items::leather));
    Check(text, DropsNear(level, ground.offset(4, 0, -2), Items::beef) >= 20 && DropsNear(level, ground.offset(4, 0, -2), Items::leather) > 3
                    && DropsNear(level, ground, Items::feather) == feathers);
    cow->setSaddle(true);
    PutPair<Phyg>(p, ground.offset(10, 0, -2));
    PutPair<FlyingCow>(p, ground.offset(11, 0, -2));
    boost::shared_ptr<Phyg> glider(new Phyg(level));
    glider->moveTo(ground.x + 8.5, ground.y + 30, ground.z + 0.5, 0.0f, 0.0f);
    level->addEntity(glider);
    s_glider = glider.get();
}

// A player on a saddled phyg; the keys come from the command line (W and the jump key).
float s_highest = 0.0f;
BlockPos s_start;
template <class T> void TestRide(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    static boost::shared_ptr<Phyg> mount;
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t == 160)
    {
        p->setGameMode(GameType::SURVIVAL);
        level->setDayTime(3000);
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        for (int x = -6; x <= 6; ++x)
            for (int z = -4; z <= 90; ++z)
                Put(level, s_start.offset(x, -1, z), s_grass);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
    }
    if (t == 200)
    {
        mount.reset(new T(level));
        mount->moveTo(s_start.x + 0.5, s_start.y, s_start.z + 2.5, 0.0f, 0.0f);
        mount->setSaddle(true);
        level->addEntity(mount);
        for (int i = 0; i < 4; ++i)
        {
            boost::shared_ptr<T> other(new T(level));
            other->moveTo(s_start.x - 3 + i * 2, s_start.y, s_start.z + 5.5, 180.0f, 0.0f);
            if (i == 3)
                other->setAge(-24000);
            else
                other->setSaddle(true);
            level->addEntity(other);
        }
    }
    if (t == 205)
    {
        Check("an egg makes one and is used up", EggWorks<T>(p, s_start.offset(4, -1, 1)));
        p->mInventory->setItem(p->mInventory->m_selected, not_null_ptr<ItemInstance>(new ItemInstance(Items::saddle)));
    }
    if (t == 215)
        Check("a saddled animal takes a rider", mount->mobInteract(p, InteractionHand::eInteractionHand_MainHand) && p->getVehicle() == mount);
    if (t > 215 && t < 800)
    {
        s_highest = std::max(s_highest, (float)mount->mY);
        if (t % 40 == 0)
            Log("ride: " + At(p));
    }
    if (t == 800)
    {
        char text[96];
        snprintf(text, sizeof(text), "rode %.0f blocks, jumped %.1f high, health %.0f", mount->mZ - s_start.z, s_highest - s_start.y, p->getHealth());
        Check(text, mount->mZ - s_start.z > 10 && s_highest - s_start.y > 8 && p->getHealth() >= 19.0f);
        mount->moveTo(s_start.x + 40, 3, s_start.z, 0.0f, 0.0f);
        p->mConnection->teleport(s_start.x + 40, 2, s_start.z, 0.0f, 0.0f, true, true);
        p->mY = -1.0;
    }
    if (t == 860)
        Check("falling out while riding leads home", p->mDimension == 0 && ClientWorld() == 0 && !p->isPassenger());
}

// A row to photograph: plain, puffed, two dyed ones, sheared, young.
void ShowSheepuffs(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t != 160)
        return;
    level->setDayTime(3000);
    s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
    for (int x = -8; x <= 8; ++x)
        for (int z = -4; z <= 16; ++z)
            Put(level, s_start.offset(x, -1, z), s_grass);
    Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
    for (int i = 0; i < 6; ++i)
    {
        boost::shared_ptr<Sheepuff> puff(new Sheepuff(level));
        puff->moveTo(s_start.x - 5 + i * 2.2, s_start.y, s_start.z + 6.5, i % 2 ? 180.0f : 130.0f, 0.0f);
        puff->SetPuffed(i == 1 || i == 3);
        puff->setColor(i == 2 ? DyeColor::LIME : i == 3 ? DyeColor::PINK : DyeColor::WHITE);
        puff->setSheared(i == 4);
        if (i == 5)
            puff->setAge(-24000);
        level->addEntity(puff);
    }
}

// Hundreds of animals come, breed and go in front of the player.
void TestStress(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    static int made = 0;
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t == 160)
    {
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        for (int x = -8; x <= 8; ++x)
            for (int z = -8; z <= 16; ++z)
                Put(level, s_start.offset(x, -1, z), s_grass);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z - 5.5, 0.0f);
    }
    if (t < 180 || t > 1300)
        return;
    const BlockPos at = s_start.offset(level->mRandom->nextInt(12) - 6, 0, level->mRandom->nextInt(12));
    if (t % 2)
        PutPair<Phyg>(p, at);
    else
        PutPair<FlyingCow>(p, at);
    if (t % 3 == 0)
        PutPair<Sheepuff>(p, at);
    made += 2;
    const std::vector<Phyg*> all = Phygs(level);
    for (size_t i = 0; i + 60 < all.size(); ++i)
        all[i]->remove();
    int puffs = CountMobs(level, s_puffType, false, false);
    for (size_t i = 0; i < level->mEntities.size() && puffs > 40; ++i)
        if (Sheepuff* puff = dynamic_cast<Sheepuff*>(level->mEntities[i].get()))
        {
            puff->ate();
            puff->ate();
            if (puffs-- > 40)
                puff->remove();
        }
    if (t % 10 == 0)
        SpawnAnimals();
    if (t == 1300)
    {
        char text[64];
        snprintf(text, sizeof(text), "%d animals came and went", made);
        Check(text, true);
    }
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
// AETHER_TEST=8: the aerbunny, and one worn on the head. The jump key comes from the command line (--key space).
Aerbunny* ClientBunny()
{
    MultiplayerLocalPlayer* me = Minecraft::GetInstance()->mPlayer.get();
    return me != 0 ? WornBunny(me).get() : 0;
}
void TestBunny(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    static boost::shared_ptr<Aerbunny> bunny, scared, free;
    static double top, fastest, scaredFrom, freeFastest;
    static int hops, jumped, landed, puffs;
    char text[128];
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t > 60 && t < 159 && p->mDimension == HOST_ID && ClientWorld() == HOST_ID)
        s_worldTicks = 159;
    if (t == 160)
    {
        level->setDayTime(3000);
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        for (int x = -10; x <= 10; ++x)
            for (int z = -10; z <= 16; ++z)
                Put(level, s_start.offset(x, -1, z), s_grass);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
    }
    if (t == 200)
    {
        const BlockPos far = s_start.offset(-8, 0, -8);
        for (int i = 0; i < 4; ++i) // to look at: still, puffed, young, walking
        {
            boost::shared_ptr<Aerbunny> show(new Aerbunny(level));
            show->moveTo(s_start.x - 1.5 + i * 1.3, s_start.y, s_start.z + 4.5, i % 2 ? 180.0f : 130.0f, 0.0f);
            show->setNoAi(i != 3);
            if (i == 2)
                show->setAge(-24000);
            level->addEntity(show);
            if (i == 1)
                scared = show; // for the puff below
        }
        bunny.reset(new Aerbunny(level));
        bunny->moveTo(far.x + 0.5, far.y, far.z + 0.5, 0.0f, 0.0f);
        level->addEntity(bunny);
        snprintf(text, sizeof(text), "an aerbunny has %.0f health, is %.2f x %.2f", bunny->getHealth(), bunny->mBbWidth, bunny->mBbHeight);
        Check(text, bunny->getHealth() == 6.0f && bunny->GetType() == s_bunnyType && bunny->mBbHeight == 0.5f);
        p->setGameMode(GameType::SURVIVAL); // so the egg is used up
        Check("its egg works", EggWorks<Aerbunny>(p, s_start.offset(6, -1, -6)));
        for (int i = 0; i < 10; ++i)
            bunny->dropAllDeathLoot(false, 0, DamageSource::GENERIC);
        snprintf(text, sizeof(text), "10 aerbunnies drop %d string", DropsNear(level, far, Items::string));
        Check(text, DropsNear(level, far, Items::string) >= 3 && DropsNear(level, far, Items::string) <= 20);
        PutPair<Aerbunny>(p, s_start.offset(6, 0, 6));
        free.reset(new Aerbunny(level));
        free->moveTo(s_start.x + 8.5, s_start.y + 25, s_start.z - 2.5, 0.0f, 0.0f);
        level->addEntity(free);
        freeFastest = 0.0;
    }
    if (t > 210 && t < 320 && free)
        freeFastest = std::min(freeFastest, free->mYd);
    if (t > 230 && t < 260 && t % 10 == 0)
        scared->Puff();
    if (t == 260)
    {
        scared.reset(new Aerbunny(level));
        scared->moveTo(p->mX + 1.0, p->mY, p->mZ - 2.0, 0.0f, 0.0f);
        level->addEntity(scared);
        scaredFrom = p->distanceTo(scared);
        const bool hurts = scared->hurt(DamageSource::CreatePlayerAttack(p), 1.0f);
        snprintf(text, sizeof(text), "hurt by a player it is afraid for %d", scared->m_afraid);
        Check(text, hurts && scared->m_afraid >= 100 && scared->m_afraid < 150);
    }
    if (t == 320)
    {
        snprintf(text, sizeof(text), "and runs: %.1f away, then %.1f", scaredFrom, p->distanceTo(scared));
        Check(text, p->distanceTo(scared) > scaredFrom + 2.0f);
        snprintf(text, sizeof(text), "alone it floats: fastest %.2f, health %.0f", freeFastest, free->getHealth());
        Check(text, freeFastest < -0.05 && freeFastest >= -0.19 && free->getHealth() == 6.0f);
        p->setGameMode(GameType::SURVIVAL);
        p->mAbilities.mFlying = false;
        p->setHealth(p->getMaxHealth());
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::stone)));
        scared->moveTo(p->mX, p->mY, p->mZ + 1.0, 0.0f, 0.0f);
        Check("it goes on a head", scared->mobInteract(p, hand) && WornBunny(p.get()) == scared && ClientBunny() == 0);
    }
    if (t == 325)
    {
        CompoundTag tag;
        Check("it is saved there", scared->save(&tag));
        Check("its wearer can't hurt it", !scared->hurt(DamageSource::CreatePlayerAttack(p), 1.0f));
    }
    if (t == 340)
    {
        Aerbunny* seen = ClientBunny();
        snprintf(text, sizeof(text), "the player's game shows it on the head, %.2f above the feet",
                 seen != 0 ? seen->mY - Minecraft::GetInstance()->mPlayer->mBoundingBox->mMinY : 0.0);
        Check(text, seen != 0 && fabs(seen->mY - Minecraft::GetInstance()->mPlayer->mBoundingBox->mMinY - 1.8) < 0.25);
    }
    // a fall without the jump key, then one with it
    if (t == 360 || (jumped == 0 && t > 430 && Minecraft::GetInstance()->mPlayer->mJumping && p->mOnGround))
    {
        jumped = t == 360 ? 0 : t;
        landed = 0;
        fastest = 0.0;
        top = s_start.y + (jumped ? 15 : 30);
        Go(p, s_start.x + 0.5, top, s_start.z + 0.5, 0.0f);
    }
    if (((t > 370 && t <= 430) || (jumped != 0 && t > jumped + 10)) && landed == 0)
    {
        const double down = Minecraft::GetInstance()->mPlayer->mYd;
        fastest = std::min(fastest, down);
        hops += jumped != 0 && down > 0.0;
        if (ClientBunny() != 0)
            puffs += ClientBunny()->m_puff == 11 || ClientBunny()->m_puff == 10;
        if (p->mY < s_start.y + 0.6)
        {
            landed = t;
            snprintf(text, sizeof(text), "%s blocks take %d ticks, fastest %.2f, health %.0f, hops %d, puffs %d, still on %d",
                     jumped ? "jumping, 15" : "falling, 30", t - (jumped ? jumped : 360), fastest, p->getHealth(), hops, puffs, WornBunny(p.get()) == scared);
            Check(text, p->getHealth() == p->getMaxHealth() && WornBunny(p.get()) == scared && (jumped ? hops > 10 && puffs > 10 : fastest > -1.6));
            if (jumped)
            {
                snprintf(text, sizeof(text), "aerbunnies have a child: %d young", CountMobs(level, s_bunnyType, true, false));
                Check(text, CountMobs(level, s_bunnyType, true, false) >= 2);
                s_worldTicks = 2000; // on to the trips
            }
        }
    }
    if (t == 2001)
        p->changeDimension(0);
    if (t == 2060)
        Go(p, p->mX, p->mY + 1, p->mZ, 0.0f);
    if (t == 2100)
    {
        bunny = WornBunny(p.get());
        Check("it comes along to the Overworld", p->mDimension == 0 && bunny && bunny->mLevel == p->mLevel && ClientWorld() == 0);
        Check("and the player's game shows it there", ClientBunny() != 0);
        p->changeDimension(HOST_ID);
    }
    if (t == 2200)
    {
        bunny = WornBunny(p.get());
        Check("and back", p->mDimension == HOST_ID && bunny && ClientBunny() != 0);
        if (bunny)
        {
            Check("it comes off the head", bunny->mobInteract(p, hand) && !bunny->isPassenger() && bunny->mYd > 0.3);
        }
    }
    if (t == 2205)
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f); // out of the portal
    if (t == 2230)
    {
        Check("in the player's game too", ClientBunny() == 0);
        free.reset(new Aerbunny(level)); // stays on while the game closes; 3 health to know it by (AETHER_TEST=9)
        free->moveTo(p->mX, p->mY, p->mZ, 0.0f, 0.0f);
        level->addEntity(free);
        free->setHealth(3.0f);
        Check("another goes on", free->mobInteract(p, hand) && WornBunny(p.get()) == free);
        Log("bunny test done");
    }
}

// AETHER_TEST=9 on the same save: the one that was on the head is still there, once.
void TestBunnyKept(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    static boost::shared_ptr<Aerbunny> bunny;
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    Level* level = p->mLevel;
    // real clicks: the right mouse button is held from the command line (--key mouse2)
    const double x = s_start.x + 0.5, z = s_start.z + 0.5;
    if (t == 110)
    {
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        for (int dx = -10; dx <= 10; ++dx)
            for (int dz = -10; dz <= 10; ++dz)
                for (int dy = -1; dy < 5; ++dy) // clouds drift in at this height
                    Put(level, s_start.offset(dx, dy, dz), dy < 0 ? s_grass : Blocks::air);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(s_blueBerry, 3)));
        for (size_t i = 0; i < level->mEntities.size(); ++i) // nothing else to click on
            if (level->mEntities[i]->GetType() == s_bunnyType)
                level->mEntities[i]->remove();
        bunny.reset(new Aerbunny(level));
        bunny->moveTo(s_start.x + 0.5, s_start.y, s_start.z + 8.5, 0.0f, 0.0f);
        level->addEntity(bunny);
    }
    static float from;
    if (t == 115)
        from = p->distanceTo(bunny);
    if (t == 240)
    {
        char near[64];
        snprintf(near, sizeof(near), "it comes to a blue berry: %.1f away, then %.1f", from, p->distanceTo(bunny));
        Check(near, from > 6.0f && p->distanceTo(bunny) < 4.0f);
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::air)));
        bunny->setNoAi(true);
        bunny->moveTo(x, s_start.y, z + 1.5, 0.0f, 0.0f);
        p->mConnection->teleport(x, s_start.y, z, 0.0f, 42.0f, true, true);
    }
    if (t > 250 && t < 700)
    {
        if (WornBunny(p.get()) == bunny || t == 690)
        {
            Check("a right-click puts it on", WornBunny(p.get()) == bunny);
            s_worldTicks = 700;
        }
    }
    if (t == 701)
        p->mConnection->teleport(x, s_start.y, z, 0.0f, 0.0f, true, true);
    if (t == 740)
    {
        Check("clicking ahead leaves it on", WornBunny(p.get()) == bunny && ClientBunny() != 0);
        p->mConnection->teleport(x, s_start.y, z, 0.0f, -90.0f, true, true);
    }
    if (t == 765)
    {
        Check("clicking up takes it off", !WornBunny(p.get()) && ClientBunny() == 0);
        Log("bunny test done");
    }
    if (t != 100)
        return;
    int kept = 0;
    Log("reloaded: " + At(p));
    for (size_t i = 0; i < p->mLevel->mEntities.size(); ++i)
        if (Aerbunny* bunny = dynamic_cast<Aerbunny*>(p->mLevel->mEntities[i].get()))
            kept += bunny->getHealth() == 3.0f && p->distanceTo(p->mLevel->mEntities[i]) < 20.0f;
    char text[64];
    snprintf(text, sizeof(text), "the worn aerbunny is kept: %d", kept);
    Check(text, kept == 1);
}

void TestTick()
{
    if (gMinecraftServer == 0 || gMinecraftServer->getPlayers()->getPlayers()->empty())
        return;
    boost::shared_ptr<ServerPlayer> p = (*gMinecraftServer->getPlayers()->getPlayers())[0];
    Level* level = p->mLevel;
    const char* mode = getenv("AETHER_TEST");
    const int t = ++s_worldTicks;
    if (mode != 0 && mode[0] == '4')
        return TestRide<Phyg>(p, t);
    if (mode != 0 && mode[0] == '7')
        return ShowSheepuffs(p, t);
    if (mode != 0 && mode[0] == 'a') // quit in the portal, then load that save with 'b'
    {
        if (t == 40)
            p->changeDimension(HOST_ID);
        return;
    }
    if (mode != 0 && mode[0] == 'b')
    {
        if (t == 1 || t == 200)
        {
            char text[96];
            snprintf(text, sizeof(text), "loaded in the portal, tick %d: host has world %d, screen %d", t, p->mDimension, ClientWorld());
            Check(text, t == 1 || (p->mDimension == HOST_ID && ClientWorld() == HOST_ID));
        }
        return;
    }
    if (mode != 0 && mode[0] == '8')
        return TestBunny(p, t);
    if (mode != 0 && mode[0] == '9')
        return TestBunnyKept(p, t);
    if (mode != 0 && mode[0] == '6')
        return TestStress(p, t);
    if (mode != 0 && mode[0] == '5')
        return TestRide<FlyingCow>(p, t);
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
            Survey kept(level, s_gold, 32);
            char text[96];
            snprintf(text, sizeof(text), "its blocks kept: %d holystone, %d grass, %d logs, %d ore, %d planks", kept.count[s_holystone],
                     kept.count[s_grass], kept.count[s_skyrootLog], kept.count[s_ambrosiumOre], kept.count[s_planks]);
            Check(text, kept.count[s_holystone] > 500 && kept.count[s_grass] > 100 && kept.count[s_skyrootLog] > 0
                            && kept.count[s_ambrosiumOre] > 0 && kept.count[s_planks] == 0);
            snprintf(text, sizeof(text), "saved: %d animals, saddled phygs %d, saddled cows %d", (int)Phygs(level).size(),
                     CountMobs(level, s_phygType, false, true), CountMobs(level, s_cowType, false, true));
            Check(text, CountMobs(level, s_phygType, false, true) == 1 && CountMobs(level, s_cowType, false, true) == 1);
            int pink = 0;
            for (size_t i = 0; i < level->mEntities.size(); ++i)
                if (Sheepuff* puff = dynamic_cast<Sheepuff*>(level->mEntities[i].get()))
                    pink += puff->Puffed() && puff->getColor() == DyeColor::PINK;
            snprintf(text, sizeof(text), "sheepuffs are saved: %d, %d pink and puffed", CountMobs(level, s_puffType, false, false), pink);
            Check(text, pink >= 1);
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
            {
                if (trips[i].go == HOST_ID) // the portal may stand at an edge
                    Put(level, BlockPos((int)floor(p->mX), (int)floor(p->mY) - 1, (int)floor(p->mZ) + 5), s_holystone);
                Go(p, p->mX, p->mY + 6, p->mZ + 5, 180.0f);
            }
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
        if (t == 815)
        {
            Log("fell: " + At(p));
            Check("falling out leads to the sky of the Overworld", p->mDimension == 0 && ClientWorld() == 0 && p->mY > 90
                                                                      && p->getHealth() > 0.0f);
            Check("right below", fabs(p->mX - s_gold.x) < 4 && fabs(p->mZ - s_gold.z - 40) < 4);
        }
        if (t == 960)
        {
            Log("landed: " + At(p) + (p->getHealth() > 0.0f ? ", alive" : ", dead"));
            if (p->getHealth() <= 0.0f)
                Minecraft::GetInstance()->mPlayer->respawn();
        }
        if (t == 1060)
            Check("alive in the Overworld", p->getHealth() > 0.0f && p->mDimension == 0 && ClientWorld() == 0);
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
    {
        TestBlocks(level, s_doorB);
        TestSurvival(p, s_doorB);
        TestMobs(p, s_doorB);
        TestSheepuff(p, s_doorB.offset(-10, 60, 90));
        Vec3* sky = Minecraft::GetInstance()->mLevel->getSkyColor(Minecraft::GetInstance()->mPlayer, 1.0f);
        Vec3* fog = Minecraft::GetInstance()->mLevel->getFogColor(Minecraft::GetInstance()->mPlayer, 1.0f);
        char text[96];
        snprintf(text, sizeof(text), "the Aether's sky %.2f %.2f %.2f, fog %.2f %.2f %.2f", sky->x, sky->y, sky->z, fog->x, fog->y, fog->z);
        Check(text, fabs(sky->x - sky->y) < 0.02 && sky->z > sky->x && fabs(fog->x - fog->y) < 0.02 && fog->z > fog->x);
    }
    if (t > 1005 && t < 1185)
        s_floatFastest = std::min(s_floatFastest, (float)s_floater->mYd);
    if (t == 1185)
        TestSheepuffLater(level, s_floatFastest);
    if (t > 1005 && t < 1185)
        s_fastest = std::min(s_fastest, (float)s_glider->mYd);
    if (t == 1185)
    {
        char text[64];
        snprintf(text, sizeof(text), "a phyg glides: fastest %.2f, health %.0f", s_fastest, s_glider->getHealth());
        const int phygs = CountMobs(level, s_phygType, true, false), cows = CountMobs(level, s_cowType, true, false);
        char babies[64];
        snprintf(babies, sizeof(babies), "each kind has a child: phygs %d, flying cows %d", phygs, cows);
        Check(babies, phygs == 1 && cows == 1);
        Check(text, s_fastest < -0.05f && s_fastest >= -0.2f && s_glider->getHealth() == 10.0f);
    }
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
        Put(level, s_doorB.offset(0, -1, 5), s_holystone); // the portal may stand at an edge
        Go(p, s_doorB.x + 0.5, s_doorB.y, s_doorB.z + 5.5, 180.0f);
    }
    if (t == 1190)
    {
        gApp.SetXuiServerAction(gProfile->GetPrimaryPad(), eXuiServerAction_AutoSaveGame, 0);
        Log("saving");
    }
}
