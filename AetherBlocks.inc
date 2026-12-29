// The Aether's blocks and items (properties from AetherBlocks.java, LGPL-3.0). Part of Aether.cpp.

Block *s_grass, *s_dirt, *s_holystone, *s_quicksoil, *s_icestone;
Block *s_ambrosiumOre, *s_zaniteOre, *s_gravititeOre;
Block *s_coldCloud, *s_blueCloud, *s_goldenCloud;
Block *s_skyrootLog, *s_goldenLog;
Block *s_skyrootLeaves, *s_goldenLeaves, *s_crystalLeaves, *s_fruitLeaves;
Block *s_purpleFlower, *s_whiteFlower, *s_skyrootSapling, *s_goldenSapling;
Block *s_planks, *s_bricks, *s_zaniteBlock, *s_enchantedGravitite, *s_torch, *s_berryBush, *s_berryStem;
Item *s_ambrosiumShard, *s_zaniteGemstone, *s_skyrootStick, *s_goldenAmber, *s_blueBerry;

std::map<std::string, std::wstring> s_blockSprites, s_itemSprites;
const std::wstring& Sprite(const char* name) { return s_blockSprites[name]; }

bool IsSoil(Block* block) { return block == s_grass || block == s_dirt; }
bool IsHolystone(Block* block) { return block == s_holystone; }
bool UsedSkyrootPickaxe(not_null_ptr<ItemInstance> tool); // these two are in AetherTools.inc
bool UsedAmberAxe(not_null_ptr<ItemInstance> tool);
int Enchanted(not_null_ptr<ItemInstance> tool, Enchantment* with)
{
    return EnchantmentHelper::getItemEnchantmentLevel(with, tool);
}

class PlainBlock : public Block
{
public:
    PlainBlock(Material* material, const char* sprite, float hardness, const SoundType* sound) : Block(material)
    {
        DerivedInit();
        setIconName(Sprite(sprite));
        setDestroyTime(hardness);
        setSoundType(sound);
    }
};

class AetherGrass : public PlainBlock
{
public:
    AetherGrass() : PlainBlock(Material::GRASS, "aether_dirt", 0.2f, SoundType::GRASS)
    {
        const std::wstring& side = Sprite("aether_grass_side");
        setFaceTextures(Sprite("aether_dirt"), Sprite("aether_grass_top"), side, side, side, side);
        setTicking(true);
    }
    virtual Item* getResource(const BlockState*, Random*, int) { return Item::byBlock(s_dirt); }
    virtual void tick(Level* level, const BlockPos& pos, const BlockState*, Random* random)
    {
        if (level->mIsClientSide)
            return;
        if (!lit(level, pos))
        {
            level->setBlock(pos, s_dirt->defaultBlockState(), UPDATE_CLIENTS, false);
            return;
        }
        if (level->getRawBrightness(pos.above()) < 9)
            return;
        for (int i = 0; i < 4; ++i)
        {
            const BlockPos to = pos.offset(random->nextInt(3) - 1, random->nextInt(5) - 3, random->nextInt(3) - 1);
            if (level->hasChunkAt(to) && level->getBlock(to) == s_dirt && lit(level, to))
                level->setBlock(to, defaultBlockState(), UPDATE_CLIENTS, false);
        }
    }

private:
    static bool lit(Level* level, const BlockPos& pos)
    {
        const BlockState* above = level->getBlockState(pos.above());
        return level->getRawBrightness(pos.above()) >= 4 && above->getLightBlock() <= 2
               && !above->getMaterial()->isLiquid();
    }
};

