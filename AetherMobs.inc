// The phyg, the flying cow and the sheepuff (Phyg, FlyingCow, Sheepuff, WingedAnimal, MountableAnimal and QuadrupedWingsModel.java, LGPL-3.0). Part of Aether.cpp.

unsigned long long s_phygType = 0, s_cowType = 0, s_puffType = 0;
const EntityDataAccessor<bool>* s_puffed = 0;

// The game's pig has the saddle, the pork, the sounds and the breeding.
class Phyg : public Pig
{
public:
    explicit Phyg(Level* level) : Pig(level), m_fold(0.1f)
    {
        mSpawnableBlock = s_grass;
        SetGoals(typeid(Phyg), 1.25, 1.2, 1.1);
    }
    // Pig's constructor made a pig's goals: those follow carrots and look for a pig to breed with
    void SetGoals(const std::type_info& self, double panic, double tempt, double follow)
    {
        while (!mGoalSelector.mAvailableGoals.empty())
            mGoalSelector.removeGoal(mGoalSelector.mAvailableGoals.back()->mGoal);
        static Item* berries[] = {s_blueBerry};
        mGoalSelector.addGoal(0, new FloatGoal(this), true);
        mGoalSelector.addGoal(1, new PanicGoal(this, panic), true);
        mGoalSelector.addGoal(2, new BreedGoal(this, 1.0, self), true);
        mGoalSelector.addGoal(3, new TemptGoal(this, tempt, arrayWithLength<Item*>(berries, 1), false, arrayWithLength<int>()),
                              true);
        mGoalSelector.addGoal(4, new FollowParentGoal(this, follow), true);
        mGoalSelector.addGoal(5, new WaterAvoidingRandomStrollGoal(this, 1.0), true);
        mGoalSelector.addGoal(6, new LookAtPlayerGoal(this, typeid(Player), 6.0f), true);
        mGoalSelector.addGoal(7, new RandomLookAroundGoal(this), true);
    }
    virtual float Steering() { return 0.625f; }
    virtual float Flying() { return 0.25f; } // of that, in the air
    virtual void RiderJump()
    {
        if (!mOnGround)
            return;
        mYd = 1.8;
        mHasImpulse = true;
    }
    virtual unsigned long long GetType() { return s_phygType; }
    virtual bool isFood(const not_null_ptr<ItemInstance>& item) { return item->getItem() == s_blueBerry; }
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob>)
    {
        return boost::shared_ptr<Phyg>(new Phyg(mLevel));
    }
    virtual void thunderHit(const LightningBolt* bolt) { Animal::thunderHit(bolt); } // no zombie pigman
    // the saddle itself only goes on the game's own pigs: a mod's animal has a type of its own
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
    {
        const not_null_ptr<ItemInstance> item = player->getItemInHand(hand);
        if (item->getItem() != Items::saddle || hasSaddle() || isBaby())
            return Pig::mobInteract(player, hand);
        if (!mLevel->mIsClientSide)
        {
            setSaddle(true);
            playSound(SoundEvents::PIG_SADDLE, 0.5f, 1.0f);
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);
        }
        return true;
    }
    virtual void dropAllDeathLoot(bool byPlayer, int looting, const DamageSource* source)
    {
        Pig::dropAllDeathLoot(byPlayer, looting, source);
        const int feathers = mRandom->nextInt(2) + mRandom->nextInt(looting + 1);
        if (feathers > 0)
            spawnAtLocation(Items::feather, feathers);
    }
    virtual bool canBeControlledByRider()
    {
        return hasSaddle() && Entity::instanceof(getControllingPassenger(), EntityType::PLAYER);
    }
    virtual void tick()
    {
        Pig::tick();
        if (mYd < -0.1) // glides
        {
            mYd = -0.1;
            mHasImpulse = true;
        }
        mFallDistance = 0.0f;
        m_fold += ((mOnGround ? 0.1f : 1.0f) - m_fold) / 12.5f;
    }
    virtual void travel(float strafe, float up, float forward)
    {
        if (!isVehicle() || !canBeControlledByRider())
        {
            mMaxUpStep = 0.5f;
            mFlyingSpeed = 0.02f;
            LivingEntity::travel(strafe, up, forward);
            return;
        }
        const boost::shared_ptr<LivingEntity> rider = boost::static_pointer_cast<LivingEntity>(getControllingPassenger());
        mYRotO = mYRot;
        mYRot = rider->mYRot;
        mXRot = rider->mXRot * 0.5f;
        setRot(mYRot, mXRot);
        mYBodyRot = mYHeadRot = mYRot;
        mMaxUpStep = 1.0f;
        const float speed = static_cast<float>(getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->getValue()) * Steering();
        mFlyingSpeed = speed * Flying();
        if (isControlledByLocalInstance())
        {
            if (rider->mJumping)
                RiderJump();
            setSpeed(speed);
            LivingEntity::travel(rider->mXxa * 0.5f, up, rider->mZza > 0.0f ? rider->mZza : rider->mZza * 0.25f);
        }
        else
            mXd = mYd = mZd = 0.0;
        mAnimationSpeedOld = mAnimationSpeed;
        const double dx = mX - mXo, dz = mZ - mZo;
        mAnimationSpeed += (std::min(1.0f, static_cast<float>(sqrt(dx * dx + dz * dz)) * 4.0f) - mAnimationSpeed) * 0.4f;
        mAnimationPosition += mAnimationSpeed;
    }
    float m_fold; // of the wings: 0.1 folded, 1 spread
};

