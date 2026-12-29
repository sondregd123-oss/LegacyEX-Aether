// The aerbunny (Aerbunny, AerbunnyModel and AerbunnyRenderer.java, LGPL-3.0). Part of Aether.cpp.
// It sits on a player's head: they fall slowly and can hop in the air. The host says who wears one; the player's own
// game moves the player and tells the host of each hop.

unsigned long long s_bunnyType = 0;
const unsigned char BUNNY_PUFF = 70, BUNNY_CRY = 71; // entity events of its own

class BunnyMoveControl : public MoveControl
{
public:
    explicit BunnyMoveControl(Mob* mob) : MoveControl(mob) {}
    virtual void tick();
};

class BunnyFleeGoal : public Goal
{
public:
    explicit BunnyFleeGoal(class Aerbunny* bunny) : m_bunny(bunny) { setRequiredControlFlags(1); }
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void tick();
    virtual std::wstring getName() { return L"BunnyFlee"; }

private:
    Aerbunny* m_bunny;
};

// The game's own waits for a walked path, which one that hops seldom has.
class BunnyBreedGoal : public BreedGoal
{
public:
    explicit BunnyBreedGoal(Animal* bunny);
    virtual void tick()
    {
        const boost::shared_ptr<Animal> partner = mPartner.lock();
        mAnimal->getLookControl()->setLookAt(partner, 10.0f, static_cast<float>(mAnimal->getMaxHeadXRot()));
        mAnimal->getNavigation()->moveTo(partner, mSpeedModifier);
        if (++mTicks >= 60 && mAnimal->distanceToSqr(partner) < 9.0)
            breed();
    }
};