class AetherOre : public OreBlock
{
public:
    AetherOre(const char* sprite, Item** drop, int minXp, int maxXp) : m_drop(drop), m_minXp(minXp), m_maxXp(maxXp)
    {
        setIconName(Sprite(sprite));
        setDestroyTime(3.0f);
        setSoundType(SoundType::STONE);
    }
    virtual Item* getResource(const BlockState*, Random*, int) { return m_drop ? *m_drop : Item::byBlock(this); }
    virtual void spawnResources(Level* level, const BlockPos& pos, const BlockState* state, float chance, int lootBonus)
    {
        Block::spawnResources(level, pos, state, chance, lootBonus);
        if (m_drop != 0)
            popExperience(level, pos, m_minXp + level->mRandom->nextInt(m_maxXp - m_minXp + 1));
    }
    // shortcut: skyroot tools double only what cannot be put back and mined again; the Aether marks blocks as natural.
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<BlockEntity> blockEntity, not_null_ptr<ItemInstance> tool)
    {
        const bool twice = this == s_ambrosiumOre && UsedSkyrootPickaxe(tool);
        const int fortune = Enchanted(tool, Enchantments::BLOCK_FORTUNE);
        OreBlock::playerDestroy(level, player, pos, state, blockEntity, tool);
        if (twice)
            Block::spawnResources(level, pos, state, 1.0f, fortune);
    }

private:
    Item** m_drop;
    int m_minXp, m_maxXp;
};

bool IsCloud(Block* block) { return block == s_coldCloud || block == s_blueCloud || block == s_goldenCloud; }

class Aercloud : public HalfTransparentBlock
{
public:
    Aercloud(const char* sprite, bool bouncy) : HalfTransparentBlock(Sprite(sprite), Material::ICE, false), m_bouncy(bouncy)
    {
        DerivedInit();
        setDestroyTime(0.3f);
        setSoundType(SoundType::CLOTH);
        setLightBlock(1);
    }
    virtual int getRenderLayer() { return 1; }
    virtual bool isCubeShaped(const BlockState*) { return false; }
    virtual bool isViewBlocking(const BlockState*) { return false; }
    virtual float getShadeBrightness(const BlockState*) { return 0.25f; }
    virtual void fallOn(Level*, const BlockPos&, boost::shared_ptr<Entity>, float) {}

    // You sink into a cloud slowly and stand on its floor; a cloud under another cloud is solid.
    virtual void addCollisionAABBs(const BlockState*, Level* level, const BlockPos& pos, const AABB* entityBox,
                                   std::vector<AABB*>* boxes, boost::shared_ptr<Entity> entity, bool)
    {
        if (m_bouncy)
            return;
        static const AABB* const floor = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 0.01, 1.0);
        static const AABB* const falling = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 0.9, 1.0);
        const bool covered = IsCloud(level->getBlock(pos.above()));
        addCollisionAABB(pos, entityBox, boxes,
                         covered ? FULL_BLOCK_SHAPE : entity && entity->mFallDistance > 2.5f ? falling : floor);
    }
    virtual void entityInside(Level*, const BlockPos&, const BlockState*, const boost::shared_ptr<Entity>& entity)
    {
        entity->mFallDistance = 0.0f;
        if (m_bouncy && !entity->isSneaking())
        {
            entity->mYd = 2.0;
            entity->mOnGround = false;
            return;
        }
        if (entity->mYd < 0.0)
            entity->mYd *= 0.005;
        if (eTYPE_DERIVED_FROM(EntityType::LIVING_ENTITY, entity->GetType()))
            entity->mOnGround = true;
    }

private:
    bool m_bouncy;
};

