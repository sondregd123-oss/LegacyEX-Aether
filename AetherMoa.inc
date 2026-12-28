// The moa, its eggs and the incubator (Moa, MountableMob, MoaModel, BipedBirdModel, MoaRenderer, MoaEggItem,
// IncubatorBlock, IncubatorBlockEntity and IncubatorMenu.java, LGPL-3.0). Part of Aether.cpp.

unsigned long long s_moaType = 0, s_incubatorType = 0;
int s_incubatorMenu = 0, s_incubatorScreen = 0;
const EntityDataAccessor<int>* s_moaState = 0; // its colour, and the flags below
enum { MOA_GROWN = 4, MOA_HUNGRY = 8 };        // hatched in an incubator; a baby that wants food
Item* s_moaEggs[3];
Block* s_incubator;
struct MoaColour { const char* name; int chance, jumps; };
const MoaColour MOAS[] = {{"blue", 100, 3}, {"white", 50, 4}, {"black", 25, 8}}; // AetherMoaTypes.java

// A big bird that glides. A phyg for its saddle, but no pork, no berries and no young of its own.
class Moa : public Phyg
{
public:
    explicit Moa(Level* level) : Phyg(level), m_wing(0.0f), m_wingO(0.0f), m_spread(0.0f), m_spreadO(0.0f), m_flap(0),
                                m_jumps(0), m_cooldown(0), m_eggTime(6000 + mRandom->nextInt(6000))
    {
        mEntityData->createDateItem(s_moaState, 0);
        while (!mGoalSelector.mAvailableGoals.empty())
            mGoalSelector.removeGoal(mGoalSelector.mAvailableGoals.back()->mGoal);
        mGoalSelector.addGoal(0, new FloatGoal(this), true);
        mGoalSelector.addGoal(1, new PanicGoal(this, 0.65), true);
        mGoalSelector.addGoal(4, new WaterAvoidingRandomStrollGoal(this, 0.35), true);
        mGoalSelector.addGoal(5, new LookAtPlayerGoal(this, typeid(Player), 6.0f), true);
        mGoalSelector.addGoal(6, new RandomLookAroundGoal(this), true);
        const BlockPathTypes* avoid[] = {BlockPathTypes::DANGER_FIRE, BlockPathTypes::DAMAGE_FIRE, BlockPathTypes::DANGER_OTHER,
                                         BlockPathTypes::DAMAGE_OTHER, BlockPathTypes::LAVA};
        for (int i = 0; i < 5; ++i)
            setPathfindingMalus(avoid[i], -1.0f);
        getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(35.0);
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(1.0);
        setHealth(getMaxHealth());
        setSize(0.9f, 2.15f);
        updateSize(false);
    }
    virtual unsigned long long GetType() { return s_moaType; }
    int Colour() { return mEntityData->get(s_moaState) & 3; }
    void SetColour(int colour) { mEntityData->set(s_moaState, (mEntityData->get(s_moaState) & ~3) | colour, true); }
    bool Is(int flag) { return (mEntityData->get(s_moaState) & flag) != 0; }
    void Set(int flag, bool on)
    {
        mEntityData->set(s_moaState, (mEntityData->get(s_moaState) & ~flag) | (on ? flag : 0), true);
    }
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* group, const std::wstring& name)
    {
        group = Phyg::finalizeMobSpawn(difficulty, group, name);
        int roll = mRandom->nextInt(175), colour = 0;
        while (roll >= MOAS[colour].chance)
            roll -= MOAS[colour++].chance;
        SetColour(colour);
        return group;
    }
    virtual bool isFood(const not_null_ptr<ItemInstance>&) { return false; }
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob>) { return boost::shared_ptr<AgableMob>(); }
    virtual void dropAllDeathLoot(bool, int looting, const DamageSource*)
    {
        int feathers = 2 + mRandom->nextInt(2);
        for (int i = 0; i < looting; ++i)
            feathers += mRandom->nextInt(3);
        spawnAtLocation(Items::feather, feathers);
    }

    virtual float getSpeed() { return 0.155f; } // times what the goals ask for
    virtual void travel(float strafe, float up, float forward)
    {
        if (isVehicle() && canBeControlledByRider())
            return Phyg::travel(strafe, up, forward);
        mMaxUpStep = 0.5f;
        mFlyingSpeed = getSpeed() * 0.025f;
        LivingEntity::travel(strafe, up, forward);
    }
    // it grows by eating, three times, not by itself; a baby is as wide as a grown one
    virtual void setAge(int age)
    {
        if (age % 8000 == 0)
            Phyg::setAge(age);
    }
    virtual void updateSize(bool baby) { Entity::setSize(mBaseWidth, mBaseHeight * (baby ? 0.5f : 1.0f)); }
    // shortcut: the Aether's moas eat aechor petals; change this one line when the mod has the plant
    static Item* Food() { return s_blueBerry; }
    bool Eats() { return Is(MOA_GROWN) && (isBaby() ? Is(MOA_HUNGRY) : getHealth() < getMaxHealth()); }

    // ridden
    virtual float Steering() { return 0.155f; }
    virtual float Flying() { return 0.45f; }
    virtual double getRideHeight() { return 1.25; }
    virtual void RiderJump()
    {
        const bool swims = isInWater() || isInLava();
        if (!mOnGround && !swims && (m_cooldown > 0 || m_jumps <= 0))
            return;
        if (swims && m_cooldown > 0)
            return;
        mYd = swims ? 0.35 : mOnGround ? 0.95 : 0.9;
        mHasImpulse = true;
        m_cooldown = 10;
        if (!mOnGround && !swims)
        {
            --m_jumps;
            spawnAnim();
        }
    }
    virtual int getMaxFallDistance() { return mOnGround ? Phyg::getMaxFallDistance() : 14; }
    virtual void tick()
    {
        Phyg::tick();
        m_wingO = m_wing;
        m_spreadO = m_spread;
        m_spread = mOnGround ? 0.0f : std::min(1.0f, m_spread + 0.45f);
        m_wing = (mOnGround ? 0.0f : m_wing) + 3.0f;
        if (mOnGround)
            m_jumps = MOAS[Colour()].jumps;
        if (m_cooldown > 0)
            --m_cooldown;
        if (mLevel->mIsClientSide)
        {
            if (isBaby() && Is(MOA_HUNGRY) && mRandom->nextInt(10) == 0)
                mLevel->addParticle(PARTICLE_ANGRY_VILLAGER, mX + (mRandom->nextDouble() - 0.5) * mBbWidth, mY + 1.0,
                                    mZ + (mRandom->nextDouble() - 0.5) * mBbWidth, 0.0, 0.0, 0.0, arrayWithLength<int>());
            return;
        }
        if (ServerPlayer* rider = dynamic_cast<ServerPlayer*>(getControllingPassenger().get()))
            rider->mConnection->mAboveGroundVehicleTickCount = 0; // eight jumps are not cheating
        if (isAlive() && mRandom->nextInt(900) == 0)
            heal(1.0f);
        if (isBaby() && !Is(MOA_HUNGRY) && mRandom->nextInt(2000) == 0)
            Set(MOA_HUNGRY, true);
        if (isAlive() && !isBaby() && !isVehicle() && --m_eggTime <= 0)
        {
            playSound(SoundEvents::CHICKEN_EGG, 1.0f, (mRandom->nextFloat() - mRandom->nextFloat()) * 0.2f + 0.6f);
            spawnAtLocation(s_moaEggs[Colour()], 1);
            m_eggTime = 6000 + mRandom->nextInt(6000);
        }
        if (m_flap > 0)
            --m_flap;
        else if (!mOnGround && !isInWater())
        {
            playSound(SoundEvents::PARROT_FLY, 0.15f, 0.7f + mRandom->nextFloat() * 0.6f);
            m_flap = 15;
        }
    }
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
    {
        const not_null_ptr<ItemInstance> item = player->getItemInHand(hand);
        if (!Is(MOA_GROWN) && item->getItem() == Items::saddle)
            return true; // a wild one takes none
        if (item->getItem() != Food() || !Eats())
            return Phyg::mobInteract(player, hand);
        if (!mLevel->mIsClientSide)
        {
            if (isBaby())
            {
                Set(MOA_HUNGRY, false);
                setAge(getAge() + 8000);
            }
            else
                heal(5.0f);
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);
        }
        return true;
    }
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& held)
    {
        if (held.m_pItemInstance->getItem() == Food() && Eats())
            return IDS_TOOLTIPS_FEED;
        return Is(MOA_GROWN) && !isBaby() ? Phyg::GetInteractTooltip(held) : Animal::GetInteractTooltip(held);
    }

    // The Aether team's sounds are theirs: a chicken's, deeper.
    virtual const SoundEvent* getAmbientSound() { return SoundEvents::CHICKEN_AMBIENT; }
    virtual const SoundEvent* getHurtSound(const DamageSource*) { return SoundEvents::CHICKEN_HURT; }
    virtual const SoundEvent* getDeathSound() { return SoundEvents::CHICKEN_DEATH; }
    virtual void playStepSound(const BlockPos&, Block*) { playSound(SoundEvents::CHICKEN_STEP, 0.15f, 1.0f); }
    virtual float getVoicePitch() { return Phyg::getVoicePitch() * 0.6f; }

    virtual void addAdditonalSaveData(CompoundTag* tag)
    {
        Phyg::addAdditonalSaveData(tag);
        tag->putInt(L"MoaType", Colour());
        tag->putBoolean(L"PlayerGrown", Is(MOA_GROWN));
        tag->putBoolean(L"Hungry", Is(MOA_HUNGRY));
        tag->putInt(L"EggTime", m_eggTime);
    }
    virtual void readAdditionalSaveData(CompoundTag* tag)
    {
        Phyg::readAdditionalSaveData(tag);
        SetColour(Mth::clamp(tag->getInt(L"MoaType"), 0, 2));
        Set(MOA_GROWN, tag->getBoolean(L"PlayerGrown"));
        Set(MOA_HUNGRY, tag->getBoolean(L"Hungry"));
        m_eggTime = tag->getInt(L"EggTime");
    }

    float m_wing, m_wingO, m_spread, m_spreadO;

