// The slider, the bronze dungeon's boss, and its room (Slider.java and its goals, AetherBossMob.java and the slider's
// loot table, LGPL-3.0). Part of Aether.cpp.

Item* s_bronzeKey;
unsigned long long s_sliderType = 0;
const EntityDataAccessor<int>* s_sliderState = 0; // 1 while it is awake, and twice the side it was last hit on
const wchar_t* const BRONZE_LOCK = L"aether:bronze_dungeon_key";

const Direction* LongestWay(double x, double y, double z)
{
    if (fabs(y) > fabs(x) && fabs(y) > fabs(z))
        return y > 0 ? Direction::UP : Direction::DOWN;
    if (fabs(x) > fabs(z))
        return x > 0 ? Direction::EAST : Direction::WEST;
    return z > 0 ? Direction::SOUTH : Direction::NORTH;
}

// What it goes around: the walls of its own room, and all that nothing can break.
bool StopsSlider(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    Block* block = state->getBlock();
    return block == s_trappedCarved || block == s_trappedSentry || block->getDestroySpeed(state, level, pos) < 0.0f;
}
bool SliderBreaks(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    return state->getMaterial() != Material::AIR && !StopsSlider(level, pos)
           && state->getBlock()->getDestroySpeed(state, level, pos) < 100.0f;
}