class AetherLog : public RotatedPillarBlock
{
public:
    AetherLog(const char* side, const char* top) : RotatedPillarBlock(Material::WOOD), m_top(Sprite(top))
    {
        DerivedInit();
        registerDefaultState(mStateDefinition->any()->setValue(gRotatedPillarBlockAxisProperty, Direction::Axis::Y));
        setIconName(Sprite(side));
        setDestroyTime(2.0f);
        setSoundType(SoundType::WOOD);
    }
    virtual Direction::Axis* getAxis(const BlockState* state) { return state->getValue(gRotatedPillarBlockAxisProperty); }
    virtual Item* getResource(const BlockState*, Random*, int) { return Item::byBlock(s_skyrootLog); }
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<BlockEntity> blockEntity, not_null_ptr<ItemInstance> tool)
    {
        int amber = this == s_goldenLog && UsedAmberAxe(tool) ? 1 + level->mRandom->nextInt(2) : 0;
        const int bonus = level->mRandom->nextInt(Enchanted(tool, Enchantments::BLOCK_FORTUNE) + 2) - 1;
        RotatedPillarBlock::playerDestroy(level, player, pos, state, blockEntity, tool);
        if (amber > 0 && !level->mIsClientSide)
            popResource(level, pos, not_null_ptr<ItemInstance>(
                                        new ItemInstance(s_goldenAmber, amber * (bonus > 0 ? bonus + 1 : 1))));
    }
    virtual void registerIcons(IconRegister* icons)
    {
        mIcon = icons->registerIcon(getIconName());
        mTopTexture = icons->registerIcon(m_top);
    }
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState*)
    {
        if (!level->hasChunksAt(pos.offset(-5, -5, -5), pos.offset(5, 5, 5)))
            return;
        for (int x = -4; x <= 4; ++x)
            for (int y = -4; y <= 4; ++y)
                for (int z = -4; z <= 4; ++z)
                {
                    const BlockPos at = pos.offset(x, y, z);
                    const BlockState* state = level->getBlockState(at);
                    if (state->getMaterial() == Material::LEAVES && !state->getValue(LeafBlock::CHECK_DECAY))
                        level->setBlock(at, state->setValue(LeafBlock::CHECK_DECAY, true), UPDATE_INVISIBLE, false);
                }
    }

private:
    std::wstring m_top;
};

class AetherLeaves : public LeafBlock
{
public:
    AetherLeaves(const char* sprite, Block** sapling) : m_sapling(sapling)
    {
        DerivedInit();
        registerDefaultState(mStateDefinition->any()->setValue(CHECK_DECAY, false)->setValue(DECAYABLE, true));
        setIconName(Sprite(sprite));
        mIgnoreSimilarity = true;
    }
    virtual BlockStateDefinition* createBlockStateDefinition()
    {
        static const Property* properties[2] = {CHECK_DECAY, DECAYABLE};
        return new BlockStateDefinition(this, properties, 2);
    }
    virtual const BlockState* getBlockState(int data)
    {
        return defaultBlockState()->setValue(DECAYABLE, (data & 4) == 0)->setValue(CHECK_DECAY, (data & 8) != 0);
    }
    virtual int convertBlockStateToLegacyData(const BlockState* state)
    {
        return (state->getValue(DECAYABLE) ? 0 : 4) | (state->getValue(CHECK_DECAY) ? 8 : 0);
    }
    virtual const BlockState* getStateForPlacement(Level*, const BlockPos&, const Direction*, float, float, float, int,
                                                   boost::shared_ptr<LivingEntity>)
    {
        return defaultBlockState()->setValue(DECAYABLE, false);
    }
    virtual int getColor() const { return 0xFFFFFF; }
    virtual int getColor(const BlockState*) { return 0xFFFFFF; }
    virtual int getColor(LevelSource*, const BlockPos&, int) { return 0xFFFFFF; }
    virtual int getColor(LevelSource*, const BlockPos&, const BlockState*) { return 0xFFFFFF; }
    virtual int getDescriptionId(int aux) { return Block::getDescriptionId(aux); }
    virtual PlanksBlock::Variant* getWoodVariantForData(int) { return PlanksBlock::Variant::OAK; }
    virtual int getWoodType(const BlockState*) { return 0; }
    virtual TextureAtlasSprite* getTexture(const Direction*, const BlockState*) { return mIcon; }
    virtual void registerIcons(IconRegister* icons) { mIcon = icons->registerIcon(getIconName()); }
    virtual not_null_ptr<ItemInstance> getSilkTouchItemInstance(const BlockState*)
    {
        return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(this)));
    }
    virtual int getSpawnResourcesAuxValue(const BlockState*) { return 0; }
    virtual Item* getResource(const BlockState*, Random*, int) { return Item::byBlock(*m_sapling); }
    virtual void spawnResources(Level* level, const BlockPos& pos, const BlockState* state, float chance, int lootBonus)
    {
        if (m_sapling != 0) // the crystal trees have none
            LeafBlock::spawnResources(level, pos, state, chance, lootBonus);
    }
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<BlockEntity> blockEntity, not_null_ptr<ItemInstance> tool)
    {
        if (!level->mIsClientSide && tool->getItem() == Items::shears)
            popResource(level, pos, getSilkTouchItemInstance(state));
        else
            Block::playerDestroy(level, player, pos, state, blockEntity, tool);
    }
    // The game's own leaves only know the game's own logs.
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random*)
    {
        if (level->mIsClientSide || !state->getValue(CHECK_DECAY) || !state->getValue(DECAYABLE)
            || !level->hasChunksAt(pos.offset(-7, -7, -7), pos.offset(7, 7, 7)))
            return;
        if (reachesLog(level, pos))
            level->setBlock(pos, state->setValue(CHECK_DECAY, false), UPDATE_INVISIBLE, false);
        else
            die(level, pos);
    }

