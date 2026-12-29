// Bronze dungeons, their blocks and chests, large clouds and the sentry (BronzeProcessorSettings, TrappedBlock and
// Sentry.java and the bronze loot tables, LGPL-3.0). Where they go is in AetherDungeon.hpp. Part of Aether.cpp.

Block *s_carved, *s_sentryStone, *s_trappedCarved, *s_trappedSentry, *s_mossy;
Block *s_lockedCarved, *s_lockedSentry, *s_bossDoorway; // the boss room's, from AetherSlider.inc
void PlaceSlider(Level* level, const BlockPos& corner);
void LockChest(ChestBlockEntity* chest);
unsigned long long s_sentryType = 0;

bool IsDungeon(Block* block)
{
    return block == s_carved || block == s_sentryStone || block == s_trappedCarved || block == s_trappedSentry
           || block == s_lockedCarved || block == s_lockedSentry;
}

// Asleep until a player has been close for a second; then it hops at them and blows up.
class Sentry : public Slime
{
public:
    explicit Sentry(Level* level) : Slime(level), m_spotted(0) { setSize(2, true); }
    using Slime::setSize;
    virtual void setSize(int, bool heal) // there is one size
    {
        Slime::setSize(2, false);
        getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(10.0);
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.6);
        mExperienceReward = 5;
        if (heal)
            setHealth(getMaxHealth());
    }
    virtual unsigned long long GetType() { return s_sentryType; }
    // The host and every player's game work this out for themselves, so it needs no message.
    bool Awake() const { return m_spotted > 24; }
    virtual void tick()
    {
        if (!mLevel->getNearestPlayer(mX, mY, mZ, 8.0, true, -1.0))
            m_spotted = 0;
        else if (!Awake())
            ++m_spotted;
        Slime::tick();
    }
    virtual bool isImmobile() { return !Awake() || Slime::isImmobile(); }
    virtual void remove() { Entity::remove(); } // does not split
    virtual void dealDamage(boost::shared_ptr<LivingEntity> entity)
    {
        if (mLevel->mIsClientSide || !Awake() || !isAlive() || mTickCount <= 20 || distanceToSqr(entity) >= 1.5 || !canSee(entity))
            return;
        EntityDamageSource* source = DamageSource::CreateMobAttack(boost::static_pointer_cast<Mob>(shared_from_this()));
        const bool hurt = entity->hurt(source, 1.0f);
        delete source;
        if (!hurt)
            return;
        entity->push(0.3, 0.4, 0.3);
        mLevel->explode(shared_from_this(), mX, mY, mZ, 1.0f, false,
                        mLevel->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING), false, false, false, 1.0f);
        remove();
    }
    virtual void dropAllDeathLoot(bool, int looting, const DamageSource*)
    {
        spawnAtLocation(Item::byBlock(mRandom->nextInt(5) == 0 ? s_sentryStone : s_carved), 1 + mRandom->nextInt(looting + 1));
    }
    virtual bool checkSpawnRules() { return true; }
    virtual const ParticleType* getParticleType() { return PARTICLE_SMOKE; }

private:
    int m_spotted;
};

class SentryRenderer : public MobRenderer
{
public:
    explicit SentryRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new SlimeModel(0), 0.3f) {}
    using MobRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>& entity)
    {
        BindPicture(this, static_cast<Sentry*>(entity.get())->Awake() ? "entity/sentry/sentry_lit.png" : "entity/sentry/sentry.png");
        return true;
    }
    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>&) { return 0; }
    virtual void scale(boost::shared_ptr<LivingEntity>&, float) { GlStateManager::scalef(1.758f, 1.758f, 1.758f); }
};

class DungeonBlock : public PlainBlock
{
public:
    DungeonBlock(const char* sprite, float light) : PlainBlock(Material::STONE, sprite, 0.5f, SoundType::STONE)
    {
        setExplodeable(10.0f);
        setLightEmission(light);
    }
};