private:
    int m_flap, m_jumps, m_cooldown, m_eggTime;
};

// ---- how it looks

// The boxes are 1.21.1's; where each is on the picture is as in the 1.12.2 version, whose pictures the player may have.
class MoaModel : public Model
{
public:
    MoaModel()
    {
        m_head = Part(0, 13, -2.0f, -4.0f, -6.0f, 4, 4, 8, 0.0f, 0.0f, 8.0f, -4.0f);
        m_jaw = Part(24, 13, -2.0f, -1.0f, -6.0f, 4, 1, 8, -0.1f);
        m_neck = Part(44, 0, -1.0f, 0.0f, -1.0f, 2, 6, 2);
        m_head->addChild(m_jaw);
        m_head->addChild(m_neck);
        m_body = Part(0, 0, -3.0f, -3.0f, 0.0f, 6, 8, 5, 0.0f, 0.0f, 16.0f, 0.0f);
        m_body->mXRot = 1.5707964f;
        m_wing[0] = Part(52, 0, -1.0f, 0.0f, -2.0f, 1, 8, 4);
        m_wing[1] = Part(52, 0, 0.0f, 0.0f, -2.0f, 1, 8, 4);
        m_leg[0] = Part(22, 0, -0.99f, -1.0f, -1.0f, 2, 9, 2, 0.0f, -2.0f, 16.0f, 1.0f);
        m_leg[1] = Part(22, 0, -1.01f, -1.0f, -1.0f, 2, 9, 2, 0.0f, 2.0f, 16.0f, 1.0f);
        for (int i = 0; i < 2; ++i)
            m_body->addChild(m_wing[i]);
        for (int i = 0; i < 3; ++i)
        {
            m_tail[i] = Part(30, 0, -1.0f, -5.0f, 5.0f, 2, 1, 5, -0.3f, 0.0f, 17.5f, 1.0f);
            m_tail[i]->mXRot = 0.25f;
            m_tail[i]->mYRot = (i - 1) * 0.375f;
        }
        m_jaw->mXRot = 0.35f;
    }
    virtual void render(boost::shared_ptr<Entity>& entity, float swing, float amount, float flap, float yaw, float pitch, float scale,
                        bool list)
    {
        const bool air = !entity->mOnGround;
        m_head->mXRot = pitch * 0.017453292f;
        m_head->mYRot = yaw * 0.017453292f;
        m_neck->mXRot = -m_head->mXRot;
        for (int i = 0; i < 2; ++i)
        {
            const float side = i == 0 ? -1.0f : 1.0f;
            m_wing[i]->setPos(side * 3.001f, air ? 0.0f : -3.0f, air ? 4.0f : 3.0f);
            m_wing[i]->mXRot = air ? -1.5707964f : 0.0f;
            m_wing[i]->mYRot = air ? -side * flap : 0.0f;
            m_leg[i]->mXRot = air ? 0.6f : cosf(swing * 0.6662f + i * 3.1415927f) * 1.4f * amount;
        }
        m_head->render(scale, list, false);
        m_body->render(scale, list, false);
        for (int i = 0; i < 3; ++i)
            m_tail[i]->render(scale, list, false);
        for (int i = 0; i < 2; ++i)
            m_leg[i]->render(scale, list, false);
    }

private:
    ModelPart* Part(int u, int v, float x, float y, float z, int w, int h, int d, float grow = 0.0f, float px = 0.0f, float py = 0.0f,
                    float pz = 0.0f)
    {
        ModelPart* part = new ModelPart(this, u, v);
        part->addBox(x, y, z, w, h, d, grow);
        part->setPos(px, py, pz);
        return part;
    }
    ModelPart *m_head, *m_jaw, *m_neck, *m_body, *m_wing[2], *m_leg[2], *m_tail[3];
};