private:
    static bool reachesLog(Level* level, const BlockPos& from)
    {
        const int R = 6, W = 2 * R + 1; // the Aether's leaves live up to 6 blocks from a log
        bool seen[W][W][W];
        memset(seen, 0, sizeof(seen));
        std::vector<BlockPos> edge(1, from), next;
        seen[R][R][R] = true;
        for (int step = 0; step < R; ++step, edge.swap(next), next.clear())
            for (size_t i = 0; i < edge.size(); ++i)
                for (size_t d = 0; d < Direction::VALUES.size(); ++d)
                {
                    const BlockPos at = edge[i].relative(Direction::VALUES[d]);
                    bool& known = seen[at.x - from.x + R][at.y - from.y + R][at.z - from.z + R];
                    if (known)
                        continue;
                    known = true;
                    Block* block = level->getBlock(at);
                    if (block == s_skyrootLog || block == s_goldenLog || block == Blocks::log || block == Blocks::log2)
                        return true;
                    if (block->mMaterial == Material::LEAVES)
                        next.push_back(at);
                }
        return false;
    }

    Block** m_sapling;
};

class AetherPlant : public Bush
{
public:
    explicit AetherPlant(const char* sprite) : m_item(s_itemSprites[sprite])
    {
        DerivedInit();
        setIconName(Sprite(sprite));
        setDestroyTime(0.0f);
        setSoundType(SoundType::GRASS);
    }
    virtual std::wstring getTileItemIconName() { return m_item; } // flat in the hand and the inventory

private:
    std::wstring m_item;
};

bool PlaceSkyrootTree(Level* level, Random& random, const BlockPos& pos);
bool PlaceGoldenOak(Level* level, Random& random, const BlockPos& pos);

class AetherSapling : public AetherPlant, public BonemealableBlock
{
public:
    AetherSapling(const char* sprite, bool golden) : AetherPlant(sprite), m_golden(golden) {}
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
    {
        Bush::tick(level, pos, state, random);
        if (!level->mIsClientSide && level->getBlock(pos) == this && level->getRawBrightness(pos.above()) >= 9
            && random->nextInt(14) == 0)
            grow(level, pos, random);
    }
    virtual bool isValidBonemealTarget(Level*, const BlockPos&, const BlockState*, bool) { return true; }
    virtual bool isBonemealSuccess(Level*, Random* random, const BlockPos&, const BlockState*)
    {
        return random->nextFloat() < 0.225f; // 0.45, twice
    }
    virtual void performBonemeal(Level* level, Random* random, const BlockPos& pos, const BlockState*)
    {
        grow(level, pos, random);
    }

private:
    void grow(Level* level, const BlockPos& pos, Random* random)
    {
        level->setBlock(pos, Blocks::air->defaultBlockState(), UPDATE_INVISIBLE, false);
        if (!(m_golden ? PlaceGoldenOak(level, *random, pos) : PlaceSkyrootTree(level, *random, pos)))
            level->setBlock(pos, defaultBlockState(), UPDATE_INVISIBLE, false);
    }