// Asleep and solid until a pickaxe hits it. Then it slides at players, one axis at a time and ever faster, and breaks
// what is in its way. Its room closes for the fight and opens again when nobody is left in it, or when it is dead.
class Slider : public PathfinderMob
{
public:
    explicit Slider(Level* level)
        : PathfinderMob(level), m_room(0, -1, 0), m_tilt(0.0f), m_moving(false), m_hasPoint(false), m_velocity(0.0f), m_way(0),
          m_delay(10), m_cooldown(0), m_quiet(0), m_bar(new ServerBossEvent(-1, L"Slider", BossEvent::RED, BossEvent::PROGRESS))
    {
        mEntityData->createDateItem(s_sliderState, 0);
        fjDerivedCtorCalls();
        setSize(2.0f, 2.0f);
        getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(400.0);
        getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(64.0);
        setHealth(getMaxHealth());
        mFireImmune = true;
        mExperienceReward = 50;
        setPersistenceRequired(true);
        m_bar->setVisible(false);
    }
    virtual ~Slider() { delete m_bar; }
    virtual unsigned long long GetType() { return s_sliderType; }
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* group, const std::wstring& name)
    {
        group = PathfinderMob::finalizeMobSpawn(difficulty, group, name);
        moveTo(Mth::floor(mX), mY, Mth::floor(mZ), 0.0f, 0.0f); // in line with the blocks
        return group;
    }

    bool Awake() { return (mEntityData->get(s_sliderState) & 1) != 0; }
    int Side() { return mEntityData->get(s_sliderState) >> 1; } // 0 and 1: x, 2 and 3: z
    bool Critical() { return getHealth() <= getMaxHealth() / 4.0f; }
    void SetRoom(const BlockPos& corner)
    {
        m_room = corner;
        moveTo(corner.x + 8.0, corner.y + 2.0, corner.z + 8.0, 0.0f, 0.0f);
    }
    bool InRoom(Entity* entity) // one from a spawn egg has no room
    {
        if (m_room.y < 0)
            return distanceToSqr(entity->mX, entity->mY, entity->mZ) < 64.0 * 64.0;
        const double x = entity->mX - m_room.x, y = entity->mY - m_room.y, z = entity->mZ - m_room.z;
        // whoever stands on the floor can be a hair below it
        return x >= 1.0 && x <= AetherDungeon::BOSS_WIDTH - 1.0 && y >= 0.5 && y <= AetherDungeon::BOSS_HEIGHT - 1.0 && z >= 1.0
               && z <= AetherDungeon::BOSS_WIDTH - 1.0;
    }

    virtual bool hurt(const DamageSource* source, float amount)
    {
        if (mLevel->mIsClientSide)
            return false;
        if (source->isBypassInvul())
            return PathfinderMob::hurt(source, amount);
        const boost::shared_ptr<Entity> direct = source->getDirectEntity();
        const boost::shared_ptr<LivingEntity> attacker = boost::dynamic_pointer_cast<LivingEntity>(source->getEntity());
        if (direct == 0 || attacker == 0 || mLevel->getDifficulty() == Difficulty::PEACEFUL)
            return false;
        if (!InRoom(attacker.get()))
            return Tell(attacker, L"You are too far away to hurt it.");
        if (direct != attacker)
        {
            direct->mXd = -direct->mXd;
            direct->mYd = -direct->mYd;
            direct->mZd = -direct->mZd;
        }
        if (direct != attacker || dynamic_cast<PickaxeItem*>(attacker->getMainHandItem()->getItem()) == 0)
            return Tell(attacker, L"That does nothing to stone. A pickaxe might.");
        if (!PathfinderMob::hurt(source, amount) || getHealth() <= 0.0f)
            return false;
        if (!Awake())
            Start();
        mXd *= 0.75;
        mYd *= 0.75;
        mZd *= 0.75;
        const double x = mX - attacker->mX, z = mZ - attacker->mZ;
        const int side = fabs(x) > fabs(z) ? (x > 0) : 2 + (z > 0);
        mEntityData->set(s_sliderState, side * 2 + 1, true);
        m_anger[attacker->mId] += amount;
        float most = 0.0f;
        for (std::map<int, float>::iterator it = m_anger.begin(); it != m_anger.end(); ++it)
        {
            const boost::shared_ptr<LivingEntity> one = boost::dynamic_pointer_cast<LivingEntity>(mLevel->getEntity(it->first));
            if (it->second > most && Fights(one))
                most = it->second, setTarget(one);
        }
        return true;
    }
    virtual void handleEntityEvent(unsigned char event, int data)
    {
        if (event == EntityEvent::HURT)
            m_tilt = 0.7f - getHealth() / 875.0f;
        PathfinderMob::handleEntityEvent(event, data);
    }

    virtual void tick()
    {
        m_tilt *= 0.78f;
        PathfinderMob::tick();
        if (!mLevel->mIsClientSide)
            Evaporate();
    }
    virtual void customServerAiStep()
    {
        PathfinderMob::customServerAiStep();
        if (Awake() && getHealth() > 0.0f)
            Act();
        m_bar->setPercent(getHealth() / getMaxHealth());
        bool left = true;
        for (size_t i = 0; i < mLevel->mPlayers.size(); ++i)
        {
            const boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(mLevel->mPlayers[i]);
            if (player == 0)
                continue;
            if (player->isAlive() && !player->isSpectator() && InRoom(player.get()))
                left = false, m_bar->addPlayer(player, 0);
            else
                m_bar->removePlayer(player);
        }
        if (Awake() && getHealth() > 0.0f && m_room.y >= 0 && (left || !InRoom(this)))
            Reset();
        m_delay = std::max(0, m_delay - 1);
        m_cooldown = std::max(0, m_cooldown - 1);
        m_quiet = std::max(0, m_quiet - 1);
        if (mTickCount % 20 == 0) // it forgets
            for (std::map<int, float>::iterator it = m_anger.begin(); it != m_anger.end();)
                if ((it->second -= 1.0f) <= 0.0f)
                    m_anger.erase(it++);
                else
                    ++it;
    }
    virtual void travel(float, float, float) // no gravity and no friction
    {
        if (!mLevel->mIsClientSide)
            move(eMoverType_Self, mXd, mYd, mZd, false);
    }

    virtual void die(const DamageSource* source)
    {
        if (mDead)
            return;
        Stop();
        for (int i = 0; mLevel->mIsClientSide && i < 16; ++i)
            mLevel->addParticle(PARTICLE_EXPLODE, mX + Spread(), mY + 1.75 + Spread(), mZ + Spread(), 0.0, 0.0, 0.0, arrayWithLength<int>());
        PathfinderMob::die(source);
        if (mLevel->mIsClientSide)
            return;
        m_bar->setPercent(0.0f);
        ChangeRoom(DEAD);
    }
    virtual void dropAllDeathLoot(bool, int, const DamageSource*)
    {
        spawnAtLocation(s_bronzeKey, 1);
        spawnAtLocation(Item::byBlock(s_carved), 7 + mRandom->nextInt(3));
    }
    virtual void stopSeenByPlayer(boost::shared_ptr<ServerPlayer> player)
    {
        PathfinderMob::stopSeenByPlayer(player);
        m_bar->removePlayer(player);
    }

    virtual void addAdditonalSaveData(CompoundTag* tag)
    {
        PathfinderMob::addAdditonalSaveData(tag);
        tag->putBoolean(L"Awake", Awake());
        tag->putInt(L"RoomX", m_room.x);
        tag->putInt(L"RoomY", m_room.y);
        tag->putInt(L"RoomZ", m_room.z);
    }
    virtual void readAdditionalSaveData(CompoundTag* tag)
    {
        PathfinderMob::readAdditionalSaveData(tag);
        if (tag->contains(L"RoomY"))
            m_room = BlockPos(tag->getInt(L"RoomX"), tag->getInt(L"RoomY"), tag->getInt(L"RoomZ"));
        SetAwake(tag->getBoolean(L"Awake"));
    }

    virtual AABB* getCollideBox() { return Awake() ? 0 : mBoundingBox; }
    virtual bool isPushable(boost::shared_ptr<Entity>) { return false; }
    virtual void push(boost::shared_ptr<Entity>) {}
    virtual void push(double, double, double) {}
    virtual void pushEntities() {}
    virtual void knockback(boost::shared_ptr<Entity>, float, double, double) {}
    virtual void causeFallDamage(float, float) {}
    virtual void thunderHit(const LightningBolt*) {}
    virtual void makeStuckInWeb(float) {}
    virtual void checkDespawn() {}
    virtual bool removeWhenFarAway() { return false; }
    virtual bool ignoreExplosion() { return true; }
    virtual bool displayFireAnimation() { return false; }
    virtual bool isPushedByWater() { return false; }
    virtual bool canRide(boost::shared_ptr<Entity>) { return false; }
    virtual bool canChangeDimensions() { return false; }
    virtual SoundSource::ESoundSource getSoundSource() { return SoundSource::eSoundSource_Hostile; }
    virtual const SoundEvent* getAmbientSound() { return 0; }
    virtual const SoundEvent* getHurtSound(const DamageSource*) { return SoundEvents::STONE_BREAK; }
    virtual const SoundEvent* getDeathSound() { return s_voices[SLIDER_DEATH_SOUND].event; }

    BlockPos m_room; // its lowest corner; y is -1 without one
    float m_tilt;    // from the last hit, on the players' side

