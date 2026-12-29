// AETHER_TEST=u: the slider in its dungeon: asleep, woken, its fight, and the player leaving.
// AETHER_TEST=x: over the altar, nearly dead, dead, and its chest.
// AETHER_TEST=v: quits in the middle of a fight. AETHER_TEST=z on that save: it goes on, and ends when the player leaves.
// AETHER_TEST=k: the player dies in the fight, comes back and starts it again.
// AETHER_TEST=y: on a dungeon world from before the slider (AETHER_TEST=c of 0.10 or 0.11): its boss room stays as it was. Then a slider from an egg.
Slider* FindSlider(Level* level) // the one in this dungeon: others may be loaded too
{
    const AetherDungeon::Box& b = s_layout.pieces[0].box;
    for (size_t i = 0; level != 0 && i < level->mEntities.size(); ++i)
        if (Slider* slider = dynamic_cast<Slider*>(level->mEntities[i].get()))
            if (!slider->mRemoved && b.has(Mth::floor(slider->mX), Mth::floor(slider->mY), Mth::floor(slider->mZ)))
                return slider;
    return 0;
}
int InBossRoom(Level* level, Block* block)
{
    const AetherDungeon::Box& b = s_layout.pieces[0].box;
    int n = 0;
    for (int x = b.x0; x <= b.x1; ++x)
        for (int y = b.y0; y <= b.y1; ++y)
            for (int z = b.z0; z <= b.z1; ++z)
                n += level->getBlock(BlockPos(x, y, z)) == block;
    return n;
}
int OpenDoors(Level* level)
{
    const AetherDungeon::Box& b = s_layout.pieces[0].box;
    int n = 0;
    for (int x = b.x0; x <= b.x1; ++x)
        for (int z = b.z0; z <= b.z1; ++z)
            for (int y = b.y0 + 1; y <= b.y1 && (x == b.x0 || x == b.x1 || z == b.z0 || z == b.z1); ++y)
                n += level->isEmptyBlock(BlockPos(x, y, z));
    return n;
}
bool BarShown() { return Minecraft::GetInstance()->mGui->getBossOverlay(0)->mBossEvents.size() > 0; }
void Hold(const boost::shared_ptr<ServerPlayer>& p, Item* item)
{
    p->mInventory->setItem(p->mInventory->m_selected, not_null_ptr<ItemInstance>(new ItemInstance(item)));
}
void Tough(const boost::shared_ptr<ServerPlayer>& p)
{
    p->setGameMode(GameType::SURVIVAL);
    p->getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(1000.0);
    p->setHealth(1000.0f);
}