// Looks like the stone around it. A player who steps on it gets a sentry in front of them.
class TrappedStone : public DungeonBlock
{
public:
    TrappedStone(const char* sprite, float light, Block** plain) : DungeonBlock(sprite, light), m_plain(plain) {}
    virtual Item* getResource(const BlockState*, Random*, int) { return Item::byBlock(*m_plain); }
    virtual void stepOn(Level* level, const BlockPos& pos, boost::shared_ptr<Entity> entity)
    {
        if (level->mIsClientSide || !Entity::instanceof(entity, EntityType::PLAYER))
            return;
        level->setBlock(pos, (*m_plain)->defaultBlockState(), UPDATE_ALL, false);
        const float turn = entity->mYRot * 0.017453292f;
        BlockPos at = pos.above();
        for (int far = 1; far <= 3; ++far)
        {
            const BlockPos next(Mth::floor(pos.x + 0.5 - sinf(turn) * far), pos.y + 1, Mth::floor(pos.z + 0.5 + cosf(turn) * far));
            if (!level->isEmptyBlock(next))
                break;
            at = next;
        }
        boost::shared_ptr<Sentry> sentry(new Sentry(level));
        sentry->moveTo(at.x + 0.5, at.y, at.z + 0.5, entity->mYRot + 180.0f, 0.0f);
        level->addEntity(sentry);
        level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::STONE_PRESSUREPLATE_CLICK_ON, SoundSource::eSoundSource_Blocks,
                         0.5f, level->mRandom->nextFloat() * 0.1f + 0.9f, 16.0f);
    }

private:
    Block** m_plain;
};

void* MakeCarved(int) { return s_carved = new DungeonBlock("carved_stone", 0.0f); }
void* MakeSentryStone(int) { return s_sentryStone = new DungeonBlock("sentry_stone", 11 / 15.0f); }
void* MakeTrappedCarved(int) { return s_trappedCarved = new TrappedStone("carved_stone", 0.0f, &s_carved); }
void* MakeTrappedSentry(int) { return s_trappedSentry = new TrappedStone("sentry_stone", 11 / 15.0f, &s_sentryStone); }
void* MakeMossy(int) { return s_mossy = new PlainBlock(Material::STONE, "mossy_holystone", 0.5f, SoundType::STONE); }
void* MakeSentryEgg(int) { return (new SpawnEgg<Sentry>())->setIconName(s_itemSprites["sentry_spawn_egg"]); }

void RegisterStructures(const PcNativeRegister* reg)
{
    static const char* const textures[] = {
        "blocks/dungeon/carved_stone", "blocks/dungeon/sentry_stone", "blocks/ground/mossy_holystone"};
    for (int i = 0; i < 3; ++i)
        AddPicture(reg, PC_NATIVE_ATLAS_BLOCKS, textures[i]);
    reg->addBlock("carved_stone", "Carved Stone", PC_NATIVE_TAB_BUILDING, MakeCarved);
    reg->addBlock("sentry_stone", "Sentry Stone", PC_NATIVE_TAB_BUILDING, MakeSentryStone);
    reg->addBlock("trapped_carved_stone", "Trapped Carved Stone", PC_NATIVE_TAB_BUILDING, MakeTrappedCarved);
    reg->addBlock("trapped_sentry_stone", "Trapped Sentry Stone", PC_NATIVE_TAB_BUILDING, MakeTrappedSentry);
    reg->addBlock("mossy_holystone", "Mossy Holystone", PC_NATIVE_TAB_BUILDING, MakeMossy);
    AddMob<Sentry>(reg, "sentry", "sentry_spawn_egg", "Sentry Spawn Egg", s_sentryType, EntityType::SLIME,
                   MakeRenderer<SentryRenderer>, MakeSentryEgg);
}

// ---- chests. Things this port does not have yet are left out of the Aether's lists.

struct Loot
{
    Item* item;
    int weight, least, most;
};

template <int N> void Fill(ChestBlockEntity* chest, Random& random, int rolls, const Loot (&loot)[N])
{
    int total = 0;
    for (int i = 0; i < N; ++i)
        total += loot[i].weight;
    for (; rolls > 0; --rolls)
    {
        int i = 0;
        for (int roll = random.nextInt(total); roll >= loot[i].weight; ++i)
            roll -= loot[i].weight;
        const int slot = random.nextInt(27);
        if (chest->getItem(slot)->isEmpty())
            chest->setItem(slot, not_null_ptr<ItemInstance>(
                                     new ItemInstance(loot[i].item, loot[i].least + random.nextInt(loot[i].most - loot[i].least + 1))));
    }
}