private:
    enum Change { SHUT, OPEN, DEAD };

    void SetAwake(bool awake)
    {
        mEntityData->set(s_sliderState, awake ? 1 : 0, true);
        m_bar->setVisible(awake);
    }
    void Start()
    {
        Sound(s_voices[SLIDER_AWAKE_SOUND].event);
        setHealth(getMaxHealth());
        SetAwake(true);
        ChangeRoom(SHUT);
    }
    void Reset()
    {
        Stop();
        SetAwake(false);
        setTarget(boost::shared_ptr<LivingEntity>());
        m_anger.clear();
        SetRoom(m_room);
        ChangeRoom(OPEN);
    }
    void ChangeRoom(Change change)
    {
        if (m_room.y < 0)
            return;
        const int wide = AetherDungeon::BOSS_WIDTH - 1, high = AetherDungeon::BOSS_HEIGHT - 1;
        for (int x = 0; x <= wide; ++x)
            for (int z = 0; z <= wide; ++z)
                for (int y = 0; y <= high; ++y)
                {
                    const BlockPos at = m_room.offset(x, y, z);
                    Block* block = mLevel->getBlock(at);
                    Block* now = block;
                    if (change == SHUT && y > 0 && (x == 0 || x == wide || z == 0 || z == wide) && mLevel->isEmptyBlock(at))
                        now = s_bossDoorway;
                    else if (change != SHUT && block == s_bossDoorway)
                        now = Blocks::air;
                    else if (change == DEAD && y == 1 && x == 7 && z == 7) // off the chest under the altar
                        now = Blocks::air;
                    else if (change == DEAD && (block == s_lockedCarved || block == s_lockedSentry))
                        now = block == s_lockedCarved ? s_carved : s_sentryStone;
                    if (now != block)
                        mLevel->setBlock(at, now->defaultBlockState(), Block::UPDATE_ALL, false);
                }
    }

    bool Fights(const boost::shared_ptr<LivingEntity>& one)
    {
        const Player* player = dynamic_cast<Player*>(one.get());
        return one != 0 && one->isAlive() && InRoom(one.get())
               && (player == 0 || (!one->isCreative() && !const_cast<Player*>(player)->isSpectator()));
    }
    bool Tell(const boost::shared_ptr<LivingEntity>& who, const wchar_t* what)
    {
        const boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(who);
        if (player != 0 && player->mConnection != 0 && m_quiet == 0)
        {
            m_quiet = 15;
            player->mConnection->send(boost::shared_ptr<Packet>(
                new ClientboundChatPacket(what, ClientboundChatPacket::eChatPacketMessage_Text, -1)));
        }
        return false;
    }
    double Spread() { return (mRandom->nextFloat() - mRandom->nextFloat()) * 1.5; }
    void Sound(const SoundEvent* sound) { playSound(sound, 2.5f, 1.0f / (mRandom->nextFloat() * 0.2f + 0.9f)); }
    int NewDelay() { return Critical() ? 1 + mRandom->nextInt(10) : 2 + mRandom->nextInt(14); }

    void Stop()
    {
        m_delay = NewDelay();
        m_moving = m_hasPoint = false;
        m_velocity = 0.0f;
        mXd = mYd = mZd = 0.0;
    }
    void GoTo(double x, double y, double z)
    {
        m_hasPoint = true;
        m_point[0] = x;
        m_point[1] = y;
        m_point[2] = z;
    }

    // The Aether's six goals in their order. Like any mob's they are chosen every other tick.
    void Act()
    {
        boost::shared_ptr<LivingEntity> target = getTarget();
        if (!Fights(target))
        {
            target.reset();
            double nearest = 64.0 * 64.0;
            for (size_t i = 0; i < mLevel->mPlayers.size(); ++i)
            {
                const double far = distanceToSqr(mLevel->mPlayers[i]->mX, mLevel->mPlayers[i]->mY, mLevel->mPlayers[i]->mZ);
                if (far < nearest && Fights(mLevel->mPlayers[i]))
                    nearest = far, target = mLevel->mPlayers[i];
            }
            setTarget(target);
        }
        if ((mTickCount + mId) % 2 == 0)
        {
            if (m_moving && (m_delay > 0 || (target == 0 && !m_hasPoint) || mHorizontalCollision || mVerticalCollision))
                Stop();
            Crush(target);
            if (m_delay == 1 && target != 0)
            {
                if (m_cooldown > 0)
                    BackOff(target);
                if (!m_hasPoint && (m_way == 0 || m_way->getStepY() == 0) && mRandom->nextInt(3) == 0)
                    UpOrDown(target);
                if (m_way != 0 && m_way->getStepY() == 0)
                    OverWalls(target);
            }
            if (!m_moving && m_delay == 0 && (target != 0 || m_hasPoint))
            {
                m_moving = true;
                m_way = 0;
                Sound(s_voices[SLIDER_MOVE_SOUND].event);
            }
        }
        if (m_cooldown == 0 || sqrt(mXd * mXd + mYd * mYd + mZd * mZd) > 0.08)
            Collide();
        if (m_moving)
            Slide(target);
    }

    void Collide()
    {
        const std::vector<boost::shared_ptr<Entity> > near = *mLevel->getEntities(shared_from_this(), mBoundingBox->grow(0.1), 0);
        for (size_t i = 0; i < near.size(); ++i)
        {
            Entity* one = near[i].get();
            EntityDamageSource* source = DamageSource::CreateMobAttack(boost::static_pointer_cast<LivingEntity>(shared_from_this()));
            const bool hit = dynamic_cast<LivingEntity*>(one) != 0 && one->hurt(source, 6.0f);
            delete source;
            if (!hit && (one->isCreative() || dynamic_cast<Slider*>(one) != 0))
                continue;
            one->mXd = (hit ? one->mXd : mXd) * 4.0;
            one->mYd = (hit ? one->mYd : mYd) + 0.25;
            one->mZd = (hit ? one->mZd : mZd) * 4.0;
            if (!hit)
                continue;
            one->mHurtMarked = true;
            m_delay = NewDelay();
            m_cooldown = 20;
            m_way = 0;
            mXd = mYd = mZd = 0.0;
            Sound(s_voices[SLIDER_HIT_SOUND].event);
        }
    }

    void Crush(const boost::shared_ptr<LivingEntity>& target)
    {
        if (!mLevel->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING)
            || (!mHorizontalCollision && !mVerticalCollision && !BlocksBetween(target)))
            return;
        bool crushed = false;
        for (int x = Mth::floor(mBoundingBox->mMinX - 0.2); x <= Mth::floor(mBoundingBox->mMaxX + 0.2); ++x)
            for (int y = Mth::floor(mBoundingBox->mMinY - 0.2); y <= Mth::floor(mBoundingBox->mMaxY + 0.2); ++y)
                for (int z = Mth::floor(mBoundingBox->mMinZ - 0.2); z <= Mth::floor(mBoundingBox->mMaxZ + 0.2); ++z)
                {
                    const AetherDungeon::Box room = {m_room.x, m_room.y, m_room.z, m_room.x + AetherDungeon::BOSS_WIDTH - 1,
                                                     m_room.y + AetherDungeon::BOSS_HEIGHT - 1, m_room.z + AetherDungeon::BOSS_WIDTH - 1};
                    const BlockPos at(x, y, z);
                    if ((m_room.y < 0 || room.has(x, y, z)) && SliderBreaks(mLevel, at))
                        crushed = mLevel->destroyBlock(at, true) || crushed;
                }
        if (!crushed)
            return;
        Sound(SoundEvents::GENERIC_EXPLODE);
        m_delay = NewDelay();
        mXd = mYd = mZd = 0.0;
    }
    bool BlocksBetween(const boost::shared_ptr<LivingEntity>& target)
    {
        if (target == 0)
            return false;
        const BlockPos a(Mth::floor(mX), Mth::floor(mY), Mth::floor(mZ));
        const BlockPos b(Mth::floor(target->mX), Mth::floor(target->mY), Mth::floor(target->mZ));
        for (int x = std::min(a.x, b.x); x <= std::max(a.x, b.x); ++x)
            for (int y = std::min(a.y, b.y); y <= std::max(a.y, b.y); ++y)
                for (int z = std::min(a.z, b.z); z <= std::max(a.z, b.z); ++z)
                    if (SliderBreaks(mLevel, BlockPos(x, y, z)))
                        return true;
        return false;
    }

    void BackOff(const boost::shared_ptr<LivingEntity>& target)
    {
        const AABB* near = mBoundingBox->grow(1.5);
        if (target->mX < near->mMinX || target->mX > near->mMaxX || target->mY < near->mMinY || target->mY > near->mMaxY
            || target->mZ < near->mMinZ || target->mZ > near->mMaxZ)
            return;
        const Direction* away = LongestWay(mX - target->mX, 0.0, mZ - target->mZ);
        GoTo(mX + away->getStepX() * 2, mY, mZ + away->getStepZ() * 2);
    }
    void UpOrDown(const boost::shared_ptr<LivingEntity>& target) // to the target's height, if the way there is free
    {
        const double x = target->mX - mX, z = target->mZ - mZ;
        if (Walled(mBoundingBox->mMinX + std::min(x, 0.0), mBoundingBox->mMaxX + std::max(x, 0.0), Mth::floor(target->mY),
                   mBoundingBox->mMinZ + std::min(z, 0.0), mBoundingBox->mMaxZ + std::max(z, 0.0)))
            return;
        const bool down = mY > target->mY;
        m_way = down ? Direction::DOWN : Direction::UP;
        GoTo(mX, down ? target->mY : std::max(target->mY, mY + 1.0), mZ);
    }
    void OverWalls(const boost::shared_ptr<LivingEntity>& target)
    {
        const Direction* way = m_hasPoint ? LongestWay(m_point[0] - mX, m_point[1] - mY, m_point[2] - mZ)
                                          : LongestWay(target->mX - mX, target->mY - mY, target->mZ - mZ);
        double x0 = mBoundingBox->mMinX, x1 = mBoundingBox->mMaxX, z0 = mBoundingBox->mMinZ, z1 = mBoundingBox->mMaxZ;
        const int bottom = Mth::floor(mBoundingBox->mMinY), top = (int)ceil(mBoundingBox->mMaxY) - 1;
        if (way->getStepX() != 0)
            x0 = way->getStepX() > 0 ? x1 : x0 - 1.0, x1 = x0 + 1.0;
        if (way->getStepZ() != 0)
            z0 = way->getStepZ() > 0 ? z1 : z0 - 1.0, z1 = z0 + 1.0;
        bool walled = false;
        for (int y = way->getStepY() > 0 ? top + 1 : way->getStepY() < 0 ? bottom - 1 : bottom;
             y <= (way->getStepY() == 0 ? top : way->getStepY() > 0 ? top + 1 : bottom - 1); ++y)
            walled = walled || Walled(x0, x1, y, z0, z1);
        if (!walled)
            return;
        int y = bottom + 1;
        while (y < bottom + 16 && Walled(x0, x1, y, z0, z1))
            ++y;
        GoTo(mX, y, mZ);
        m_way = Direction::UP;
    }
    bool Walled(double x0, double x1, int y, double z0, double z1)
    {
        for (int x = Mth::floor(x0); x < x1; ++x)
            for (int z = Mth::floor(z0); z < z1; ++z)
                if (StopsSlider(mLevel, BlockPos(x, y, z)))
                    return true;
        return false;
    }

    void Slide(const boost::shared_ptr<LivingEntity>& target)
    {
        if (!m_hasPoint && target == 0)
            return Stop();
        const double x = (m_hasPoint ? m_point[0] : target->mX) - mX, y = (m_hasPoint ? m_point[1] : target->mY) - mY,
                     z = (m_hasPoint ? m_point[2] : target->mZ) - mZ;
        if (m_way == 0)
            m_way = LongestWay(x, y, z);
        if (x * m_way->getStepX() + y * m_way->getStepY() + z * m_way->getStepZ() <= 0.0)
            return Stop();
        const float push = Critical() ? 0.045f - getHealth() / 10000.0f : 0.035f - getHealth() / 30000.0f;
        m_velocity = std::min(2.5f, m_velocity + std::max(push, 400.0f / 30000.0f));
        mXd = m_way->getStepX() * m_velocity;
        mYd = m_way->getStepY() * m_velocity;
        mZd = m_way->getStepZ() * m_velocity;
        mHasImpulse = true;
    }

    void Evaporate() // it cannot be drowned out
    {
        if (!mLevel->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING))
            return;
        for (int x = Mth::floor(mBoundingBox->mMinX) - 1; x <= (int)ceil(mBoundingBox->mMaxX); ++x)
            for (int y = Mth::floor(mBoundingBox->mMinY) - 1; y <= (int)ceil(mBoundingBox->mMaxY); ++y)
                for (int z = Mth::floor(mBoundingBox->mMinZ) - 1; z <= (int)ceil(mBoundingBox->mMaxZ); ++z)
                {
                    const BlockPos at(x, y, z);
                    if (!mLevel->getBlockState(at)->getMaterial()->isLiquid())
                        continue;
                    mLevel->setBlock(at, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
                    mLevel->playSound(boost::shared_ptr<Player>(), at, SoundEvents::FIRE_EXTINGUISH, SoundSource::eSoundSource_Blocks,
                                      0.5f, 2.6f + (mRandom->nextFloat() - mRandom->nextFloat()) * 0.8f, 16.0f);
                }
    }

    bool m_moving, m_hasPoint;
    double m_point[3];
    float m_velocity;
    const Direction* m_way;
    int m_delay, m_cooldown, m_quiet;
    std::map<int, float> m_anger; // by the attacker's number
    ServerBossEvent* m_bar;
};