// A phyg with a cow's size, voice and milk: the saddle code of the game only knows pigs.
class FlyingCow : public Phyg
{
public:
    explicit FlyingCow(Level* level) : Phyg(level)
    {
        SetGoals(typeid(FlyingCow), 2.0, 1.25, 1.25);
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.2);
        setSize(0.9f, 1.4f);
        updateSize(false);
    }
    virtual unsigned long long GetType() { return s_cowType; }
    virtual float Steering() { return 0.75f; }
    virtual float getEyeHeight() { return isBaby() ? mBbHeight : 1.3f; }
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob>)
    {
        return boost::shared_ptr<FlyingCow>(new FlyingCow(mLevel));
    }
    virtual ResourceLocation* getDefaultLootTable() { return &BuiltInLootTables::COW; }
    virtual void dropAllDeathLoot(bool byPlayer, int looting, const DamageSource* source)
    {
        Pig::dropAllDeathLoot(byPlayer, looting, source);
    }
    virtual const SoundEvent* getAmbientSound() { return SoundEvents::COW_AMBIENT; }
    virtual const SoundEvent* getHurtSound(const DamageSource*) { return SoundEvents::COW_HURT; }
    virtual const SoundEvent* getDeathSound() { return SoundEvents::COW_DEATH; }
    virtual void playStepSound(const BlockPos&, Block*) { playSound(SoundEvents::COW_STEP, 0.15f, 1.0f); }
    virtual float getSoundVolume() { return 0.4f; }
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& held)
    {
        if (held.m_pItemInstance->getItem() == Items::bucket && !isBaby())
            return IDS_TOOLTIPS_MILK;
        return Phyg::GetInteractTooltip(held);
    }
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
    {
        const not_null_ptr<ItemInstance> held = player->getItemInHand(hand);
        if (held->getItem() != Items::bucket || isBaby())
            return Phyg::mobInteract(player, hand);
        playSound(SoundEvents::COW_MILK, 1.0f, 1.0f);
        held->shrink(1);
        const not_null_ptr<ItemInstance> milk(new ItemInstance(Items::milkBucket));
        if (held->isEmpty())
            player->setItemInHand(hand, milk);
        else if (!player->mInventory->add(milk))
            player->drop(not_null_ptr<ItemInstance>(new ItemInstance(Items::milkBucket)), false);
        return true;
    }
};
// The game's goal only knows its own grass block.
class EatAetherGrass : public EatBlockGoal
{
public:
    explicit EatAetherGrass(Sheep* sheep) : EatBlockGoal(sheep), m_sheep(sheep) {}
    virtual bool canUse()
    {
        const BlockPos at(m_sheep->mX, m_sheep->mY, m_sheep->mZ);
        return m_sheep->getRandom()->nextInt(m_sheep->isBaby() ? 50 : 1000) == 0
               && m_sheep->mLevel->getBlock(at.below()) == s_grass && m_sheep->mLevel->getBlock(at) != Blocks::tallgrass;
    }
    virtual void tick()
    {
        const bool bites = getEatAnimationTick() == 5;
        EatBlockGoal::tick(); // feeds the sheepuff
        Level* level = m_sheep->mLevel;
        const BlockPos below = BlockPos(m_sheep->mX, m_sheep->mY, m_sheep->mZ).below();
        if (!bites || level->getBlock(below) != s_grass || !level->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING))
            return;
        level->levelEvent(2001, below, Block::getId(s_grass)); // the block's crumbs
        level->setBlockAndUpdate(below, s_dirt->defaultBlockState());
    }