class MoaSaddleLayer : public RenderLayer
{
public:
    explicit MoaSaddleLayer(EntityRenderer* renderer) : m_renderer(renderer), m_body(new ModelPart(&m_model, 0, 0))
    {
        m_body->addBox(-3.0f, -3.0f, 0.0f, 6, 8, 5, 0.25f);
        m_body->setPos(0.0f, 16.0f, 0.0f);
        m_body->mXRot = 1.5707964f;
    }
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float, float, float, float scale, bool list)
    {
        Moa* moa = static_cast<Moa*>(entity.get());
        if (moa->isInvisible() || !moa->hasSaddle())
            return;
        BindPicture(m_renderer, moa->Colour() == 2 ? "black_moa_saddle.png" : "moa_saddle.png");
        m_body->render(scale, list, false);
    }
    virtual bool colorsOnDamage() { return false; }

private:
    EntityRenderer* m_renderer;
    Model m_model;
    ModelPart* m_body;
};
class MoaRenderer : public MobRenderer
{
public:
    explicit MoaRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new MoaModel(), 0.7f) { addLayer(new MoaSaddleLayer(this)); }
    using MobRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>& entity)
    {
        const std::string file = std::string(MOAS[static_cast<Moa*>(entity.get())->Colour()].name) + "_moa.png";
        BindPicture(this, file.c_str());
        return true;
    }
    virtual Model* createModel(const ModelDefinition&) { return new MoaModel(); }
    virtual void scale(boost::shared_ptr<LivingEntity>& entity, float)
    {
        const float size = entity->isBaby() ? 1.0f : 1.8f;
        GlStateManager::scalef(size, size, size);
    }
    virtual float getBob(boost::shared_ptr<LivingEntity>& entity, float partial) // how far the wings are up
    {
        const Moa* moa = static_cast<Moa*>(entity.get());
        return (sinf((moa->m_wingO + (moa->m_wing - moa->m_wingO) * partial) * 0.225f) + 1.0f)
               * (moa->m_spreadO + (moa->m_spread - moa->m_spreadO) * partial);
    }
};