void PlaceLootChest(Level* level, Random& random, const BlockPos& pos, bool reward)
{
    level->setBlock(pos, Blocks::chest->defaultBlockState(), Block::UPDATE_CLIENTS, false);
    ChestBlockEntity* chest = dynamic_cast<ChestBlockEntity*>(level->getBlockEntity(pos).get());
    if (chest == 0)
        return;
    Item *torch = Item::byBlock(s_torch), *planks = Item::byBlock(s_planks), *skyroot = s_tools[SKYROOT][PICKAXE];
    if (reward)
    {
        LockChest(chest);
        const Loot good[] = {{s_zaniteGemstone, 3, 1, 2}, {s_goldenAmber, 3, 1, 1}, {Items::saddle, 1, 1, 1},
                             {Item::byBlock(s_sentryStone), 1, 1, 1}, {Item::byBlock(s_carved), 1, 1, 1}};
        const Loot more[] = {{Items::arrow, 2, 1, 1}, {Item::byBlock(s_sentryStone), 1, 1, 1}};
        Fill(chest, random, 3 + random.nextInt(3), good);
        Fill(chest, random, 4 + random.nextInt(12), more);
        return;
    }
    const int kind = random.nextInt(10);
    if (kind < 8)
    {
        const Loot tool[] = {{s_tools[ZANITE][PICKAXE], 4, 1, 1}, {s_tools[ZANITE][AXE], 3, 1, 1}, {s_tools[ZANITE][SWORD], 3, 1, 1},
                             {s_tools[ZANITE][SHOVEL], 1, 1, 1}, {s_tools[ZANITE][HOE], 1, 1, 1}};
        const Loot good[] = {{skyroot, 2, 1, 1}, {s_goldenAmber, 2, 1, 1}, {s_zaniteGemstone, 2, 1, 1},
                             {s_tools[HOLYSTONE][PICKAXE], 1, 1, 1}, {Item::byBlock(s_icestone), 1, 1, 5},
                             {s_ambrosiumShard, 1, 1, 4}, {torch, 1, 2, 10}};
        const Loot more[] = {{s_ambrosiumShard, 6, 1, 4}, {torch, 5, 2, 10}, {Items::flint, 3, 1, 1}, {Items::feather, 2, 1, 1},
                             {Items::string, 2, 1, 1}, {Items::arrow, 2, 2, 10}, {planks, 2, 1, 3}};
        Fill(chest, random, 1, tool);
        Fill(chest, random, 2 + random.nextInt(5), good);
        Fill(chest, random, 1 + random.nextInt(4), more);
    }
    else if (kind == 8)
    {
        const Loot disc[] = {{Items::recordCat, 1, 1, 1}};
        const Loot more[] = {{s_ambrosiumShard, 4, 3, 8}, {torch, 4, 2, 16}, {Items::flint, 3, 1, 3}, {s_zaniteGemstone, 2, 1, 1},
                             {skyroot, 2, 1, 1}};
        Fill(chest, random, 1, disc);
        Fill(chest, random, 3 + random.nextInt(8), more);
    }
    else
    {
        const Loot trash[] = {{s_ambrosiumShard, 6, 1, 3}, {torch, 5, 2, 8}, {Items::flint, 3, 1, 1}, {Items::feather, 2, 1, 1},
                              {Items::string, 2, 1, 1}, {s_zaniteGemstone, 2, 1, 1}, {planks, 2, 1, 3}, {skyroot, 1, 1, 1}};
        Fill(chest, random, 2 + random.nextInt(5), trash);
    }
}

// ---- into the world: long, so like the small clouds each chunk takes its own part

class Structures
{
public:
    struct Region
    {
        AetherDungeon::Layout dungeon;
        AetherDungeon::Box bounds;
        std::vector<AetherDungeon::Spot> cloud;
    };

    Structures(long long seed, const AetherTerrain::Noise& noise) : m_seed(seed), m_noise(noise) {}

    const Region& region(int x, int z)
    {
        const std::pair<int, int> key(x, z);
        std::map<std::pair<int, int>, Region>::iterator found = m_regions.find(key);
        if (found != m_regions.end())
            return found->second;
        if (m_regions.size() >= 256) // a big world has thousands
            m_regions.clear();
        Region& made = m_regions[key];
        made.dungeon.build(m_noise, m_seed, x, z);
        AetherDungeon::LargeCloud(m_seed, x, z, &made.cloud);
        made.bounds = made.dungeon.bounds();
        return made;
    }