class Aerbunny : public Animal
{
public:
    explicit Aerbunny(Level* level)
        : Animal(level), m_puff(0), m_puffO(0), m_afraid(0), m_fastFall(false), m_falling(false), m_fellFrom(0.0)
    {
        fjDerivedCtorCalls();
        mSpawnableBlock = s_grass;
        setSize(0.6f, 0.5f);
        updateSize(false);
        getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(6.0);
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.28);
        setHealth(getMaxHealth());
        delete mMoveControl;
        mMoveControl = new BunnyMoveControl(this);
        static Item* berries[] = {s_blueBerry};
        mGoalSelector.addGoal(0, new FloatGoal(this), true);
        mGoalSelector.addGoal(1, new BunnyFleeGoal(this), true);
        mGoalSelector.addGoal(2, new BunnyBreedGoal(this), true);
        mGoalSelector.addGoal(3, new TemptGoal(this, 1.2, arrayWithLength<Item*>(berries, 1), false, arrayWithLength<int>()),
                              true);
        mGoalSelector.addGoal(4, new LookAtPlayerGoal(this, typeid(Player), 6.0f), true);
        mGoalSelector.addGoal(5, new RandomStrollGoal(this, 1.0, 80), true);
    }
    virtual unsigned long long GetType() { return s_bunnyType; }
    virtual bool isFood(const not_null_ptr<ItemInstance>& item) { return item->getItem() == s_blueBerry; }
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob>)
    {
        return boost::shared_ptr<Aerbunny>(new Aerbunny(mLevel));
    }
    virtual void dropAllDeathLoot(bool byPlayer, int looting, const DamageSource* source)
    {
        Animal::dropAllDeathLoot(byPlayer, looting, source);
        const int strings = mRandom->nextInt(3) + mRandom->nextInt(looting + 1);
        if (strings > 0)
            spawnAtLocation(Items::string, strings);
    }
    virtual const SoundEvent* getHurtSound(const DamageSource*) { return s_voices[BUNNY_HURT_SOUND].event; }
    virtual const SoundEvent* getDeathSound() { return s_voices[BUNNY_DEATH_SOUND].event; }

    Player* Wearer()
    {
        const boost::shared_ptr<Entity> on = getVehicle();
        return on && Entity::instanceof(on, EntityType::PLAYER) ? static_cast<Player*>(on.get()) : 0;
    }
    void Puff() { mLevel->broadcastEntityEvent(shared_from_this(), BUNNY_PUFF, 0); }
    void Hop() // in the air, while it walks
    {
        if (mYd < 0.0)
            Puff();
        mYd = 0.25;
        mHasImpulse = true;
    }

    virtual void tick()
    {
        Animal::tick();
        mFallDistance = 0.0f;
        if (m_fastFall) // just taken off a head
            m_fastFall = !mOnGround;
        else if (mYd < -0.1)
        {
            mYd = -0.1;
            mHasImpulse = true;
        }
        m_puffO = m_puff;
        m_puff -= m_puff > 0;
        m_afraid -= m_afraid > 0;
        if (Player* player = Wearer())
            OnHead(player);
    }
    virtual void travel(float strafe, float up, float forward)
    {
        mFlyingSpeed = getSpeed() * 0.216f;
        Animal::travel(strafe, up, forward);
    }
    virtual void handleEntityEvent(unsigned char event, int data)
    {
        if (event != BUNNY_PUFF && event != BUNNY_CRY)
        {
            Animal::handleEntityEvent(event, data);
            return;
        }
        if (event == BUNNY_PUFF)
            m_puff = m_puffO = 11;
        for (int i = 0; i < (event == BUNNY_PUFF ? 5 : 2); ++i)
            mLevel->addParticle(event == BUNNY_PUFF ? PARTICLE_EXPLODE : PARTICLE_SPLASH,
                                mX + (mRandom->nextFloat() - 0.5f) * mBbWidth, mY + mRandom->nextFloat() * mBbHeight,
                                mZ + (mRandom->nextFloat() - 0.5f) * mBbWidth, 0.0, 0.0, 0.0, arrayWithLength<int>());
    }
    virtual bool hurt(const DamageSource* source, float damage)
    {
        const boost::shared_ptr<Entity> by = source->getEntity();
        if (by && by == getVehicle())
            return false;
        const bool hurts = Animal::hurt(source, damage);
        if (hurts && Entity::instanceof(by, EntityType::PLAYER))
            m_afraid = 100 + mRandom->nextInt(50);
        return hurts;
    }

    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& held)
    {
        const unsigned int tip = Animal::GetInteractTooltip(held);
        return static_cast<int>(tip) > 0 || isBaby() ? tip : isPassenger() ? IDS_TOOLTIPS_DISMOUNT : IDS_TOOLTIPS_MOUNT;
    }
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
    {
        const boost::shared_ptr<Entity> on = getVehicle();
        if ((on && on.get() != player.get()) || player->getItemInHand(hand)->getItem() == Items::nameTag)
            return false;
        if (!player->isSneaking() && Animal::mobInteract(player, hand))
            return true;
        if (isBaby() || isInWall() || (!on && player->isVehicle()))
            return false;
        if (mLevel->mIsClientSide)
            return true; // the host decides and tells everyone
        if (on)
        {
            stopRiding();
            m_fastFall = true;
            mXd = player->mXd * 5.0;
            mYd = player->mYd * 0.5 + 0.5;
            mZd = player->mZd * 5.0;
            mHasImpulse = true;
        }
        else if (startRiding(player))
        {
            TellWearer(player);
            playSound(s_voices[BUNNY_LIFT_SOUND].event, 1.0f, (mRandom->nextFloat() - mRandom->nextFloat()) * 0.2f + 1.0f);
        }
        return true;
    }
    virtual void stopRiding()
    {
        const boost::shared_ptr<Entity> on = getVehicle();
        Animal::stopRiding();
        if (on && !mLevel->mIsClientSide)
            TellWearer(on);
    }
    // The game tells everyone but the player themselves who sits on them.
    static void TellWearer(const boost::shared_ptr<Entity>& on)
    {
        ServerPlayer* player = dynamic_cast<ServerPlayer*>(on.get());
        if (player != 0 && player->mConnection && !player->hasDisconnected())
            player->mConnection->send(boost::shared_ptr<Packet>(new ClientboundSetPassengersPacket(on)));
    }
    // The game saves no passengers of a player: the bunny would be gone after quitting with it on.
    virtual bool save(CompoundTag* tag) { return Wearer() != 0 ? saveAsPassenger(tag) : Animal::save(tag); }

    virtual double getRidingHeight()
    {
        Player* player = Wearer();
        return player != 0 ? player->mBbHeight - player->getRideHeight() : Animal::getRidingHeight();
    }
    virtual bool isInWall() { return !isPassenger() && Animal::isInWall(); }
    virtual bool isPushable(boost::shared_ptr<Entity> entity) { return !isPassenger() && Animal::isPushable(entity); }
    // A player can't point at what rides with them. The one on their own head can be taken off, so there it counts as on
    // its own, but only while they look up at it.
    virtual boost::shared_ptr<Entity> getRootVehicle()
    {
        return OnOwnHead() ? shared_from_this() : Animal::getRootVehicle();
    }
    virtual bool isPickable()
    {
        return Animal::isPickable() && (!OnOwnHead() || Wearer()->getViewVector(1.0f)->y > 0.57);
    }

    int m_puff, m_puffO;
    int m_afraid;