private:
    Sheep* m_sheep;
};

// A sheep that puffs up after two meals: it then floats down, jumps high and gives more wool.
class Sheepuff : public Sheep
{
public:
    explicit Sheepuff(Level* level) : Sheep(level), m_meals(0)
    {
        mSpawnableBlock = s_grass;
        mEntityData->createDateItem(s_puffed, false);
        // Sheep's constructor made these for wheat and for finding a sheep. Its other goals stay: Sheep keeps a pointer to one.
        for (int i = (int)mGoalSelector.mAvailableGoals.size() - 1; i >= 0; --i)
            if (mGoalSelector.mAvailableGoals[i]->mPriority == 2 || mGoalSelector.mAvailableGoals[i]->mPriority == 3)
                mGoalSelector.removeGoal(mGoalSelector.mAvailableGoals[i]->mGoal);
        static Item* berries[] = {s_blueBerry};
        mGoalSelector.addGoal(2, new BreedGoal(this, 1.0, typeid(Sheepuff)), true);
        mGoalSelector.addGoal(3, new TemptGoal(this, 1.1, arrayWithLength<Item*>(berries, 1), false, arrayWithLength<int>()),
                              true);
        mGoalSelector.addGoal(5, new EatAetherGrass(this), true);
    }
    virtual unsigned long long GetType() { return s_puffType; }
    virtual bool isFood(const not_null_ptr<ItemInstance>& item) { return item->getItem() == s_blueBerry; }
    bool Puffed() { return mEntityData->get(s_puffed); }
    void SetPuffed(bool puffed) { mEntityData->set(s_puffed, puffed, true); }
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* group, const std::wstring& name)
    {
        group = Sheep::finalizeMobSpawn(difficulty, group, name);
        const int roll = mRandom->nextInt(100);
        setColor(roll < 5    ? DyeColor::LIGHT_BLUE
                 : roll < 10 ? DyeColor::CYAN
                 : roll < 15 ? DyeColor::LIME
                 : roll < 18 ? DyeColor::PINK
                 : mRandom->nextInt(500) == 0 ? DyeColor::PURPLE
                                              : DyeColor::WHITE);
        return group;
    }
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob> partner)
    {
        boost::shared_ptr<Sheepuff> child(new Sheepuff(mLevel));
        child->setColor(getOffspringColor(boost::static_pointer_cast<Animal>(shared_from_this()),
                                          boost::static_pointer_cast<Animal>(partner)));
        return child;
    }
    virtual void ate()
    {
        ++m_meals;
        if (isSheared() || m_meals >= 2)
        {
            if (isSheared())
                setSheared(false);
            else
                SetPuffed(true);
            m_meals = 0;
        }
        if (isBaby())
            ageUp(60);
    }
    virtual void jumpFromGround()
    {
        Sheep::jumpFromGround();
        if (Puffed())
            mYd += 1.8;
    }
    virtual void tick()
    {
        Sheep::tick();
        if (!Puffed())
            return;
        if (isSheared() && !mLevel->mIsClientSide) // a dispenser's shears only know sheep
            SetPuffed(false);
        if (mYd < -0.05)
            mYd = -0.05;
        mFallDistance = 0.0f;
    }
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
    {
        const not_null_ptr<ItemInstance> held = player->getItemInHand(hand);
        if (!Puffed() || isSheared() || isBaby() || !player->isAllowedToInteract(shared_from_this()))
            return Sheep::mobInteract(player, hand);
        if (held->getItem() == Items::dye) // twice the wool takes twice the dye
        {
            const DyeColor* color = DyeColor::byItemData(held->getAuxValue());
            if (color != getColor() && held->getCount() >= 2 && !mLevel->mIsClientSide)
            {
                setColor(color);
                if (!player->mAbilities.mInstabuild)
                    held->shrink(2);
            }
            return true;
        }
        if (held->getItem() != Items::shears)
            return Sheep::mobInteract(player, hand);
        if (!mLevel->mIsClientSide)
        {
            SetPuffed(false);
            m_meals = 0;
            for (int i = 2 + mRandom->nextInt(3); i > 0; --i)
            {
                const boost::shared_ptr<ItemEntity> wool = spawnAtLocation(
                    not_null_ptr<ItemInstance>(new ItemInstance(Blocks::wool, 1, getColor()->getBlockData())), 1.0f);
                wool->mYd += mRandom->nextFloat() * 0.05f;
                wool->mXd += (mRandom->nextFloat() - mRandom->nextFloat()) * 0.1f;
                wool->mZd += (mRandom->nextFloat() - mRandom->nextFloat()) * 0.1f;
            }
        }
        held->hurtAndBreak(1, player);
        playSound(SoundEvents::SHEEP_SHEAR, 1.0f, 1.0f);
        return true;
    }
    virtual void addAdditonalSaveData(CompoundTag* tag)
    {
        Sheep::addAdditonalSaveData(tag);
        tag->putBoolean(L"Puffed", Puffed());
    }
    virtual void readAdditionalSaveData(CompoundTag* tag)
    {
        Sheep::readAdditionalSaveData(tag);
        SetPuffed(tag->getBoolean(L"Puffed"));
    }