// ---- its eggs

boost::shared_ptr<Moa> AddTameMoa(Level* level, const BlockPos& at, int colour, bool baby)
{
    boost::shared_ptr<Moa> moa(new Moa(level));
    moa->moveTo(at.x + 0.5, at.y, at.z + 0.5, level->mRandom->nextFloat() * 360.0f, 0.0f);
    moa->SetColour(colour);
    moa->Set(MOA_GROWN, true);
    moa->Set(MOA_HUNGRY, baby);
    moa->setAge(baby ? -24000 : 0);
    level->addEntity(moa);
    return moa;
}
int MoaEggColour(const not_null_ptr<ItemInstance>& item) // or -1
{
    for (int i = 0; i < 3; ++i)
        if (!item->isEmpty() && item->getItem() == s_moaEggs[i])
            return i;
    return -1;
}
bool IsIncubatorFuel(const not_null_ptr<ItemInstance>& item) { return !item->isEmpty() && item->getItem() == Item::byBlock(s_torch); }

// In creative mode it hatches at once, into a grown moa.
class MoaEgg : public Item
{
public:
    explicit MoaEgg(int colour) : m_colour(colour) {}
    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level, const BlockPos& pos,
                                                        InteractionHand::EInteractionHand hand, const Direction* direction,
                                                        float, float, float, bool simulate)
    {
        const BlockPos at = pos.relative(direction);
        if (!player->mAbilities.mInstabuild || !player->mayUseItemAt(at, direction, player->getItemInHand(hand)))
            return InteractionResult::eInteractionResult_Fail;
        if (level->mIsClientSide || simulate)
            return InteractionResult::eInteractionResult_Success;
        if (!level->canCreateMore(s_moaType, Level::eSpawnType_Egg))
            return InteractionResult::eInteractionResult_Fail;
        AddTameMoa(level, at, m_colour, false);
        return InteractionResult::eInteractionResult_Success;
    }

