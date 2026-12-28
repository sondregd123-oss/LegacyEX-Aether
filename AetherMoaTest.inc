// The moa's tests, on throwaway worlds (EXTRA=-DAETHER_TEST). Part of AetherTest.inc.

// AETHER_TEST=m: wild moas. AETHER_TEST=n on the same save: they are kept, colour and all.
void TestMoa(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    static boost::shared_ptr<Moa> show[3], walker, faller;
    static double fastest = 0.0, fromX, fromZ, walked = 0.0;
    char text[128];
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t > 60 && t < 159 && p->mDimension == HOST_ID && ClientWorld() == HOST_ID)
        s_worldTicks = 159;
    if (t == 160)
    {
        level->setDayTime(3000);
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        for (int x = -16; x <= 16; ++x)
            for (int z = -10; z <= 24; ++z)
                for (int y = -1; y < 6; ++y)
                    Put(level, s_start.offset(x, y, z), y < 0 ? s_grass : Blocks::air);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
    }
    if (t == 200)
    {
        p->setGameMode(GameType::SURVIVAL);
        for (int i = 0; i < 3; ++i)
        {
            show[i].reset(new Moa(level));
            show[i]->moveTo(s_start.x - 1.8 + i * 2.3, s_start.y, s_start.z + 5.5, i == 0 ? 180.0f : i == 1 ? 130.0f : 230.0f, 0.0f);
            show[i]->setNoAi(true);
            show[i]->SetColour(i);
            level->addEntity(show[i]);
        }
        show[2]->setHealth(17.0f); // to know it by after a reload
        snprintf(text, sizeof(text), "a moa has %.0f health, is %.2f x %.2f", show[0]->getHealth(), show[0]->mBbWidth, show[0]->mBbHeight);
        Check(text, show[0]->getHealth() == 35.0f && show[0]->GetType() == s_moaType && show[0]->mBbHeight == 2.15f);
        int count[3] = {0, 0, 0};
        for (int i = 0; i < 700; ++i)
        {
            Moa one(level);
            one.finalizeMobSpawn(level->getCurrentDifficultyAt(s_start), 0, L"");
            ++count[one.Colour()];
        }
        snprintf(text, sizeof(text), "of 700, %d are blue, %d white, %d black", count[0], count[1], count[2]);
        Check(text, count[0] > 340 && count[0] < 460 && count[1] > 145 && count[1] < 255 && count[2] > 60 && count[2] < 145);
        const BlockPos far = s_start.offset(-12, 0, -6);
        walker.reset(new Moa(level));
        walker->moveTo(far.x + 0.5, far.y, far.z + 0.5, 0.0f, 0.0f);
        level->addEntity(walker);
        for (int i = 0; i < 10; ++i)
            walker->dropAllDeathLoot(false, 0, DamageSource::GENERIC);
        snprintf(text, sizeof(text), "10 moas drop %d feathers, %d pork", DropsNear(level, far, Items::feather), DropsNear(level, far, Items::porkchop));
        Check(text, DropsNear(level, far, Items::feather) >= 20 && DropsNear(level, far, Items::feather) <= 30 && DropsNear(level, far, Items::porkchop) == 0);
        Check("its egg works", EggWorks<Moa>(p, s_start.offset(12, -1, -6)));
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::saddle)));
        p->interactOn(show[0], hand);
        Check("a wild one takes no saddle", !show[0]->hasSaddle() && p->getItemInHand(hand)->getItem() == Items::saddle);
        int before = CountMobs(level, s_moaType, false, false);
        SpawnMoas(level, s_start.x + 8, s_start.z + 16);
        const int group = CountMobs(level, s_moaType, false, false) - before;
        snprintf(text, sizeof(text), "a group on the grass: %d", group);
        Check(text, group >= 1 && group <= 3);
        faller.reset(new Moa(level));
        faller->moveTo(s_start.x + 3.5, s_start.y + 20, s_start.z + 14.5, 90.0f, 0.0f);
        level->addEntity(faller);
        fromX = walker->mX, fromZ = walker->mZ;
        walker->hurt(DamageSource::GENERIC, 1.0f);
        walker->setLastHurtByMob(p);
    }
    if (t > 210 && t < 500)
    {
        fastest = std::min(fastest, faller->mYd);
        walked = std::max(walked, sqrt((walker->mX - fromX) * (walker->mX - fromX) + (walker->mZ - fromZ) * (walker->mZ - fromZ)));
    }
    if (t == 240)
    {
        
        int colours = 0;
        MultiPlayerLevel* seen = Minecraft::GetInstance()->mLevel;
        for (size_t i = 0; i < seen->mEntities.size(); ++i)
            if (Moa* moa = dynamic_cast<Moa*>(seen->mEntities[i].get()))
                colours |= 1 << moa->Colour();
        Check("the player's game sees all three colours", colours == 7);
    }
    if (t == 500)
    {
        snprintf(text, sizeof(text), "it glides: fastest %.2f, health %.0f", fastest, faller->getHealth());
        Check(text, fastest < -0.05 && fastest >= -0.19 && faller->getHealth() == 35.0f && faller->mOnGround);
        snprintf(text, sizeof(text), "hurt it runs: %.1f blocks", walked);
        Check(text, walked > 3.0);
        Log("moa test done");
    }
}
void TestMoaKept(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    static int moas = 0, animals = 0;
    char text[96];
    if (t > 60 && t <= 160) // the mod's own spawner, over and over: one tick it fills the place, the next it is emptied
    {
        for (int i = 0; t % 2 == 0 && i < 40; ++i)
            SpawnAnimals();
        for (size_t i = 0; i < p->mLevel->mEntities.size(); ++i)
            if (Animal* animal = dynamic_cast<Animal*>(p->mLevel->mEntities[i].get()))
            {
                if (t % 2 != 0)
                    animal->remove();
                else if (!animal->mRemoved)
                    ++animals, moas += animal->GetType() == s_moaType;
            }
    }
    if (t == 160)
    {
        snprintf(text, sizeof(text), "moas come by themselves: %d of %d animals", moas, animals);
        Check(text, moas > 0 && moas * 4 < animals);
        Log("moa test done");
    }
    if (t != 60)
        return;
    int kept = 0;
    for (size_t i = 0; i < p->mLevel->mEntities.size(); ++i)
        if (Moa* moa = dynamic_cast<Moa*>(p->mLevel->mEntities[i].get()))
            kept += moa->Colour() == 2 && moa->getHealth() >= 17.0f && moa->getHealth() < 20.0f;
    snprintf(text, sizeof(text), "the black moa is kept: %d", kept);
    Check(text, kept == 1);
}