private:
    int m_meals;
};
template <class T> void* MakeMob(void* level) { return new T(static_cast<Level*>(level)); }

void BindPicture(EntityRenderer* renderer, const char* file)
{
    GlStateManager::bindTexture(s_host->loadTexture(file));
    renderer->getDispatcher()->mTextures->clearLastBoundId();
}

class WingsLayer : public RenderLayer
{
public:
    WingsLayer(EntityRenderer* renderer, const char* picture, float y) : m_renderer(renderer), m_picture(picture)
    {
        for (int side = 0; side < 2; ++side)
        {
            for (int part = 0; part < 2; ++part)
            {
                m_wing[side][part] = new ModelPart(&m_model, part * 20, 0);
                if (side == 0)
                    m_wing[side][part]->mirror();
                m_wing[side][part]->addBox(-1.0f, -16.0f, 0.0f, 2, 16, 8);
            }
            m_wing[side][0]->setPos(side == 0 ? -4.0f : 4.0f, y, -4.0f);
            m_wing[side][1]->setPos(0.0f, -16.0f, 0.0f);
            m_wing[side][0]->addChild(m_wing[side][1]);
        }
    }
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float age, float, float, float scale,
                        bool list)
    {
        if (entity->isInvisible())
            return;
        const float half = 1.5707964f, fold = static_cast<Phyg*>(entity.get())->m_fold;
        const float angle = fold * sinf(age / 15.9f), bend = -acosf(fold < 1.0f ? fold : 1.0f);
        m_wing[0][0]->mZRot = -(angle + bend + half);
        m_wing[0][1]->mZRot = -(angle - bend + half) - m_wing[0][0]->mZRot;
        m_wing[1][0]->mZRot = -m_wing[0][0]->mZRot;
        m_wing[1][1]->mZRot = -m_wing[0][1]->mZRot;
        BindPicture(m_renderer, m_picture);
        GlStateManager::pushMatrix();
        if (entity->isBaby())
        {
            GlStateManager::scalef(0.5f, 0.5f, 0.5f);
            GlStateManager::translatef(0.0f, 1.5f, 0.0f);
        }
        m_wing[0][0]->render(scale, list, false);
        m_wing[1][0]->render(scale, list, false);
        GlStateManager::popMatrix();
    }
    virtual bool colorsOnDamage() { return true; }

private:
    EntityRenderer* m_renderer;
    const char* m_picture;
    Model m_model;
    ModelPart* m_wing[2][2];
};

class PhygRenderer : public PigRenderer
{
public:
    explicit PhygRenderer(EntityRenderDispatcher* dispatcher) : PigRenderer(dispatcher) { addLayer(new WingsLayer(this, "entity/phyg/phyg_wings.png", 12.0f)); }
    using PigRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>&)
    {
        BindPicture(this, "entity/phyg/phyg.png");
        return true;
    }
};

// The saddle is on the body, whose box is CowModel's.
class CowSaddleLayer : public RenderLayer
{
public:
    explicit CowSaddleLayer(EntityRenderer* renderer) : m_renderer(renderer), m_body(new ModelPart(&m_model, 18, 4))
    {
        m_body->addBox(-6.0f, -10.0f, -7.0f, 12, 18, 10, 0.5f);
        m_body->setPos(0.0f, 5.0f, 2.0f);
        m_body->mXRot = 1.5707964f;
    }
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float, float, float, float scale, bool list)
    {
        if (entity->isInvisible() || entity->isBaby() || !static_cast<FlyingCow*>(entity.get())->hasSaddle())
            return;
        BindPicture(m_renderer, "entity/flying_cow/flying_cow_saddle.png");
        m_body->render(scale, list, false);
    }
    virtual bool colorsOnDamage() { return false; }