// ---- how it looks

class SliderModel : public Model
{
public:
    SliderModel() : m_box(new ModelPart(this, 0, 0, 128, 64))
    {
        m_box->addBox(-16.0f, -32.0f, -16.0f, 32, 32, 32);
        m_box->setPos(0.0f, 24.0f, 0.0f);
    }
    virtual void render(boost::shared_ptr<Entity>&, float, float, float, float, float, float scale, bool list)
    {
        m_box->render(scale, list, false);
    }

private:
    ModelPart* m_box;
};
class SliderGlowLayer : public RenderLayer // SpiderEyesLayer's way
{
public:
    explicit SliderGlowLayer(MobRenderer* renderer) : m_renderer(renderer) {}
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float swing, float amount, float, float age, float yaw, float pitch,
                        float scale, bool list)
    {
        Slider* slider = static_cast<Slider*>(entity.get());
        if (!slider->Awake())
            return;
        BindPicture(m_renderer, slider->Critical() ? "entity/slider/slider_awake_critical_glow.png" : "entity/slider/slider_awake_glow.png");
        GlStateManager::enableBlend();
        GlStateManager::blendFunc(1, 1);
        GlStateManager::multiTexCoord2f(61680.0f, 0.0f);
        GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
        boost::shared_ptr<Entity> one(entity);
        m_renderer->getModel()->render(one, swing, amount, age, yaw, pitch, scale, list);
        m_renderer->setLightColor(one);
        GlStateManager::disableBlend();
        GlStateManager::enableAlphaTest();
    }
    virtual bool colorsOnDamage() { return false; }