private:
    bool OnOwnHead() { return mLevel->mIsClientSide && dynamic_cast<MultiplayerLocalPlayer*>(Wearer()) != 0; }
    void OnHead(Player* player)
    {
        mYRot = mYBodyRot = player->mYRot;
        mYRotO = mYBodyRotO = player->mYRotO;
        mXRot = player->mXRot;
        mXRotO = player->mXRotO;
        mYHeadRot = player->mYHeadRot;
        mYHeadRotO = player->mYHeadRotO;
        player->mFallDistance = 0.0f;
        if (!mLevel->mIsClientSide)
        {
            Block* in = mLevel->getBlock(BlockPos(Mth::floor(player->mX), Mth::floor(player->mY), Mth::floor(player->mZ)));
            if (ServerPlayer* server = dynamic_cast<ServerPlayer*>(player))
                server->mConnection->mAboveGroundTickCount = 0; // no "flying is not enabled"
            // the game's own portals take nobody who carries something
            if (!player->isAlive() || player->isSpectator() || player->isFallFlying() || player->isUnderLiquid(Material::WATER)
                || in == Blocks::portal || in == Blocks::end_portal)
                stopRiding();
            return;
        }
        if (!OnOwnHead())
            return;
        if (player->mOnGround || player->isFallFlying() || player->mAbilities.mFlying || player->isInWater() || player->isInLava())
        {
            m_falling = false;
            return;
        }
        player->mYd += 0.05;
        if (player->mYd > 0.0)
            return;
        if (!m_falling)
        {
            m_falling = true;
            m_fellFrom = player->mY;
        }
        if (player->mJumping && player->mY < m_fellFrom - 1.1) // only below the last hop: no climbing
        {
            player->mYd = 0.125;
            m_falling = false;
            s_host->sendToHost("bunny_puff", "", 1);
        }
    }

    bool m_fastFall, m_falling;
    double m_fellFrom;
};

boost::shared_ptr<Aerbunny> WornBunny(Entity* player)
{
    const std::vector<boost::weak_ptr<Entity> >& on = *player->getPassengers();
    for (size_t i = 0; i < on.size(); ++i)
    {
        const boost::shared_ptr<Entity> rider = on[i].lock();
        if (rider && rider->GetType() == s_bunnyType)
            return boost::static_pointer_cast<Aerbunny>(rider);
    }
    return boost::shared_ptr<Aerbunny>();
}

void OnMessage(void* player, const char* channel, const void*, int, void*)
{
    if (player == 0 || strcmp(channel, "bunny_puff") != 0)
        return;
    if (const boost::shared_ptr<Aerbunny> bunny = WornBunny(static_cast<ServerPlayer*>(player)))
        bunny->Puff();
}

void BunnyMoveControl::tick()
{
    if (mMob->isPassenger())
    {
        mMob->setZza(0.0f);
        return;
    }
    MoveControl::tick();
    if (mMob->mZza == 0.0f)
        return;
    if (mMob->mOnGround)
    {
        mMob->getJumpControl()->jump();
        return;
    }
    const BlockPos at(Mth::floor(mMob->mX), Mth::floor(mMob->mBoundingBox->mMinY), Mth::floor(mMob->mZ));
    if (!mMob->mHorizontalCollision && !mMob->mLevel->isEmptyBlock(at.below()) && mMob->mLevel->isEmptyBlock(at.above())
        && mMob->mLevel->isEmptyBlock(at.above(2)))
        static_cast<Aerbunny*>(mMob)->Hop();
}

BunnyBreedGoal::BunnyBreedGoal(Animal* bunny) : BreedGoal(bunny, 1.0, typeid(Aerbunny)) {}