private:
    int m_colour;
};

// ---- the incubator: a furnace that takes only moa eggs and ambrosium torches, and gives nothing back

class IncubatorSlot : public Slot
{
public:
    IncubatorSlot(boost::shared_ptr<Container> container, int slot, int x, int y) : Slot(container, slot, x, y) {}
    virtual bool mayPlace(not_null_ptr<ItemInstance> item) { return mSlot == 0 ? MoaEggColour(item) >= 0 : IsIncubatorFuel(item); }
};
class IncubatorMenu : public FurnaceMenu
{
public:
    IncubatorMenu(boost::shared_ptr<Inventory> inventory, boost::shared_ptr<Container> container) : FurnaceMenu(inventory, container)
    {
        for (int i = 0; i < 2; ++i)
        {
            Slot* slot = new IncubatorSlot(container, i, m_slots[i]->mX, m_slots[i]->mY);
            slot->mIndex = i;
            delete m_slots[i];
            m_slots[i] = slot;
        }
    }
    virtual not_null_ptr<ItemInstance> quickMoveStack(boost::shared_ptr<Player> player, int index)
    {
        Slot* slot = m_slots.at(index);
        const int to = index < 3 ? -1 : MoaEggColour(slot->getItem()) >= 0 ? 0 : IsIncubatorFuel(slot->getItem()) ? 1 : -1;
        if (to < 0)
            return FurnaceMenu::quickMoveStack(player, index);
        const not_null_ptr<ItemInstance> item = slot->getItem(), before = item->copy();
        if (!moveItemStackTo(item, to, to + 1, false, true, true))
            return ItemInstance::EMPTY;
        if (item->getCount() == 0)
            slot->set(ItemInstance::EMPTY);
        else
            slot->setChanged();
        return before;
    }
};