// AETHER_TEST=o: the incubator with its screen, a moa from egg to saddle, and all eight jumps.
// AETHER_TEST=q on the same save: the moas and the half-done egg are kept.
BlockPos s_incubatorAt;
double s_peak = 0.0;
int s_jumpsLeft = -1;
void MoaFrame(void*) // the player's side, on its own thread
{
    static int step = 0, clicks = 0;
    const int t = s_worldTicks;
    Minecraft* game = Minecraft::GetInstance();
    const boost::shared_ptr<MultiplayerLocalPlayer> me = game->mLocalPlayers[0];
    if (me == 0 || t < 215 || s_incubatorAt.y == 0)
        return;
    if (step == 0)
    {
        AbstractContainerMenu* menu = me->mContainerMenu;
        const bool open = dynamic_cast<IncubatorMenu*>(menu) != 0;
        if (clicks == 0 || !open)
            Check("the incubator's screen opens", open);
        step = open ? 0 : -1;
        if (open && clicks < 4 && t >= 215 + clicks * 4) // shift-click the hotbar's first four, no faster than a player
            game->mGameModes[0]->handleInventoryMouseClick(menu->m_containerId, 30 + clicks++, 0, ClickType::eClickType_QuickMove, me);
        if (!open || t < 232)
            return;
        step = 1;
        Check("the player's side puts eggs and torches in, nothing else", menu->getSlot(0)->getItem()->getItem() == s_moaEggs[2]
              && menu->getSlot(1)->getItem()->getItem() == Item::byBlock(s_torch) && !menu->getSlot(32)->getItem()->isEmpty()
              && !menu->getSlot(33)->getItem()->isEmpty() && menu->getSlot(2)->getItem()->isEmpty());
    }
    if (step == 1 && t >= 242)
    {
        step = 2;
        Check("the player's game sees it lit", game->mLevel->getBlockState(s_incubatorAt)->getValue(s_incubatorLit));
        Check("and the screen gets its progress", me->mContainerMenu->getSlot(0)->mContainer->getContainerData(2) > 0
              && me->mContainerMenu->getSlot(0)->mContainer->getContainerData(3) == 1000);
    }
    if (step == 2 && t >= 380)
        step = 3, s_host->sendKey(0x20, 1);
    if (Moa* moa = dynamic_cast<Moa*>(me->getRootVehicle().get()))
        s_peak = std::max(s_peak, moa->mY - s_start.y), s_jumpsLeft = moa->m_jumps;
    if (step == 3 && t >= 500)
        step = 4, s_host->sendKey(0x20, 0);
}
void TestMoaRaised(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    Level* level = p->mLevel;
    const InteractionHand::EInteractionHand hand = InteractionHand::eInteractionHand_MainHand;
    static boost::shared_ptr<Moa> pet;
    static boost::shared_ptr<Incubator> incubator;
    static float health = 0.0f;
    static double glide = 0.0;
    char text[160];
    if (t == 40)
        p->changeDimension(HOST_ID);
    if (t > 60 && t < 159 && p->mDimension == HOST_ID && ClientWorld() == HOST_ID)
        s_worldTicks = 159;
    if (t == 160)
    {
        level->setDayTime(3000);
        s_start = BlockPos((int)p->mX, 110, (int)p->mZ);
        s_incubatorAt = s_start.offset(2, 0, 3);
        for (int x = -8; x <= 8; ++x)
            for (int z = -8; z <= 10; ++z)
                for (int y = -1; y < 60; ++y)
                    if (y < 6 || level->getBlock(s_start.offset(x, y, z)) != Blocks::air)
                        Put(level, s_start.offset(x, y, z), y < 0 ? s_grass : Blocks::air);
        Put(level, s_incubatorAt, s_incubator);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
    }
    if (t == 200)
    {
        p->setGameMode(GameType::SURVIVAL);
        incubator = boost::dynamic_pointer_cast<Incubator>(level->getBlockEntity(s_incubatorAt));
        Check("an incubator placed is one", incubator != 0 && incubator->GetType() == s_incubatorType);
        const not_null_ptr<ItemInstance> egg(new ItemInstance(s_moaEggs[2], 2)), torch(new ItemInstance(Item::byBlock(s_torch), 3)),
            ore(new ItemInstance(Item::byBlock(Blocks::iron_ore), 4)), coal(new ItemInstance(Items::coal, 5));
        Check("hoppers bring eggs and torches, and take nothing",
              incubator->canPlaceItemThroughFace(0, egg, Direction::NORTH) && incubator->canPlaceItemThroughFace(1, torch, Direction::UP)
              && !incubator->canPlaceItemThroughFace(0, torch, Direction::NORTH) && !incubator->canPlaceItemThroughFace(1, coal, Direction::UP)
              && !incubator->canTakeItemThroughFace(0, egg, Direction::DOWN) && incubator->getSlotsForFace(Direction::NORTH)[0] == 0
              && incubator->getSlotsForFace(Direction::DOWN)[0] == 1);
        Check("a furnace burns no torches", !FurnaceBlockEntity::isFuel(torch));
        std::vector<Recipe*>* recipes = Recipes::getInstance()->getRecipes(Recipes::eRecipeCategory_Crafting);
        int found = 0;
        for (size_t i = 0; i < recipes->size(); ++i)
            found += (*recipes)[i]->getResultItem() != 0 && (*recipes)[i]->getResultItem()->getItem() == Item::byBlock(s_incubator);
        Check("there is a recipe for the incubator", found == 1);
        p->mInventory->setItem(0, egg);
        p->mInventory->setItem(1, torch);
        p->mInventory->setItem(2, ore);
        p->mInventory->setItem(3, coal);
        s_incubator->use(level, s_incubatorAt, level->getBlockState(s_incubatorAt), p, hand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        Check("the host opens its menu", dynamic_cast<IncubatorMenu*>(p->mContainerMenu) != 0);
    }
    if (t == 238)
    {
        snprintf(text, sizeof(text), "the host has %d eggs and %d torches in it, %d ore and %d coal left", incubator->getItem(0)->getCount(),
                 incubator->getItem(1)->getCount(), p->mInventory->getItem(2)->getCount(), p->mInventory->getItem(3)->getCount());
        Check(text, incubator->getItem(0)->getCount() == 2 && incubator->getItem(1)->getCount() == 2 && p->mInventory->getItem(0)->isEmpty()
              && p->mInventory->getItem(1)->isEmpty() && p->mInventory->getItem(2)->getCount() == 4 && p->mInventory->getItem(3)->getCount() == 5);
        Check("it is lit", incubator->isLit() && level->getBlockState(s_incubatorAt)->getValue(s_incubatorLit));
        incubator->mCookingProgress = 500; // half way, for the picture
    }
    if (t == 285)
    {
        snprintf(text, sizeof(text), "it goes up one a tick: %d", incubator->mCookingProgress);
        Check(text, incubator->mCookingProgress >= 546 && incubator->mCookingProgress <= 548);
        incubator->mCookingProgress = 990;
        incubator->mLitTime = 5; // the second torch has to take over
    }
    if (t == 300)
    {
        for (size_t i = 0; pet == 0 && i < level->mEntities.size(); ++i)
            if (dynamic_cast<Moa*>(level->mEntities[i].get()) != 0 && static_cast<Moa*>(level->mEntities[i].get())->isBaby())
                pet = boost::static_pointer_cast<Moa>(level->mEntities[i]);
        Check("a black baby moa hatches, hungry", pet != 0 && pet->Colour() == 2 && pet->Is(MOA_GROWN) && pet->Is(MOA_HUNGRY));
        if (pet == 0)
            return;
        snprintf(text, sizeof(text), "it is %.2f x %.2f; %d egg and %d torch left", pet->mBbWidth, pet->mBbHeight,
                 incubator->getItem(0)->getCount(), incubator->getItem(1)->getCount());
        Check(text, pet->mBbHeight < 1.1f && pet->mBbWidth == 0.9f && incubator->getItem(0)->getCount() == 1 && incubator->getItem(1)->getCount() == 1);
        p->closeContainer();
        p->mInventory->setItem(0, not_null_ptr<ItemInstance>(new ItemInstance(Items::saddle)));
        p->mInventory->m_selected = 0;
        p->interactOn(pet, hand);
        Check("a baby takes no saddle", !pet->hasSaddle() && p->getItemInHand(hand)->getCount() == 1);
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Moa::Food(), 5)));
        std::string ages;
        for (int i = 0; i < 3; ++i)
        {
            p->interactOn(pet, hand);
            p->interactOn(pet, hand); // not hungry now: must do nothing
            snprintf(text, sizeof(text), " %d", pet->getAge());
            ages += text;
            for (int k = 0; k < 5; ++k)
                pet->aiStep(); // must not grow by itself
            pet->Set(MOA_HUNGRY, pet->isBaby());
        }
        Check(("fed three times it grows up:" + ages).c_str(), ages == " -16000 -8000 0" && !pet->isBaby() && pet->mBbHeight == 2.15f
              && p->getItemInHand(hand)->getCount() == 2);
        pet->setHealth(20.0f);
        p->interactOn(pet, hand);
        Check("a berry heals a grown one by 5", pet->getHealth() == 25.0f && p->getItemInHand(hand)->getCount() == 1);
        p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::saddle)));
        p->interactOn(pet, hand);
        Check("grown and tame it takes the saddle", pet->hasSaddle() && p->getItemInHand(hand)->isEmpty());
        boost::shared_ptr<Phyg> others[] = {boost::shared_ptr<Phyg>(new Phyg(level)), boost::shared_ptr<Phyg>(new FlyingCow(level))};
        for (int i = 0; i < 2; ++i)
        {
            others[i]->moveTo(p->mX, p->mY, p->mZ, 0.0f, 0.0f);
            p->setItemInHand(hand, not_null_ptr<ItemInstance>(new ItemInstance(Items::saddle)));
            p->interactOn(others[i], hand);
            Check(i == 0 ? "a phyg takes a saddle by hand" : "a flying cow takes a saddle by hand",
                  others[i]->hasSaddle() && p->getItemInHand(hand)->isEmpty());
        }
        pet->m_eggTime = 1;
        pet->tick();
        snprintf(text, sizeof(text), "it lays an egg of its colour: %d", DropsNear(level, BlockPos((int)pet->mX, 0, (int)pet->mZ), s_moaEggs[2]));
        Check(text, DropsNear(level, BlockPos((int)pet->mX, 0, (int)pet->mZ), s_moaEggs[2]) == 1 && pet->m_eggTime >= 6000);
        const BlockPos far = s_start.offset(-5, -1, -5);
        int before = CountMobs(level, s_moaType, false, false);
        s_moaEggs[1]->useOn(p, level, far, hand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        const int survival = CountMobs(level, s_moaType, false, false) - before;
        p->setGameMode(GameType::CREATIVE);
        s_moaEggs[1]->useOn(p, level, far, hand, Direction::UP, 0.5f, 1.0f, 0.5f, false);
        Check("an egg hatches by hand only in creative", survival == 0 && CountMobs(level, s_moaType, false, false) == before + 1);
        p->setGameMode(GameType::SURVIVAL);
    }
    if (t == 340 && pet != 0)
    {
        pet->moveTo(s_start.x + 0.5, s_start.y, s_start.z - 1.5, 0.0f, 0.0f);
        p->interactOn(pet, hand);
        health = p->getHealth();
    }
    if (t == 370 && pet != 0)
        Check("the player rides it", p->getRootVehicle() == pet);
    if (t == 560 && pet != 0)
        glide = pet->mY;
    if (t == 620 && pet != 0)
    {
        snprintf(text, sizeof(text), "eight jumps in the air, up %.1f blocks, %d left", s_peak, s_jumpsLeft);
        Check(text, s_peak > 38.0 && s_peak < 50.0 && s_jumpsLeft == 0);
        snprintf(text, sizeof(text), "still riding and not kicked, gliding down %.1f blocks in 3 seconds", glide - pet->mY);
        Check(text, glide - pet->mY > 5.0 && glide - pet->mY < 7.0 && p->getRootVehicle() == pet && p->mConnection != 0 && !p->mConnection->mConnectionClosed && p->getHealth() == health);
        p->stopRiding();
        pet->moveTo(s_start.x + 0.5, s_start.y, s_start.z - 1.5, 0.0f, 0.0f);
        Go(p, s_start.x + 0.5, s_start.y, s_start.z + 0.5, 0.0f);
        incubator->mCookingProgress = 300;
        incubator->mItems[1] = not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(s_torch), 2));
    }
    if (t == 640)
        Log("moa test done");
}
void TestMoaRaisedKept(const boost::shared_ptr<ServerPlayer>& p, int t)
{
    static boost::shared_ptr<Incubator> incubator;
    static int before = 0;
    char text[128];
    Level* level = p->mLevel;
    if (t == 60)
    {
        int saddled = 0, white = 0;
        for (size_t i = 0; i < level->mEntities.size(); ++i)
            if (Moa* moa = dynamic_cast<Moa*>(level->mEntities[i].get()))
            {
                saddled += moa->Is(MOA_GROWN) && moa->hasSaddle() && moa->Colour() == 2 && !moa->isBaby();
                white += moa->Is(MOA_GROWN) && !moa->hasSaddle() && moa->Colour() == 1;
            }
        snprintf(text, sizeof(text), "the saddled black moa and the white one are kept: %d %d", saddled, white);
        Check(text, saddled == 1 && white == 1);
        for (size_t i = 0; incubator == 0 && i < level->mBlockEntities.size(); ++i)
            incubator = boost::dynamic_pointer_cast<Incubator>(level->mBlockEntities[i]);
        Check("the incubator is kept", incubator != 0 && incubator->getItem(0)->getCount() == 1 && incubator->mCookingTotalTime == 1000);
        before = incubator != 0 ? incubator->mCookingProgress : 0;
    }
    if (t == 100 && incubator != 0)
    {
        snprintf(text, sizeof(text), "its egg goes on: %d, then %d", before, incubator->mCookingProgress);
        Check(text, before > 300 && incubator->mCookingProgress == before + 40);
        incubator->mCookingProgress = 990;
    }
    if (t == 120)
    {
        Check("and hatches", CountMobs(level, s_moaType, true, false) == 1);
        const BlockPos at = incubator->getBlockPos();
        incubator->mItems[1] = not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(s_torch), 2));
        level->removeBlock(at);
        Check("broken, it drops what is in it", DropsNear(level, at, Item::byBlock(s_torch)) == 2 && level->getBlockEntity(at) == 0);
        Log("moa test done");
    }
}