private:
    EntityRenderer* m_renderer;
    Model m_model;
    ModelPart* m_body;
};

class FlyingCowRenderer : public CowRenderer
{
public:
    explicit FlyingCowRenderer(EntityRenderDispatcher* dispatcher) : CowRenderer(dispatcher, new CowModel(), 0.7f)
    {
        addLayer(new WingsLayer(this, "entity/flying_cow/flying_cow_wings.png", 2.0f));
        addLayer(new CowSaddleLayer(this));
    }
    using CowRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>&)
    {
        BindPicture(this, "entity/flying_cow/flying_cow.png");
        return true;
    }
};
class PuffedWoolModel : public SheepFurModel
{
public:
    PuffedWoolModel()
    {
        delete mBody;
        mBody = new ModelPartSkin(this, 28, 8, NULL);
        mBody->addBox(-4.0f, -8.0f, -7.0f, 8, 16, 6, 3.75f);
        mBody->setPos(0.0f, 5.0f, 2.0f);
        compileSkinnedDrawlist();
    }
};

class PuffWoolLayer : public RenderLayer
{
public:
    explicit PuffWoolLayer(LivingEntityRenderer* renderer) : m_renderer(renderer) {}
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount, float partialTicks,
                        float age, float yaw, float pitch, float scale, bool list)
    {
        Sheepuff* puff = static_cast<Sheepuff*>(entity.get());
        if (puff->isSheared() || puff->isInvisible())
            return;
        BindPicture(m_renderer, "entity/sheepuff/sheepuff_wool.png");
        const arrayWithLength<const float> colour = Sheep::getColorArray(puff->getColor());
        GlStateManager::color3f(colour.data[0], colour.data[1], colour.data[2]);
        SheepFurModel& wool = puff->Puffed() ? m_puffed : m_wool;
        wool.copyPropertiesFrom(m_renderer->getModel());
        wool.prepareMobModel(entity, limbSwing, limbSwingAmount, partialTicks);
        boost::shared_ptr<Entity> self = entity;
        wool.render(self, limbSwing, limbSwingAmount, age, yaw, pitch, scale, list);
    }
    virtual bool colorsOnDamage() { return true; }

private:
    LivingEntityRenderer* m_renderer;
    SheepFurModel m_wool;
    PuffedWoolModel m_puffed;
};

class SheepuffRenderer : public MobRenderer
{
public:
    explicit SheepuffRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new SheepModel(), 0.7f)
    {
        addLayer(new PuffWoolLayer(this));
    }
    using MobRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>&)
    {
        BindPicture(this, "entity/sheepuff/sheepuff.png");
        return true;
    }
    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>&) { return 0; }
    virtual Model* createModel(const ModelDefinition& definition) { return new SheepModel(definition); }
};
template <class T> void* MakeRenderer(void* dispatcher) { return new T(static_cast<EntityRenderDispatcher*>(dispatcher)); }

template <class T> class SpawnEgg : public Item
{
public:
    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level, const BlockPos& pos,
                                                        InteractionHand::EInteractionHand hand, const Direction* direction,
                                                        float, float, float, bool simulate)
    {
        if (level->mIsClientSide || simulate)
            return InteractionResult::eInteractionResult_Success;
        const not_null_ptr<ItemInstance> egg = player->getItemInHand(hand);
        const BlockPos at = pos.relative(direction);
        boost::shared_ptr<T> mob(new T(level));
        if (!player->mayUseItemAt(at, direction, egg) || !level->canCreateMore(mob->GetType(), Level::eSpawnType_Egg))
            return InteractionResult::eInteractionResult_Fail;
        mob->moveTo(at.x + 0.5, at.y, at.z + 0.5, level->mRandom->nextFloat() * 360.0f, 0.0f);
        mob->finalizeMobSpawn(level->getCurrentDifficultyAt(at), 0, L"");
        level->addEntity(mob);
        if (!player->mAbilities.mInstabuild)
            egg->shrink(1);
        return InteractionResult::eInteractionResult_Success;
    }
};
template <class T> void AddMob(const PcNativeRegister* reg, const char* name, const char* egg, const char* eggName,
                               unsigned long long& type, unsigned long long family, PcNativeMakeRenderer renderer, PcNativeMakeItem makeEgg)
{
    type = reg->addEntity(name, family, MakeMob<T>);
    reg->addEntityRenderer(type, renderer);
    AddPicture(reg, PC_NATIVE_ATLAS_ITEMS, std::string("items/spawn_eggs/") + egg);
    reg->addItem(egg, eggName, PC_NATIVE_TAB_MISC, makeEgg);
}
void* MakePhygEgg(int) { return (new SpawnEgg<Phyg>())->setIconName(s_itemSprites["phyg_spawn_egg"]); }
void* MakeCowEgg(int) { return (new SpawnEgg<FlyingCow>())->setIconName(s_itemSprites["flying_cow_spawn_egg"]); }
void* MakePuffEgg(int) { return (new SpawnEgg<Sheepuff>())->setIconName(s_itemSprites["sheepuff_spawn_egg"]); }