    bool m_golden;
};

// Picked, a berry bush leaves its stem, which grows new berries.
class BerryBush : public AetherPlant
{
public:
    BerryBush() : AetherPlant("berry_bush") { setDestroyTime(0.2f); }
    virtual EBlockRenderShape getRenderShape(const BlockState*) { return BLOCK_RENDER_MODEL; }
    virtual const AABB* getShape(const BlockState*, LevelSource*, const BlockPos&) { return FULL_BLOCK_SHAPE; }
    virtual const AABB* getClipAABB(const BlockState*, LevelSource*, const BlockPos&) { return FULL_BLOCK_SHAPE; }
    virtual Item* getResource(const BlockState*, Random*, int) { return s_blueBerry; }
    virtual int getResourceCountForLootBonus(int fortune, Random* random)
    {
        return 1 + random->nextInt(3) + random->nextInt(fortune + 1);
    }
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<BlockEntity> blockEntity, not_null_ptr<ItemInstance> tool)
    {
        const bool silk = Enchanted(tool, Enchantments::SILK_TOUCH) > 0;
        if (silk && !level->mIsClientSide)
            popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(this))));
        else
            AetherPlant::playerDestroy(level, player, pos, state, blockEntity, tool);
        if (!silk && !level->mIsClientSide)
            level->setBlockAndUpdate(pos, s_berryStem->defaultBlockState());
    }
};

class BerryStem : public AetherPlant, public BonemealableBlock
{
public:
    BerryStem() : AetherPlant("berry_bush_stem") { setDestroyTime(0.2f); }
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
    {
        Bush::tick(level, pos, state, random);
        if (!level->mIsClientSide && level->getBlock(pos) == this && level->getRawBrightness(pos.above()) >= 9
            && random->nextInt(60) == 0)
            level->setBlockAndUpdate(pos, s_berryBush->defaultBlockState());
    }
    virtual bool isValidBonemealTarget(Level*, const BlockPos&, const BlockState*, bool) { return true; }
    virtual bool isBonemealSuccess(Level*, Random* random, const BlockPos&, const BlockState*)
    {
        return random->nextFloat() <= 0.45f;
    }
    virtual void performBonemeal(Level* level, Random*, const BlockPos& pos, const BlockState*)
    {
        level->setBlockAndUpdate(pos, s_berryBush->defaultBlockState());
    }
};

class AetherTorch : public TorchBlock
{
public:
    AetherTorch() : m_item(s_itemSprites["ambrosium_torch"])
    {
        setIconName(Sprite("ambrosium_torch"));
        setDestroyTime(0.0f);
        setLightEmission(0.9375f);
        setSoundType(SoundType::WOOD);
    }
    virtual std::wstring getTileItemIconName() { return m_item; }

private:
    std::wstring m_item;
};

// Grass, flowers and saplings of the game's own grow on the Aether's soil too.
bool (*s_mayPlaceOn)(Bush*, Level*, const BlockPos&, const BlockState*);
bool MayPlaceOn(Bush* self, Level* level, const BlockPos& pos, const BlockState* state)
{
    return IsSoil(state->getBlock()) || s_mayPlaceOn(self, level, pos, state);
}

bool (*s_canMine)(PickaxeItem*, const BlockState*);
bool CanMine(PickaxeItem* self, const BlockState* state)
{
    Block* block = state->getBlock();
    if (block == s_gravititeOre || block == s_enchantedGravitite)
        return self->mTier->getLevel() >= 2;
    if (block == s_zaniteOre || block == s_icestone || block == s_zaniteBlock)
        return self->mTier->getLevel() >= 1;
    return s_canMine(self, state);
}