AbstractProperty<bool>* s_incubatorLit = 0;

class Incubator : public FurnaceBlockEntity
{
public:
    virtual unsigned long long GetType() { return s_incubatorType; }
    virtual int getTypeId(bool) { return s_incubatorMenu; }
    virtual AbstractContainerMenu* createMenu(boost::shared_ptr<Inventory> inventory, boost::shared_ptr<Player>)
    {
        return new IncubatorMenu(inventory, boost::static_pointer_cast<FurnaceBlockEntity>(shared_from_this()));
    }
    virtual int getCookTime() { return 1000; }
    virtual bool canPlaceItem(int slot, not_null_ptr<ItemInstance> item)
    {
        return slot == 0 ? MoaEggColour(item) >= 0 : slot == 1 && IsIncubatorFuel(item);
    }
    virtual arrayWithLength<int> getSlotsForFace(const Direction* face) // hoppers
    {
        static int egg[] = {0}, fuel[] = {1};
        return arrayWithLength<int>(face == Direction::NORTH || face == Direction::SOUTH ? egg : fuel, 1);
    }
    virtual bool canTakeItemThroughFace(int, not_null_ptr<ItemInstance>, const Direction*) { return false; }
    virtual boost::shared_ptr<BlockEntity> clone()
    {
        boost::shared_ptr<Incubator> copy(new Incubator());
        BlockEntity::clone(copy);
        CompoundTag* tag = new CompoundTag();
        save(tag);
        copy->load(tag);
        delete tag;
        return copy;
    }
    virtual void tick()
    {
        if (mLevel == 0 || mLevel->mIsClientSide)
            return;
        const bool wasLit = isLit();
        const int colour = MoaEggColour(mItems[0]);
        bool changed = false;
        if (wasLit)
            --mLitTime;
        if (!isLit() && colour >= 0 && IsIncubatorFuel(mItems[1]))
        {
            mLitTime = mLitDuration = 500;
            mItems[1]->shrink(1);
            changed = true;
        }
        if (!isLit())
            mCookingProgress = std::max(0, mCookingProgress - 2);
        else if (colour < 0)
            mCookingProgress = 0;
        else if (++mCookingProgress >= getCookTime())
        {
            mCookingProgress = 0;
            const boost::shared_ptr<Moa> moa = AddTameMoa(mLevel, mPos.above(), colour, true);
            if (mItems[0]->hasCustomHoverName())
                moa->setCustomName(mItems[0]->getHoverNameUnfiltered(), mItems[0]->getOwnerUUID(),
                                   mItems[0]->wasCreatedByRestrictedPlayer());
            mItems[0]->shrink(1);
            changed = true;
        }
        if (wasLit != isLit())
        {
            mLevel->setBlock(mPos, s_incubator->defaultBlockState()->setValue(s_incubatorLit, isLit()), Block::UPDATE_ALL, false);
            changed = true;
        }
        if (changed)
            setChanged();
    }
};