void RegisterMobs(const PcNativeRegister* reg)
{
    AddMob<Phyg>(reg, "phyg", "phyg_spawn_egg", "Phyg Spawn Egg", s_phygType, EntityType::PIG, MakeRenderer<PhygRenderer>, MakePhygEgg);
    AddMob<FlyingCow>(reg, "flying_cow", "flying_cow_spawn_egg", "Flying Cow Spawn Egg", s_cowType, EntityType::PIG,
                      MakeRenderer<FlyingCowRenderer>, MakeCowEgg);
    AddMob<Sheepuff>(reg, "sheepuff", "sheepuff_spawn_egg", "Sheepuff Spawn Egg", s_puffType, EntityType::SHEEP,
                     MakeRenderer<SheepuffRenderer>, MakePuffEgg);
}

// A group on the grass near x, z.
template <class T> void SpawnGroup(Level* level, int x, int z, int wanted)
{
    for (int i = 0; i < 12 && wanted > 0; ++i)
    {
        const BlockPos column(x + level->mRandom->nextInt(9) - 4, 0, z + level->mRandom->nextInt(9) - 4);
        if (!level->hasChunkAt(column))
            continue;
        const BlockPos at = level->getHeightmapPos(column);
        if (level->getBlock(at.below()) != s_grass || !level->isEmptyBlock(at))
            continue;
        boost::shared_ptr<T> mob(new T(level));
        mob->moveTo(at.x + 0.5, at.y, at.z + 0.5, level->mRandom->nextFloat() * 360.0f, 0.0f);
        mob->finalizeMobSpawn(level->getCurrentDifficultyAt(at), 0, L"");
        if (mob->checkSpawnRules() && mob->checkSpawnObstruction() && level->addEntity(mob))
            --wanted;
    }
}

// The game spawns animals in the Overworld only. shortcut: at most 20 animals around the players, topped up in time;
// the Aether also puts groups in new chunks.
void SpawnBunnies(Level* level, int x, int z);
void SpawnMoas(Level* level, int x, int z);
void SpawnAnimals()
{
    ServerLevel* level = gMinecraftServer != 0 ? gMinecraftServer->getLevel(HOST_ID) : 0;
    if (level == 0 || level->mPlayers.empty() || !level->mSpawnFriendlies
        || !level->getGameRules()->getBoolean(GameRules::RULE_DOMOBSPAWNING)
        || level->countInstanceOf(EntityType::CREATURE_CATEGORY, false, 0, 0) >= 20)
        return;
    const boost::shared_ptr<Player> player = level->mPlayers[level->mRandom->nextInt((int)level->mPlayers.size())];
    for (int i = 0; i < 60; ++i) // most of the Aether is sky
    {
        const float turn = level->mRandom->nextFloat() * 6.2831855f, far = 24.0f + level->mRandom->nextFloat() * 40.0f;
        const BlockPos column(Mth::floor(player->mX + cosf(turn) * far), 0, Mth::floor(player->mZ + sinf(turn) * far));
        if (!level->hasChunkAt(column) || level->getBlock(level->getHeightmapPos(column).below()) != s_grass)
            continue;
        const int roll = level->mRandom->nextInt(53); // their weights in skyroot_forest.json
        if (roll < 10)
            SpawnGroup<Phyg>(level, column.x, column.z, 3 + level->mRandom->nextInt(2));
        else if (roll < 22)
            SpawnGroup<FlyingCow>(level, column.x, column.z, 2 + level->mRandom->nextInt(4));
        else if (roll < 34)
            SpawnGroup<Sheepuff>(level, column.x, column.z, 3 + level->mRandom->nextInt(2));
        else if (roll < 45)
            SpawnBunnies(level, column.x, column.z);
        else
            SpawnMoas(level, column.x, column.z);
        return;
    }
}