void* MakeGrass(int) { return s_grass = new AetherGrass(); }
void* MakeDirt(int) { return s_dirt = new PlainBlock(Material::DIRT, "aether_dirt", 0.2f, SoundType::GRAVEL); }
void* MakeHolystone(int)
{
    return s_holystone = new PlainBlock(Material::STONE, "holystone", 0.5f, SoundType::STONE);
}
void* MakeQuicksoil(int)
{
    s_quicksoil = new PlainBlock(Material::SAND, "quicksoil", 0.5f, SoundType::SAND);
    // shortcut: the Aether has 1.1 and a speed limit in its movement code; 1.0 stays slippery and needs no limit.
    s_quicksoil->mFriction = 1.0f;
    return s_quicksoil;
}
void* MakeIcestone(int) { return s_icestone = new PlainBlock(Material::STONE, "icestone", 0.5f, SoundType::GLASS); }
void* MakeAmbrosiumOre(int) { return s_ambrosiumOre = new AetherOre("ambrosium_ore", &s_ambrosiumShard, 0, 2); }
void* MakeZaniteOre(int) { return s_zaniteOre = new AetherOre("zanite_ore", &s_zaniteGemstone, 3, 5); }
void* MakeGravititeOre(int) { return s_gravititeOre = new AetherOre("gravitite_ore", 0, 0, 0); }
void* MakeColdCloud(int) { return s_coldCloud = new Aercloud("cold_aercloud", false); }
void* MakeBlueCloud(int) { return s_blueCloud = new Aercloud("blue_aercloud", true); }
void* MakeGoldenCloud(int) { return s_goldenCloud = new Aercloud("golden_aercloud", false); }
void* MakeSkyrootLog(int) { return s_skyrootLog = new AetherLog("skyroot_log", "skyroot_log_top"); }
void* MakeGoldenLog(int) { return s_goldenLog = new AetherLog("golden_oak_log", "skyroot_log_top"); }
void* MakeSkyrootLeaves(int) { return s_skyrootLeaves = new AetherLeaves("skyroot_leaves", &s_skyrootSapling); }
void* MakeGoldenLeaves(int) { return s_goldenLeaves = new AetherLeaves("golden_oak_leaves", &s_goldenSapling); }
void* MakeCrystalLeaves(int) { return s_crystalLeaves = new AetherLeaves("crystal_leaves", 0); }
void* MakeFruitLeaves(int) { return s_fruitLeaves = new AetherLeaves("crystal_fruit_leaves", 0); }
void* MakePurpleFlower(int) { return s_purpleFlower = new AetherPlant("purple_flower"); }
void* MakeWhiteFlower(int) { return s_whiteFlower = new AetherPlant("white_flower"); }
void* MakeSkyrootSapling(int) { return s_skyrootSapling = new AetherSapling("skyroot_sapling", false); }
void* MakeGoldenSapling(int) { return s_goldenSapling = new AetherSapling("golden_oak_sapling", true); }
void* MakeShard(int) { return s_ambrosiumShard = (new Item())->setIconName(s_itemSprites["ambrosium_shard"]); }
void* MakeGemstone(int) { return s_zaniteGemstone = (new Item())->setIconName(s_itemSprites["zanite_gemstone"]); }

void* MakePlanks(int) { return s_planks = new PlainBlock(Material::WOOD, "skyroot_planks", 2.0f, SoundType::WOOD); }
void* MakeBricks(int) { return s_bricks = new PlainBlock(Material::STONE, "holystone_bricks", 2.0f, SoundType::STONE); }
void* MakeZaniteBlock(int)
{
    return s_zaniteBlock = new PlainBlock(Material::METAL, "zanite_block", 5.0f, SoundType::METAL);
}
void* MakeEnchantedGravitite(int)
{
    return s_enchantedGravitite = new PlainBlock(Material::METAL, "enchanted_gravitite", 5.0f, SoundType::METAL);
}
void* MakeTorch(int) { return s_torch = new AetherTorch(); }
void* MakeBerryBush(int) { return s_berryBush = new BerryBush(); }
void* MakeBerryStem(int) { return s_berryStem = new BerryStem(); }
void* MakeStick(int) { return s_skyrootStick = (new Item())->setIconName(s_itemSprites["skyroot_stick"]); }
void* MakeAmber(int) { return s_goldenAmber = (new Item())->setIconName(s_itemSprites["golden_amber"]); }
void* MakeBerry(int)
{
    FoodItem* berry = new FoodItem(2, 0.3f, false);
    berry->setIsFastFood();
    return s_blueBerry = berry->setIconName(s_itemSprites["blue_berry"]);
}