class IncubatorBlock : public BaseEntityBlock
{
public:
    IncubatorBlock() : BaseEntityBlock(Material::STONE)
    {
        DerivedInit();
        registerDefaultState(mStateDefinition->any()->setValue(s_incubatorLit, false));
        const std::wstring& side = Sprite("incubator_side");
        setFaceTextures(Sprite("incubator_bottom"), Sprite("incubator_top"), side, side, side, side);
        setDestroyTime(2.0f);
        setSoundType(SoundType::STONE);
    }
    virtual BlockStateDefinition* createBlockStateDefinition()
    {
        static const Property* properties[] = {s_incubatorLit};
        return new BlockStateDefinition(this, properties, 1);
    }
    virtual const BlockState* getBlockState(int data) { return defaultBlockState()->setValue(s_incubatorLit, (data & 1) != 0); }
    virtual int convertBlockStateToLegacyData(const BlockState* state) { return state->getValue(s_incubatorLit) ? 1 : 0; }
    virtual EBlockRenderShape getRenderShape(const BlockState*) { return BLOCK_RENDER_MODEL; }
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int)
    {
        boost::shared_ptr<BlockEntity> made(new Incubator());
        made->setLevel(level);
        return made;
    }
    virtual bool TestUse() { return true; }
    virtual bool use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand, const Direction*, float, float, float, bool clientSide)
    {
        if (clientSide)
            return false;
        if (!level->mIsClientSide)
            if (const boost::shared_ptr<Incubator> incubator = boost::dynamic_pointer_cast<Incubator>(level->getBlockEntity(pos)))
                player->openContainer(incubator);
        return true;
    }
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& held)
    {
        return (held.m_bUseBlock || held.m_bUseItemOnBlock) && held.m_bCanPlace ? IDS_TOOLTIPS_USE : Block::GetInteractTooltip(held);
    }
    virtual void setPlacedBy(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<LivingEntity>,
                             not_null_ptr<ItemInstance> item)
    {
        const boost::shared_ptr<Incubator> incubator = boost::dynamic_pointer_cast<Incubator>(level->getBlockEntity(pos));
        if (incubator != 0 && item->hasCustomHoverName())
            incubator->setCustomName(item->getHoverNameUnfiltered(), item->getOwnerUUID(), item->wasCreatedByRestrictedPlayer(),
                                     item->wasCreatedOnHost());
    }
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state)
    {
        if (const boost::shared_ptr<Incubator> incubator = boost::dynamic_pointer_cast<Incubator>(level->getBlockEntity(pos)))
        {
            Containers::dropContents(level, pos, incubator);
            level->updateNeighbourForOutputSignal(pos, this);
        }
        BaseEntityBlock::onRemove(level, pos, state);
    }
    virtual bool hasAnalogOutputSignal(const BlockState*) { return true; }
    virtual int getAnalogOutputSignal(const BlockState*, Level* level, const BlockPos& pos)
    {
        return AbstractContainerMenu::getRedstoneSignalFromBlockEntity(level->getBlockEntity(pos));
    }
    virtual void animateTick(const BlockState* state, Level* level, const BlockPos& pos, Random* random)
    {
        if (!state->getValue(s_incubatorLit))
            return;
        const double x = pos.x + 0.5, y = pos.y + 1.0 + random->nextFloat() * 15.0 / 16.0, z = pos.z + 0.5;
        level->addParticle(PARTICLE_SMOKE, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
        level->addParticle(PARTICLE_FLAME, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
        if (random->nextDouble() < 0.1)
            level->playLocalSound(x, pos.y, z, SoundEvents::FURNACE_FIRE_CRACKLE, SoundSource::eSoundSource_Blocks, 1.0f, 1.0f,
                                  false, 16.0f);
    }
};

// The furnace's screen, with the incubator's menu in it and no slot for a result. It keeps the furnace's scene type:
// the game looks things up by that in tables that have no room for a mod's own.
struct FurnaceScreenData // as UIScene_FurnaceMenu.cpp has it
{
    boost::shared_ptr<Inventory> inventory;
    boost::shared_ptr<Container> container;
    int player;
    bool splitscreen;
};
class IncubatorScreen : public UIScene_FurnaceMenu
{
public:
    IncubatorScreen(int pad, void* data, UILayer* layer) : UIScene_FurnaceMenu(pad, data, layer)
    {
        const boost::shared_ptr<MultiplayerLocalPlayer> player = Minecraft::GetInstance()->mLocalPlayers[pad];
        delete m_menu;
        m_menu = player->mContainerMenu = new IncubatorMenu(player->mInventory, m_container);
        m_resultSlot.setVisible(false);
    }
};
void* MakeIncubatorScreen(int pad, void* data, void* layer) { return new IncubatorScreen(pad, data, static_cast<UILayer*>(layer)); }
int OpenIncubator(void* who, int id, int size, const wchar_t* title, int, void*)
{
    MultiplayerLocalPlayer* player = static_cast<MultiplayerLocalPlayer*>(who);
    FurnaceScreenData* data = new FurnaceScreenData(); // the screen deletes it
    data->inventory = player->mInventory;
    data->container.reset(new LocalMenuContainer(ClientboundContainerOpenPacket::FURNACE, title[0] ? title : L"Incubator", size));
    data->player = player->mUserIndex;
    data->splitscreen = gApp.GetLocalPlayerCount() > 1;
    if (!gConsoleUIController.NavigateToScene(player->mUserIndex, static_cast<EUIScene>(s_incubatorScreen), data, EUILayer_Scene,
                                              EUIGroup_PlayerDefault))
        return 0;
    player->mContainerMenu->m_containerId = id;
    gConsoleUIController.PlayUISFX(SoundEvents::UI_PRESS);
    return 1;
}

// ---- adding it all

void* MakeMoaSpawnEgg(int) { return (new SpawnEgg<Moa>())->setIconName(s_itemSprites["moa_spawn_egg"]); }
template <int COLOUR> void* MakeMoaEgg(int)
{
    return s_moaEggs[COLOUR] = (new MoaEgg(COLOUR))->setIconName(s_itemSprites[std::string(MOAS[COLOUR].name) + "_moa_egg"]);
}
void* MakeIncubatorBlock(int)
{
    s_incubatorLit = static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"lit"));
    return s_incubator = new IncubatorBlock();
}
void* MakeIncubator() { return new Incubator(); }
void RegisterMoa(const PcNativeRegister* reg)
{
    AddMob<Moa>(reg, "moa", "moa_spawn_egg", "Moa Spawn Egg", s_moaType, EntityType::PIG, MakeRenderer<MoaRenderer>, MakeMoaSpawnEgg);
    static const char* const names[] = {"blue_moa_egg", "white_moa_egg", "black_moa_egg"};
    static const char* const labels[] = {"Blue Moa Egg", "White Moa Egg", "Black Moa Egg"};
    static const PcNativeMakeItem make[] = {MakeMoaEgg<0>, MakeMoaEgg<1>, MakeMoaEgg<2>};
    static const char* const faces[] = {"incubator_side", "incubator_top", "incubator_bottom"};
    for (int i = 0; i < 3; ++i)
    {
        s_itemSprites[names[i]] = reg->addTexture(PC_NATIVE_ATLAS_ITEMS, names[i]);
        reg->addItem(names[i], labels[i], PC_NATIVE_TAB_MISC, make[i]);
        s_blockSprites[faces[i]] = reg->addTexture(PC_NATIVE_ATLAS_BLOCKS, faces[i]);
    }
    reg->addBlock("incubator", "Incubator", PC_NATIVE_TAB_DECORATION, MakeIncubatorBlock);
    s_incubatorType = reg->addBlockEntity("incubator", BlockEntityType::FURNACE, MakeIncubator);
}
void StartMoa(const PcNativeHost* host)
{
    s_moaState = SynchedEntityData::defineId<int>(s_moaType, EntityType::PIG, EntityDataSerializers::INT);
    s_incubatorMenu = host->addContainerType("incubator", OpenIncubator, 0);
    s_incubatorScreen = host->addScreen(MakeIncubatorScreen, 1);
}
void SpawnMoas(Level* level, int x, int z) { SpawnGroup<Moa>(level, x, z, 1 + level->mRandom->nextInt(3)); }