bool BunnyFleeGoal::canUse() { return m_bunny->m_afraid > 0 && !m_bunny->isPassenger(); }
bool BunnyFleeGoal::canContinueToUse()
{
    return !m_bunny->isPassenger() && !m_bunny->getNavigation()->isDone() && m_bunny->getRandom()->nextInt(20) != 0;
}
void BunnyFleeGoal::start()
{
    const boost::shared_ptr<Player> from = m_bunny->mLevel->getNearestPlayer(m_bunny->shared_from_this(), 12.0, -1.0);
    if (!from)
        return;
    const double angle = atan2(m_bunny->mX - from->mX, m_bunny->mZ - from->mZ)
                         + (m_bunny->getRandom()->nextFloat() * 2.0f - 1.0f) * 0.75;
    m_bunny->getNavigation()->moveTo(m_bunny->mX + sin(angle) * 8.0, m_bunny->mY, m_bunny->mZ + cos(angle) * 8.0, 1.3);
}
void BunnyFleeGoal::tick()
{
    if (m_bunny->getRandom()->nextInt(4) == 0)
        m_bunny->mLevel->broadcastEntityEvent(m_bunny->shared_from_this(), BUNNY_CRY, 0);
}

// ---- it goes where its player goes

// A world without players does not clear away who left it. Coming back there, an animal would be taken for a copy and lost.
boost::shared_ptr<Entity> SendTo(const boost::shared_ptr<Entity>& entity, int dimension)
{
    ServerLevel* to = gMinecraftServer->getLevel(dimension);
    if (to->entitiesByUuid.count(entity->getUUID()) != 0)
    {
        const boost::shared_ptr<Entity> old = to->entitiesByUuid.at(entity->getUUID());
        if (old->mRemoved)
            to->removeEntityImmediately(old);
    }
    return entity->changeDimension(dimension);
}

struct Follower
{
    boost::shared_ptr<Aerbunny> bunny;
    boost::shared_ptr<ServerPlayer> player;
    bool falling;
};
std::vector<Follower> s_followers;

// Before the player leaves; the bunny comes after once the world is done with its tick.
void BringBunny(const boost::shared_ptr<ServerPlayer>& player, bool falling)
{
    const Follower next = {WornBunny(player.get()), player, falling};
    if (!next.bunny)
        return;
    next.bunny->stopRiding();
    s_followers.push_back(next);
}

void MoveFollowers(bool& leaving, bool& falling)
{
    std::vector<Follower> going;
    going.swap(s_followers);
    for (size_t i = 0; i < going.size(); ++i)
    {
        const Follower& f = going[i];
        if (f.bunny->mRemoved || f.player->hasDisconnected() || f.bunny->mDimension == f.player->mDimension)
            continue;
        leaving = f.bunny->mDimension == HOST_ID;
        falling = f.falling;
        const boost::shared_ptr<Entity> there = SendTo(f.bunny, f.player->mDimension);
        leaving = falling = false;
        if (!there)
            continue;
        there->moveTo(f.player->mX, f.player->mY, f.player->mZ, f.player->mYRot, 0.0f);
        if (there->startRiding(f.player))
            Aerbunny::TellWearer(f.player);
    }
}

// ---- how it looks