// file is a path in textures/ without ".png"; the sprite goes by the name at its end.
void AddPicture(const PcNativeRegister* reg, int atlas, const std::string& file)
{
    (atlas == PC_NATIVE_ATLAS_BLOCKS ? s_blockSprites : s_itemSprites)[file.substr(file.rfind('/') + 1)] = reg->addTexture(atlas, file.c_str());
}

void RegisterContent(const PcNativeRegister* reg)
{
    static const char* const blockTextures[] = {
        "blocks/ground/aether_grass_top", "blocks/ground/aether_grass_side", "blocks/ground/aether_dirt",
        "blocks/ground/holystone", "blocks/ground/quicksoil", "blocks/ground/icestone", "blocks/ores/ambrosium_ore",
        "blocks/ores/zanite_ore", "blocks/ores/gravitite_ore", "blocks/clouds/cold_aercloud", "blocks/clouds/blue_aercloud",
        "blocks/clouds/golden_aercloud", "blocks/trees/skyroot_log", "blocks/trees/skyroot_log_top",
        "blocks/trees/golden_oak_log", "blocks/trees/skyroot_leaves", "blocks/trees/golden_oak_leaves",
        "blocks/trees/crystal_leaves", "blocks/trees/crystal_fruit_leaves", "blocks/plants/purple_flower",
        "blocks/plants/white_flower", "blocks/trees/skyroot_sapling", "blocks/trees/golden_oak_sapling",
        "blocks/trees/skyroot_planks", "blocks/ground/holystone_bricks", "blocks/ores/zanite_block",
        "blocks/ores/enchanted_gravitite", "blocks/utility/ambrosium_torch", "blocks/plants/berry_bush",
        "blocks/plants/berry_bush_stem"};
    static const char* const itemTextures[] = {
        "blocks/plants/purple_flower", "blocks/plants/white_flower", "blocks/trees/skyroot_sapling",
        "blocks/trees/golden_oak_sapling", "items/materials/ambrosium_shard", "items/materials/zanite_gemstone",
        "blocks/utility/ambrosium_torch", "blocks/plants/berry_bush_stem", "items/materials/skyroot_stick",
        "items/materials/golden_amber", "items/food/blue_berry"};
    for (size_t i = 0; i < sizeof(blockTextures) / sizeof(blockTextures[0]); ++i)
        AddPicture(reg, PC_NATIVE_ATLAS_BLOCKS, blockTextures[i]);
    for (size_t i = 0; i < sizeof(itemTextures) / sizeof(itemTextures[0]); ++i)
        AddPicture(reg, PC_NATIVE_ATLAS_ITEMS, itemTextures[i]);

    static const struct
    {
        const char *name, *label;
        int tab;
        PcNativeMakeBlock make;
    } blocks[] = {
        {"aether_grass_block", "Aether Grass Block", PC_NATIVE_TAB_BUILDING, MakeGrass},
        {"aether_dirt", "Aether Dirt", PC_NATIVE_TAB_BUILDING, MakeDirt},
        {"holystone", "Holystone", PC_NATIVE_TAB_BUILDING, MakeHolystone},
        {"quicksoil", "Quicksoil", PC_NATIVE_TAB_BUILDING, MakeQuicksoil},
        {"icestone", "Icestone", PC_NATIVE_TAB_BUILDING, MakeIcestone},
        {"ambrosium_ore", "Ambrosium Ore", PC_NATIVE_TAB_BUILDING, MakeAmbrosiumOre},
        {"zanite_ore", "Zanite Ore", PC_NATIVE_TAB_BUILDING, MakeZaniteOre},
        {"gravitite_ore", "Gravitite Ore", PC_NATIVE_TAB_BUILDING, MakeGravititeOre},
        {"cold_aercloud", "Cold Aercloud", PC_NATIVE_TAB_BUILDING, MakeColdCloud},
        {"blue_aercloud", "Blue Aercloud", PC_NATIVE_TAB_BUILDING, MakeBlueCloud},
        {"golden_aercloud", "Golden Aercloud", PC_NATIVE_TAB_BUILDING, MakeGoldenCloud},
        {"skyroot_log", "Skyroot Log", PC_NATIVE_TAB_BUILDING, MakeSkyrootLog},
        {"golden_oak_log", "Golden Oak Log", PC_NATIVE_TAB_BUILDING, MakeGoldenLog},
        {"skyroot_leaves", "Skyroot Leaves", PC_NATIVE_TAB_DECORATION, MakeSkyrootLeaves},
        {"golden_oak_leaves", "Golden Oak Leaves", PC_NATIVE_TAB_DECORATION, MakeGoldenLeaves},
        {"crystal_leaves", "Crystal Leaves", PC_NATIVE_TAB_DECORATION, MakeCrystalLeaves},
        {"crystal_fruit_leaves", "Crystal Fruit Leaves", PC_NATIVE_TAB_DECORATION, MakeFruitLeaves},
        {"purple_flower", "Purple Flower", PC_NATIVE_TAB_DECORATION, MakePurpleFlower},
        {"white_flower", "White Flower", PC_NATIVE_TAB_DECORATION, MakeWhiteFlower},
        {"skyroot_sapling", "Skyroot Sapling", PC_NATIVE_TAB_DECORATION, MakeSkyrootSapling},
        {"golden_oak_sapling", "Golden Oak Sapling", PC_NATIVE_TAB_DECORATION, MakeGoldenSapling},
        // new ones go last: worlds remember the order
        {"skyroot_planks", "Skyroot Planks", PC_NATIVE_TAB_BUILDING, MakePlanks},
        {"holystone_bricks", "Holystone Bricks", PC_NATIVE_TAB_BUILDING, MakeBricks},
        {"zanite_block", "Block of Zanite", PC_NATIVE_TAB_BUILDING, MakeZaniteBlock},
        {"enchanted_gravitite", "Enchanted Gravitite", PC_NATIVE_TAB_BUILDING, MakeEnchantedGravitite},
        {"ambrosium_torch", "Ambrosium Torch", PC_NATIVE_TAB_DECORATION, MakeTorch},
        {"berry_bush", "Berry Bush", PC_NATIVE_TAB_DECORATION, MakeBerryBush},
        {"berry_bush_stem", "Berry Bush Stem", PC_NATIVE_TAB_DECORATION, MakeBerryStem},
    };
    for (size_t i = 0; i < sizeof(blocks) / sizeof(blocks[0]); ++i)
        reg->addBlock(blocks[i].name, blocks[i].label, blocks[i].tab, blocks[i].make);
    reg->addItem("ambrosium_shard", "Ambrosium Shard", PC_NATIVE_TAB_MATERIALS, MakeShard);
    reg->addItem("zanite_gemstone", "Zanite Gemstone", PC_NATIVE_TAB_MATERIALS, MakeGemstone);
    reg->addItem("skyroot_stick", "Skyroot Stick", PC_NATIVE_TAB_MATERIALS, MakeStick);
    reg->addItem("golden_amber", "Golden Amber", PC_NATIVE_TAB_MATERIALS, MakeAmber);
    reg->addItem("blue_berry", "Blue Berry", PC_NATIVE_TAB_FOOD, MakeBerry);
}