    void place(int chunkX, int chunkZ, const bool ground[16][16][128], ChunkPrimer* primer)
    {
        const int blockX = chunkX * 16, blockZ = chunkZ * 16;
        for (int rx = first(chunkX); rx <= last(chunkX); ++rx)
            for (int rz = first(chunkZ); rz <= last(chunkZ); ++rz)
            {
                const Region& r = region(rx, rz);
                for (size_t i = 0; i < r.cloud.size(); ++i)
                {
                    const int x = r.cloud[i].x - blockX, y = r.cloud[i].y, z = r.cloud[i].z - blockZ;
                    if (x >= 0 && x < 16 && z >= 0 && z < 16 && !ground[x][z][y]
                        && primer->getState(x, y, z)->getBlock() == Blocks::air)
                        primer->setState(x, y, z, s_coldCloud->defaultBlockState());
                }
                const AetherDungeon::Box& b = r.bounds;
                if (!r.dungeon.found() || b.x0 > blockX + 15 || b.x1 < blockX || b.z0 > blockZ + 15 || b.z1 < blockZ)
                    continue;
                for (int x = 0; x < 16; ++x)
                    for (int z = 0; z < 16; ++z)
                        for (int y = b.y0; y <= b.y1; ++y)
                        {
                            const BlockPos at(blockX + x, y, blockZ + z);
                            const bool solid = y < AetherTerrain::HEIGHT && ground[x][z][y];
                            if (Block* block = blockFor(r.dungeon, r.dungeon.at(at.x, y, at.z, solid), at))
                                primer->setState(x, y, z, block->defaultBlockState());
                        }
            }
    }

    void placeChests(Level* level, Random& random, int chunkX, int chunkZ)
    {
        for (int rx = first(chunkX); rx <= last(chunkX); ++rx)
            for (int rz = first(chunkZ); rz <= last(chunkZ); ++rz)
            {
                const AetherDungeon::Layout& dungeon = region(rx, rz).dungeon;
                const std::vector<AetherDungeon::Spot> chests = dungeon.chests();
                for (size_t i = 0; i < chests.size(); ++i)
                    if (AetherDungeon::FloorDiv(chests[i].x, 16) == chunkX && AetherDungeon::FloorDiv(chests[i].z, 16) == chunkZ)
                    {
                        PlaceLootChest(level, random, BlockPos(chests[i].x, chests[i].y, chests[i].z), i == 0);
                        const AetherDungeon::Box& room = dungeon.pieces[0].box; // it is one whole chunk
                        if (i == 0)
                            PlaceSlider(level, BlockPos(room.x0, room.y0, room.z0));
                    }
            }
    }

private:
    static int first(int chunk) { return AetherDungeon::FloorDiv(chunk - AetherDungeon::REACH + AetherDungeon::REGION - 1, AetherDungeon::REGION); }
    static int last(int chunk) { return AetherDungeon::FloorDiv(chunk + AetherDungeon::REACH, AetherDungeon::REGION); }

    Block* blockFor(const AetherDungeon::Layout& dungeon, AetherDungeon::Cell cell, const BlockPos& at) const
    {
        const int roll = AetherDungeon::Hash(m_seed, at.x, at.y, at.z) % 1000;
        const AetherDungeon::Box& room = dungeon.pieces[0].box;
        const bool boss = room.has(at.x, at.y, at.z);
        const int dx = at.x - room.x0, dz = at.z - room.z0;
        // the slider can break the four pillars of its room; nobody breaks the rest while it lives
        const bool pillar = (dx == 3 || dx == 12) && (dz == 3 || dz == 12) && at.y > room.y0 && at.y < room.y1;
        Block *carved = boss && !pillar ? s_lockedCarved : s_carved, *lit = boss && !pillar ? s_lockedSentry : s_sentryStone;
        switch (cell)
        {
        case AetherDungeon::AIR: return Blocks::air;
        case AetherDungeon::LIGHT: return lit;
        case AetherDungeon::ROCK: return roll < 200 ? s_mossy : s_holystone;
        case AetherDungeon::WALL: return roll < (boss ? 50 : 100) ? lit : carved;
        case AetherDungeon::FLOOR:
            return boss ? carved : roll < 130 ? s_trappedCarved : roll < 133 ? s_trappedSentry : s_carved;
        default: return 0;
        }
    }

    long long m_seed;
    const AetherTerrain::Noise& m_noise;
    std::map<std::pair<int, int>, Region> m_regions;
};