private:
    MobRenderer* m_renderer;
};
class SliderRenderer : public MobRenderer
{
public:
    explicit SliderRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new SliderModel(), 0.7f)
    {
        addLayer(new SliderGlowLayer(this));
    }
    using MobRenderer::bindTexture;
    virtual bool bindTexture(boost::shared_ptr<Entity>& entity)
    {
        Slider* slider = static_cast<Slider*>(entity.get());
        BindPicture(this, slider->Awake() ? (slider->Critical() ? "entity/slider/slider_awake_critical.png" : "entity/slider/slider_awake.png")
                                          : (slider->Critical() ? "entity/slider/slider_asleep_critical.png" : "entity/slider/slider_asleep.png"));
        return true;
    }
    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>&) { return 0; }
    virtual Model* createModel(const ModelDefinition&) { return new SliderModel(); }
    virtual void render(boost::shared_ptr<Entity>& entity, double x, double y, double z, float yaw, float partial)
    {
        if (static_cast<Slider*>(entity.get())->getHealth() > 0.0f) // it bursts at once
            MobRenderer::render(entity, x, y, z, yaw, partial);
    }
    virtual void setupRotations(boost::shared_ptr<LivingEntity>& entity, float, float, float partial) // never turns, only tilts
    {
        Slider* slider = static_cast<Slider*>(entity.get());
        const int side = slider->Side();
        const float tilt = slider->m_tilt * (1.0f - partial * 0.22f) * -15.0f;
        if (side < 2)
            GlStateManager::rotatef(tilt, 0.0f, 0.0f, side == 1 ? 1.0f : -1.0f);
        else
            GlStateManager::rotatef(tilt, side == 3 ? -1.0f : 1.0f, 0.0f, 0.0f);
    }
};