class AerbunnyModel : public Model
{
public:
    AerbunnyModel()
    {
        m_head = Part(0, 0, -2.0f, -1.0f, -4.0f, 4, 4, 6, 0.0f, 15.0f, -4.0f);
        m_head->addChild(Part(14, 0, -2.0f, -5.0f, -3.0f, 1, 4, 2));
        m_head->addChild(Part(14, 0, 1.0f, -5.0f, -3.0f, 1, 4, 2));
        m_head->addChild(Part(20, 0, -4.0f, 0.0f, -3.0f, 2, 3, 2));
        m_head->addChild(Part(20, 0, 2.0f, 0.0f, -3.0f, 2, 3, 2));
        m_body = Part(0, 10, -3.0f, -4.0f, -3.0f, 6, 8, 6, 0.0f, 16.0f, 0.0f);
        m_body->addChild(Part(0, 24, -2.0f, 4.0f, -2.0f, 4, 3, 4));
        m_leg[0] = Part(24, 16, 0.0f, 0.0f, -1.0f, 2, 2, 2, -3.0f, -3.0f, -3.0f);
        m_leg[1] = Part(24, 16, -2.0f, 0.0f, -1.0f, 2, 2, 2, 3.0f, -3.0f, -3.0f);
        m_leg[2] = Part(16, 24, 0.0f, 0.0f, -4.0f, 2, 2, 4, -3.0f, 4.0f, -3.0f);
        m_leg[3] = Part(16, 24, -2.0f, 0.0f, -4.0f, 2, 2, 4, 3.0f, 4.0f, -3.0f);
        for (int i = 0; i < 4; ++i)
            m_body->addChild(m_leg[i]);
        m_puff = Part(29, 0, -3.5f, -3.5f, -3.5f, 7, 7, 7);
        m_body->mXRot = m_puff->mXRot = 1.5707964f;
    }
    virtual void prepareMobModel(boost::shared_ptr<LivingEntity>& entity, float, float, float partial)
    {
        const Aerbunny* bunny = static_cast<Aerbunny*>(entity.get());
        m_size = 1.0f + (bunny->m_puffO + (bunny->m_puff - bunny->m_puffO) * partial) / 40.0f;
    }
    virtual void render(boost::shared_ptr<Entity>&, float swing, float amount, float, float yaw, float pitch, float scale,
                        bool list)
    {
        m_head->mXRot = pitch * 0.017453292f;
        m_head->mYRot = yaw * 0.017453292f;
        for (int i = 0; i < 4; ++i)
            m_leg[i]->mXRot = cosf(swing * 0.6662f + (i < 2 ? 0.0f : 3.1415927f)) * (i < 2 ? 1.0f : 1.2f) * amount - m_body->mXRot;
        m_head->render(scale, list, false);
        m_body->render(scale, list, false);
        GlStateManager::pushMatrix();
        GlStateManager::translatef(0.0f, 1.0f, 0.0f);
        GlStateManager::scalef(m_size, m_size, m_size);
        m_puff->render(scale, list, false);
        GlStateManager::popMatrix();
    }

private:
    ModelPart* Part(int u, int v, float x, float y, float z, int w, int h, int d, float px = 0.0f, float py = 0.0f, float pz = 0.0f)
    {
        ModelPart* part = new ModelPart(this, u, v);
        part->addBox(x, y, z, w, h, d);
        part->setPos(px, py, pz);
        return part;
    }
    ModelPart *m_head, *m_body, *m_puff, *m_leg[4];
    float m_size;
};

class AerbunnyRenderer : public MobRenderer
{
public:
    explicit AerbunnyRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new AerbunnyModel(), 0.3f) {}
    using MobRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>&)
    {
        BindPicture(this, "entity/aerbunny/aerbunny.png");
        return true;
    }
    virtual Model* createModel(const ModelDefinition&) { return new AerbunnyModel(); }
    virtual void scale(boost::shared_ptr<LivingEntity>& entity, float)
    {
        if (entity->isBaby())
            GlStateManager::scalef(0.5f, 0.5f, 0.5f);
        GlStateManager::translatef(0.0f, 0.2f, 0.0f);
    }
    virtual void setupRotations(boost::shared_ptr<LivingEntity>& entity, float age, float yaw, float partial)
    {
        MobRenderer::setupRotations(entity, age, yaw, partial);
        if (!entity->mOnGround && !entity->isPassenger()) // leans with its jump
            GlStateManager::rotatef(static_cast<float>(Mth::clamp(static_cast<float>(entity->mYd) * 30.0f, -15.0f, 15.0f)), -1.0f, 0.0f, 0.0f);
    }
};

void* MakeBunnyEgg(int) { return (new SpawnEgg<Aerbunny>())->setIconName(s_itemSprites["aerbunny_spawn_egg"]); }
void RegisterBunny(const PcNativeRegister* reg)
{
    AddMob<Aerbunny>(reg, "aerbunny", "aerbunny_spawn_egg", "Aerbunny Spawn Egg", s_bunnyType,
                     EntityType::ANIMAL | EntityType::CREATURE_CATEGORY, MakeRenderer<AerbunnyRenderer>, MakeBunnyEgg);
}
void SpawnBunnies(Level* level, int x, int z) { SpawnGroup<Aerbunny>(level, x, z, 3); }