void TestSliderDead(const boost::shared_ptr<ServerPlayer>& p, int t);
void TestSlider(const boost::shared_ptr<ServerPlayer>& p, int t, char mode)
{
    static Slider* slider = 0;
    static int doors = 0, locked = 0, hits = 0, outside = 0, lifts = 0;
    static float health = 0.0f;
    static double way = 0.0, fastest = 0.0, last[3];
    static BlockPos died;
    Level* level = p->mLevel;
    char text[200];
    if (t == 40 && mode != 'z' && mode != 'y')
        p->changeDimension(HOST_ID);
    if (t == (mode == 'z' || mode == 'y' ? 20 : 120))
    {
        AetherTerrain::Noise noise(level->getSeed());
        for (int far = 0; far < 5 && !s_layout.found(); ++far)
            for (int rx = -far; rx <= far && !s_layout.found(); ++rx)
                for (int rz = -far; rz <= far && !s_layout.found(); ++rz)
                    if (rx == -far || rx == far || rz == -far || rz == far)
                        s_layout.build(noise, level->getSeed(), rx, rz);
        if (mode != 'z')
            Go(p, s_layout.pieces[0].box.x0 + 3.5, s_layout.pieces[0].box.y0 + 1, s_layout.pieces[0].box.z0 + 8.0, -90.0f);
    }
    if (!s_layout.found())
        return;
    const AetherDungeon::Box& b = s_layout.pieces[0].box;
    const BlockPos chestAt(b.x0 + 7, b.y0, b.z0 + 7);
    const bool stands = fabs(p->mY - b.y0 - 1) < 0.05 && fabs(p->mX - b.x0 - 3.5) < 0.5;
    // Whoever arrives before the chunk does falls through its floor for as long as they stay near: the game remembers air
    // there. Away and back again.
    if (mode != 'z' && mode != 'y' && t > 140 && t < 280 && t % 15 == 0 && !stands)
        Go(p, b.x0 + (t % 30 == 0 ? 3.5 : 13.5), b.y0 + 1, b.z0 + (t % 30 == 0 ? 8.0 : 1.5), -90.0f);
    if (mode != 'z' && mode != 'y' && t == 299)
        Check("the player stands in the room", stands);

    if (mode == 'y')
    {
        const BlockPos altar(b.x0 + 7, b.y0 + 2, b.z0 + 7);
        if (t == 60)
        {
            ChestBlockEntity* chest = dynamic_cast<ChestBlockEntity*>(level->getBlockEntity(altar).get());
            int stacks = 0;
            for (int i = 0; chest != 0 && i < 27; ++i)
                stacks += !chest->getItem(i)->isEmpty();
            snprintf(text, sizeof(text), "the old room keeps its open chest on the altar, %d stacks, and has no slider", stacks);
            Check(text, chest != 0 && !chest->isLocked() && stacks > 0 && FindSlider(level) == 0
                  && InBossRoom(level, s_lockedCarved) + InBossRoom(level, s_lockedSentry) == 0);
            Tough(p);
            Hold(p, Items::stick);
            level->getBlock(altar)->use(level, altar, level->getBlockState(altar), p, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
            Check("which opens without a key", p->mContainerMenu != p->mInventoryMenu);
            p->closeContainer();
            Go(p, b.x0 + 2.5, b.y0 + 1, b.z0 + 2.5, 0.0f);
        }
        if (t == 80)
        {
            Check("its egg works", EggWorks<Slider>(p, BlockPos(b.x0 + 3, b.y0, b.z0 + 11)));
            slider = FindSlider(level);
            Hold(p, s_tools[ZANITE][PICKAXE]);
        }
        if (slider == 0 || t < 100)
            return;
        if (t == 100)
        {
            Check("one from an egg sleeps, without a bar", !slider->Awake() && !BarShown());
            p->attack(slider->shared_from_this());
            last[0] = slider->mX, last[1] = slider->mY, last[2] = slider->mZ;
        }
        if (t > 100 && t < 240)
        {
            way += fabs(slider->mX - last[0]) + fabs(slider->mZ - last[2]);
            last[0] = slider->mX, last[1] = slider->mY, last[2] = slider->mZ;
        }
        if (t == 240)
        {
            snprintf(text, sizeof(text), "it wakes and fights: slid %.0f blocks, hurt the player %.0f", way, 1000.0f - p->getHealth());
            Check(text, slider->Awake() && BarShown() && way > 5 && p->getHealth() < 1000.0f);
            slider->setHealth(1.0f);
            slider->mInvulnerableTime = 0;
            Go(p, slider->mX - 2.5, slider->mY, slider->mZ, -90.0f);
            p->attack(slider->shared_from_this());
            Check("and dies", slider->getHealth() <= 0.0f);
            slider = 0;
        }
        return;
    }

    if (mode == 'z')
    {
        slider = FindSlider(level);
        if (t == 60)
        {
            snprintf(text, sizeof(text), "it is still awake with its health: %d, %.0f", slider != 0 && slider->Awake(), slider ? slider->getHealth() : 0);
            Check(text, slider != 0 && slider->Awake() && slider->getHealth() == 300.0f);
            Check("the room is still shut", OpenDoors(level) == 0 && InBossRoom(level, s_bossDoorway) > 0);
            Check("and the bar is back", BarShown());
            Tough(p); // the test's world is a creative one, and it leaves creative players alone
            health = p->getHealth();
        }
        if (t == 200)
        {
            Check("the fight goes on", p->getHealth() < health);
            p->setGameMode(GameType::CREATIVE);
            Go(p, b.x0 + 8.5, b.y1 + 60, b.z0 + 8.5, 0.0f);
        }
        if (t == 230)
            Check("the player leaves: it sleeps in its place, the room is open, no bar", slider != 0 && !slider->Awake()
                  && slider->mX == b.x0 + 8 && slider->mY == b.y0 + 2 && slider->mZ == b.z0 + 8 && OpenDoors(level) > 0
                  && InBossRoom(level, s_bossDoorway) == 0 && !BarShown());
        return;
    }

    if (mode == 'k')
    {
        static Level* aether = level;
        if (t == 300)
        {
            slider = FindSlider(level);
            doors = OpenDoors(level);
            Tough(p);
            Hold(p, s_tools[ZANITE][PICKAXE]);
        }
        if (slider == 0 || t < 310)
            return;
        if (t == 310)
        {
            aether = level;
            p->attack(slider->shared_from_this());
            Check("a pickaxe wakes it", slider->Awake() && OpenDoors(level) == 0);
            slider->setHealth(200.0f);
            p->setHealth(4.0f);
        }
        if (t == 470)
        {
            Check("the player dies of it", p->getHealth() <= 0.0f && p->mDimension == HOST_ID);
            Check("it sleeps in its place, the room is open", FindSlider(aether) == slider && !slider->Awake() && slider->mX == b.x0 + 8
                  && slider->mY == b.y0 + 2 && slider->mZ == b.z0 + 8 && OpenDoors(aether) == doors && InBossRoom(aether, s_bossDoorway) == 0);
            Minecraft::GetInstance()->mPlayer->respawn();
        }
        if (t == 560)
        {
            Check("the player comes back in the Overworld, without a bar", p->getHealth() > 0.0f && p->mDimension == 0 && !BarShown());
            p->changeDimension(HOST_ID);
        }
        if (t == 640 || t == 700)
            Go(p, b.x0 + (t == 700 ? 3.5 : 13.5), b.y0 + 1, b.z0 + (t == 700 ? 8.0 : 1.5), -90.0f);
        if (t == 760)
        {
            slider = FindSlider(level); // its chunk may have been put away meanwhile
            Check("back in the room it still sleeps", p->mDimension == HOST_ID && stands && slider != 0 && !slider->Awake() && OpenDoors(level) == doors);
            Tough(p);
            Hold(p, s_tools[ZANITE][PICKAXE]);
            if (slider != 0)
                p->attack(slider->shared_from_this());
        }
        if (t == 780)
            Check("and the fight starts again, at full health", slider->Awake() && slider->getHealth() == 400.0f && OpenDoors(level) == 0 && BarShown());
        return;
    }

    if (mode == 'x')
    {
        TestSliderDead(p, t);
        static bool over = false, low = false;
        static double top = 0.0;
        if (t == 300)
        {
            slider = FindSlider(level);
            Tough(p);
            Hold(p, s_tools[ZANITE][PICKAXE]);
        }
        if (slider == 0 || t < 310)
            return;
        if (t == 310)
        {
            p->attack(slider->shared_from_this());
            Check("a pickaxe wakes it", slider->Awake() && slider->getHealth() == 400.0f);
            slider->setHealth(100.0f);
            slider->moveTo(b.x0 + 3.0, b.y0 + 1.0, b.z0 + 8.0, 0.0f, 0.0f); // on the floor, the altar between it and the player
            Go(p, b.x0 + 13.5, b.y0 + 1, b.z0 + 8.0, 90.0f);
            level->setBlock(BlockPos(b.x0 + 4, b.y0 + 1, b.z0 + 10), Blocks::flowing_water->defaultBlockState(), Block::UPDATE_ALL, false);
        }
        if (t > 312 && t < 470)
            over = over || slider->mX > b.x0 + 10, top = std::max(top, slider->mY - b.y0), low = low || (over && slider->mY < b.y0 + 1.2);
        if (t == 440)
        {
            Slider* seen = FindSlider(Minecraft::GetInstance()->mLevel);
            Check("nearly dead: the player's game sees that too", seen != 0 && seen->Critical());
        }
        if (t == 470)
        {
            snprintf(text, sizeof(text), "it gets over the altar: %d, up to %.1f, down again %d, hurt the player %.0f", over, top, low, 1000.0f - p->getHealth());
            Check(text, over && top >= 2.0 && p->getHealth() < 1000.0f);
            snprintf(text, sizeof(text), "%d water left", InBossRoom(level, Blocks::flowing_water) + InBossRoom(level, Blocks::water));
            Log(text);
            slider->setHealth(1.0f);
            slider->mInvulnerableTime = 0;
            died = BlockPos(slider->mX, slider->mY, slider->mZ);
            p->attack(slider->shared_from_this());
            Check("it dies", slider->getHealth() <= 0.0f && slider->mDead);
            p->setGameMode(GameType::CREATIVE);
            Go(p, b.x0 + (died.x > b.x0 + 7 ? 1.5 : 14.5), b.y0 + 1, b.z0 + (died.z > b.z0 + 7 ? 1.5 : 14.5), 0.0f);
            slider = 0;
        }
        return;
    }
    if (t == 300)
    {
        slider = FindSlider(level);
        snprintf(text, sizeof(text), "a slider sleeps in the middle: %.1f %.1f %.1f of the room", slider ? slider->mX - b.x0 : 0,
                 slider ? slider->mY - b.y0 : 0, slider ? slider->mZ - b.z0 : 0);
        Check(text, slider != 0 && !slider->Awake() && slider->mX == b.x0 + 8 && slider->mY == b.y0 + 2 && slider->mZ == b.z0 + 8);
        if (slider == 0)
            return;
        Slider* seen = FindSlider(Minecraft::GetInstance()->mLevel);
        Check("the player's game sees it asleep and solid, without a bar", seen != 0 && !seen->Awake() && seen->getCollideBox() != 0 && !BarShown());
        doors = OpenDoors(level);
        locked = InBossRoom(level, s_lockedCarved) + InBossRoom(level, s_lockedSentry);
        snprintf(text, sizeof(text), "%d locked stones, %d others in the pillars, %d open cells in the walls", locked,
                 InBossRoom(level, s_carved) + InBossRoom(level, s_sentryStone), doors);
        Check(text, locked > 700 && doors > 0 && InBossRoom(level, s_carved) + InBossRoom(level, s_sentryStone) == 28);
        ChestBlockEntity* chest = dynamic_cast<ChestBlockEntity*>(level->getBlockEntity(chestAt).get());
        Check("its chest is locked, under the altar", chest != 0 && chest->isLocked() && level->getBlock(chestAt.above()) == s_lockedCarved);
        Tough(p);
        Hold(p, s_tools[ZANITE][SWORD]);
        p->attack(FindSlider(level)->shared_from_this());
        Check("a sword does nothing", slider->getHealth() == 400.0f && !slider->Awake());
        Hold(p, s_tools[ZANITE][PICKAXE]);
    }
    const BlockPos wet(b.x0 + 6, b.y0 + 2, b.z0 + 8);
    if (slider != 0 && t == 304)
    {
        const double y = p->mY;
        p->mY = b.y0 + 0.99; // a player on the floor can be a hair below it
        Check("whoever stands on the floor is in the room", slider->InRoom(p.get()));
        p->mY = b.y0;
        Check("and nobody below it", !slider->InRoom(p.get()));
        p->mY = y;
        level->setBlock(wet, Blocks::flowing_water->defaultBlockState(), Block::UPDATE_ALL, false);
    }
    if (slider != 0 && t == 307)
        Check("water next to it is gone at once", level->isEmptyBlock(wet));
    if (slider == 0 || t < 310)
        return;
    if (t == 310)
    {
        p->attack(slider->shared_from_this());
        Check("a pickaxe wakes it, at full health", slider->Awake() && slider->getHealth() == 400.0f);
        snprintf(text, sizeof(text), "the room shuts: %d of %d", InBossRoom(level, s_bossDoorway), doors);
        Check(text, InBossRoom(level, s_bossDoorway) == doors && OpenDoors(level) == 0);
        level->setBlock(BlockPos(b.x0 + 5, b.y0 + 2, b.z0 + 8), Blocks::planks->defaultBlockState(), Block::UPDATE_ALL, false);
        last[0] = slider->mX, last[1] = slider->mY, last[2] = slider->mZ;
        health = p->getHealth();
    }
    if (mode == 'v')
    {
        if (t == 330)
            slider->setHealth(300.0f);
        return;
    }
    if (t > 310 && t <= 700)
    {
        const double step = fabs(slider->mX - last[0]) + fabs(slider->mY - last[1]) + fabs(slider->mZ - last[2]);
        way += step;
        fastest = std::max(fastest, step);
        lifts += slider->mY > last[1] + 0.01;
        last[0] = slider->mX, last[1] = slider->mY, last[2] = slider->mZ;
        const AABB* box = slider->mBoundingBox;
        outside += box->mMinX < b.x0 + 0.99 || box->mMaxX > b.x1 + 0.01 || box->mMinY < b.y0 + 0.99 || box->mMaxY > b.y1 + 0.01
                   || box->mMinZ < b.z0 + 0.99 || box->mMaxZ > b.z1 + 0.01;
        hits += p->getHealth() < health - 0.5f;
        health = p->getHealth();
        const double spots[4][2] = {{2.5, 2.5}, {13.5, 3.5}, {12.5, 14.2}, {1.5, 12.5}}; // behind the pillars and in the corners
        if (t % 70 == 0)
            Go(p, b.x0 + spots[t / 70 % 4][0], b.y0 + 1, b.z0 + spots[t / 70 % 4][1], 0.0f);
    }
    if (t == 335)
    {
        Slider* seen = FindSlider(Minecraft::GetInstance()->mLevel);
        Check("the player's game sees it awake, with its bar", seen != 0 && seen->Awake() && seen->getCollideBox() == 0 && BarShown());
    }
    if (t == 700)
    {
        snprintf(text, sizeof(text), "it slid %.0f blocks, up to %.2f a tick, up %d ticks, hit %d times, %d ticks outside", way, fastest, lifts, hits, outside);
        Check(text, way > 20 && fastest > 0.2 && hits > 1 && outside == 0);
        snprintf(text, sizeof(text), "it broke the planks, and %d of 28 stones of the pillars", 28 - InBossRoom(level, s_carved) - InBossRoom(level, s_sentryStone));
        Check(text, InBossRoom(level, Blocks::planks) == 0);
        Check("but nothing locked", InBossRoom(level, s_lockedCarved) + InBossRoom(level, s_lockedSentry) == locked && OpenDoors(level) == 0);
        p->setGameMode(GameType::CREATIVE);
        Go(p, b.x0 + 8.5, b.y1 + 60, b.z0 + 8.5, 0.0f);
    }
    if (t == 730)
    {
        Check("the player leaves: it sleeps in its place, the room is open, no bar", !slider->Awake() && slider->mX == b.x0 + 8
              && slider->mY == b.y0 + 2 && slider->mZ == b.z0 + 8 && OpenDoors(level) == doors && !BarShown());
    }
}
void TestSliderDead(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    if (!s_layout.found())
        return;
    Level* level = p->mLevel;
    const AetherDungeon::Box& b = s_layout.pieces[0].box;
    const BlockPos chestAt(b.x0 + 7, b.y0, b.z0 + 7);
    char text[200];
    if (t == 472)
        Check("the room unlocks", InBossRoom(level, s_lockedCarved) + InBossRoom(level, s_lockedSentry) + InBossRoom(level, s_bossDoorway) == 0
              && InBossRoom(level, s_carved) > 500 && OpenDoors(level) > 0 && level->isEmptyBlock(chestAt.above()));
    if (t == 510)
    {
        int keys = 0, stones = 0, orbs = 0;
        for (size_t i = 0; i < level->mEntities.size(); ++i)
        {
            ItemEntity* drop = dynamic_cast<ItemEntity*>(level->mEntities[i].get());
            orbs += drop == 0 && level->mEntities[i]->GetType() == EntityType::EXPERIENCE_ORB;
            if (drop == 0)
                continue;
            keys += drop->getItem()->getItem() == s_bronzeKey ? drop->getItem()->getCount() : 0;
            stones += drop->getItem()->getItem() == Item::byBlock(s_carved) ? drop->getItem()->getCount() : 0;
        }
        snprintf(text, sizeof(text), "it left %d key, %d carved stones (with those of the pillars), %d orbs, and no bar", keys, stones, orbs);
        Check(text, keys == 1 && stones >= 7 && orbs > 0 && !BarShown() && FindSlider(level) == 0);
        p->setGameMode(GameType::SURVIVAL);
        Hold(p, Items::stick);
        level->getBlock(chestAt)->use(level, chestAt, level->getBlockState(chestAt), p, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        Check("the chest stays shut without the key", p->mContainerMenu == p->mInventoryMenu);
        Hold(p, s_bronzeKey);
        level->getBlock(chestAt)->use(level, chestAt, level->getBlockState(chestAt), p, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        Check("the key opens it and is used up", p->mContainerMenu != p->mInventoryMenu && p->getMainHandItem()->isEmpty());
    }
    if (t == 530)
    {
        p->closeContainer();
        level->getBlock(chestAt)->use(level, chestAt, level->getBlockState(chestAt), p, InteractionHand::eInteractionHand_MainHand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        Check("then it opens without one", p->mContainerMenu != p->mInventoryMenu);
        p->closeContainer();
        Log("slider test done");
    }
}