// ---- its room and its key

void PlaceSlider(Level* level, const BlockPos& corner)
{
    boost::shared_ptr<Slider> slider(new Slider(level));
    slider->SetRoom(corner);
    level->addEntity(slider);
}

// shortcut: the reward is in the game's own chest, so once uncovered it can also be broken open. The Aether's treasure
// chest cannot; it needs a block of its own when there are more dungeons.
void LockChest(ChestBlockEntity* chest) { chest->setLocked(new LockCode(BRONZE_LOCK)); }

// The key opens it for good and is used up.
int (*s_openContainer)(ServerPlayer*, boost::shared_ptr<Container>);
int OpenContainer(ServerPlayer* self, boost::shared_ptr<Container> container)
{
    ChestBlockEntity* chest = dynamic_cast<ChestBlockEntity*>(container.get());
    const not_null_ptr<ItemInstance> held = self->getMainHandItem();
    if (chest != 0 && chest->isLocked() && chest->getLockKeyCode()->getKey() == BRONZE_LOCK && held->getItem() == s_bronzeKey)
    {
        chest->unlock();
        chest->setChanged();
        if (!self->mAbilities.mInstabuild)
            held->shrink(1);
    }
    return s_openContainer(self, container);
}

class LockedStone : public DungeonBlock // looks like the stone it turns into when the slider is dead
{
public:
    LockedStone(const char* sprite, float light) : DungeonBlock(sprite, light)
    {
        setDestroyTime(-1.0f);
        setExplodeable(6000000.0f);
    }
};
void* MakeLockedCarved(int) { return s_lockedCarved = new LockedStone("carved_stone", 0.0f); }
void* MakeLockedSentry(int) { return s_lockedSentry = new LockedStone("sentry_stone", 11 / 15.0f); }
void* MakeBossDoorway(int) { return s_bossDoorway = new LockedStone("carved_stone", 0.0f); }
void* MakeBronzeKey(int) { return s_bronzeKey = (new Item())->setIconName(s_itemSprites["bronze_dungeon_key"]); }
void* MakeSliderEgg(int) { return (new SpawnEgg<Slider>())->setIconName(s_itemSprites["slider_spawn_egg"]); }

void RegisterSlider(const PcNativeRegister* reg)
{
    reg->addBlock("locked_carved_stone", "Locked Carved Stone", PC_NATIVE_TAB_BUILDING, MakeLockedCarved);
    reg->addBlock("locked_sentry_stone", "Locked Sentry Stone", PC_NATIVE_TAB_BUILDING, MakeLockedSentry);
    reg->addBlock("boss_doorway_carved_stone", "Boss Doorway Carved Stone", PC_NATIVE_TAB_BUILDING, MakeBossDoorway);
    AddPicture(reg, PC_NATIVE_ATLAS_ITEMS, "items/keys/bronze_dungeon_key");
    reg->addItem("bronze_dungeon_key", "Bronze Dungeon Key", PC_NATIVE_TAB_MISC, MakeBronzeKey);
    AddMob<Slider>(reg, "slider", "slider_spawn_egg", "Slider Spawn Egg", s_sliderType, EntityType::GOLEM,
                   MakeRenderer<SliderRenderer>, MakeSliderEgg);
}
void StartSlider()
{
    s_sliderState = SynchedEntityData::defineId<int>(s_sliderType, EntityType::GOLEM, EntityDataSerializers::INT);
}
