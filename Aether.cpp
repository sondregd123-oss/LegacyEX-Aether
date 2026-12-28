// The Aether: a fourth world of floating islands, reached through a glowstone frame lit with a water bucket.
// Host: a DerivedServerLevel with dimension id HOST_ID, saved in its own region files (AETHER/).
// Player's game: it only has room for three worlds, so there the Aether takes the End's place in mLevels and the
// player's mDimension says 1, with a Dimension of its own; Travel, HandleRespawn and HandleLogin keep the two apart.
// shortcut: two players on one screen cannot be in the End and the Aether at once; needs a fourth client slot.
#include "PcGameBuild.h"
#include "platform/pc/PcNativeMod.h"
#include "platform/pc/PcUpdate114.hpp"

#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/render/GameRenderer.hpp"
#include "game/client/render/LevelRenderer.hpp"
#include "game/client/render/NetherPortalParticle.hpp"
#include "game/client/render/Texture.hpp"
#include "game/client/render/ItemInHandRenderer.hpp"
#include "game/client/render/TextureAtlas.hpp"
#include "game/client/render/TextureAtlasSprite.hpp"
#include "game/client/audio/SoundType.hpp"
#include "game/core/Bush.hpp"
#include "game/core/CustomSet.hpp"
#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/ByteBuffer.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Gui.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/PortalForcer.hpp"
#include "game/data/McRegionLevelStorage.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/item/BucketItem.hpp"
#include "game/core/Mth.hpp"
#include "game/item/Inventory.hpp"
#include "game/core/Pig.hpp"
#include "game/core/Slime.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/Explosion.hpp"
#include "game/client/render/SlimeModel.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/world/block/ChestBlock.hpp"
#include "game/world/block/ChestBlockEntity.hpp"
#include "game/core/Sheep.hpp"
#include "game/client/render/SheepModel.hpp"
#include "game/client/render/SheepFurModel.hpp"
#include "game/client/render/MobRenderer.hpp"
#include "game/client/render/ModelPartSkin.hpp"
#include "game/world/block/EatBlockGoal.hpp"
#include "game/core/DyeColor.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/world/block/EntityDataAccessor.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/client/render/CowRenderer.hpp"
#include "game/client/render/CowModel.hpp"
#include "game/entity/ai/BreedGoal.hpp"
#include "game/entity/ai/PanicGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/FollowParentGoal.hpp"
#include "game/entity/ai/WaterAvoidingRandomStrollGoal.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/entity/ai/RandomLookAroundGoal.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/ui/EntityTooltipDataHolder.hpp"
#include "game/entity/ai/TemptGoal.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/world/block/BlockPathTypes.hpp"
#include "game/ui/FurnaceMenu.hpp"
#include "game/world/block/FurnaceBlockEntity.hpp"
#include "game/world/block/BaseEntityBlock.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/ui/UIScene_FurnaceMenu.hpp"
#include "game/ui/LocalMenuContainer.hpp"
#include "game/item/Containers.hpp"
#include "game/core/ConsoleUIController.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/core/Slot.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/world/generation/MultiPlayerGameMode.hpp"
#include "game/entity/ai/MoveControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/ai/RandomStrollGoal.hpp"
#include "game/core/JumpControl.hpp"
#include "game/client/render/MobRenderer.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/network/ClientboundSetPassengersPacket.hpp"
#include "game/client/render/PigRenderer.hpp"
#include "game/client/render/EntityRenderDispatcher.hpp"
#include "game/client/render/RenderLayer.hpp"
#include "game/client/render/ModelPart.hpp"
#include "game/client/render/Model.hpp"
#include "game/client/render/Textures.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/GameRules.hpp"
#ifdef AETHER_TEST
#include "game/core/DamageSource.hpp"
#include "game/item/FurnaceRecipes.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Recipes.hpp"
#endif
#include "game/item/AxeItem.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/Enchantments.hpp"
#include "game/item/FoodItem.hpp"
#include "game/item/HoeItem.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/ShovelItem.hpp"
#include "game/item/SwordItem.hpp"
#include "game/item/PickaxeItem.hpp"
#include "game/item/Items.hpp"
#include "game/network/CGameNetworkManager.hpp"
#include "game/network/ClientPacketListener.hpp"
#include "game/network/ClientboundBlockEntityDataPacket.hpp"
#include "game/network/ClientboundLoginPacket.hpp"
#include "game/network/ClientboundRespawnPacket.hpp"
#include "game/network/ServerGamePacketListenerImpl.hpp"
#include "game/server/DerivedServerLevel.hpp"
#include "game/server/MinecraftServer.hpp"
#include "game/server/ServerChunkCache.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/util/Random.hpp"
#include "game/core/IconRegister.hpp"
#include "game/world/block/EnumProperty.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/biome/Biome.hpp"
#include "game/world/biome/FixedBiomeSource.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/BonemealableBlock.hpp"
#include "game/world/block/DoublePlantBlock.hpp"
#include "game/world/block/FallingBlock.hpp"
#include "game/world/block/HalfTransparentBlock.hpp"
#include "game/world/block/LeafBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/OreBlock.hpp"
#include "game/world/block/PlanksBlock.hpp"
#include "game/world/block/PortalBlock.hpp"
#include "game/world/block/RotatedPillarBlock.hpp"
#include "game/world/block/TallGrassBlock.hpp"
#include "game/world/block/TorchBlock.hpp"
#include "game/world/chunk/ChunkGenerator.hpp"
#include "game/world/chunk/ChunkPrimer.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/chunk/McRegionChunkStorage.hpp"
#include "game/world/generation/LakeFeature.hpp"
#include "game/world/generation/MultiPlayerLevel.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/PlayerList.hpp"

#include "AetherTerrain.hpp"
#include "AetherDungeon.hpp"

#ifdef AETHER_TEST
#include "game/entity/mob/ItemEntity.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "platform/wiiu/CProfile.hpp"
#endif

extern int gChunkDimensionBases[4];
extern LevelRenderer* gLevelRenderer;

extern "C" __declspec(dllimport) unsigned long GetCurrentThreadId(); // windows.h clashes with the game's own names

namespace
{
const int HOST_ID = -2;
const int END_ID = 1;
const int END_SLOT = 2;
const int WORLD_CHUNKS = 128; // what the End's slot holds

const PcNativeHost* s_host = 0;
const wchar_t* s_portalSprite = L"";
Block* s_portal = 0;
const DimensionType* s_hostType = 0;
const DimensionType* s_clientType = 0;
bool s_makeClientAether = false; // the next End a player's game makes is the Aether
bool s_storingLevel = false;     // Minecraft::setLevel picks the slot by type: say End
bool s_leaving = false;          // the player on the way comes from the Aether
bool s_falling = false;          // and fell out of it
struct Stay // a player in the portal
{
    Stay() : last(-1000), time(0), spent(false) {}
    int last, time;
    bool spent; // it brought them here
};
std::map<int, Stay> s_stays;
std::vector<boost::shared_ptr<Entity> > s_travellers;
bool s_blueSwirl = false; // the portal the player at this screen was in last
std::map<std::wstring, int> s_endSlot; // which of the two worlds each player last had in the End's slot
int s_ticks = 0;
#ifdef AETHER_TEST
int s_decorated = 0, s_decorateMs = 0;
#endif

void Log(const std::string& text)
{
    if (s_host != 0)
        s_host->log(text.c_str());
}

#include "AetherBlocks.inc"
#include "AetherTools.inc"
#include "AetherMobs.inc"
#include "AetherAerbunny.inc"
#include "AetherMoa.inc"
#include "AetherStructures.inc"
#include "AetherFeatures.inc"

// ---- the islands

class AetherSource : public ChunkGenerator
{
public:
    explicit AetherSource(Level* level) : m_level(level), m_noise(level->getSeed()), m_structures(level->getSeed(), m_noise) { mLevelSize = WORLD_CHUNKS; }

    virtual LevelChunk* createChunk(int chunkX, int chunkZ)
    {
        arrayWithLength<unsigned short> elements(65536, true);
        ChunkPrimer primer(true, elements);
        static bool ground[16][16][AetherTerrain::HEIGHT]; // the host makes one chunk at a time
        m_noise.chunk(chunkX, chunkZ, ground);
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z)
            {
                int depth = 0; // blocks of ground right above
                for (int y = AetherTerrain::HEIGHT - 1; y >= 0; --y)
                {
                    if (!ground[x][z][y])
                    {
                        depth = 0;
                        continue;
                    }
                    // shortcut: always 3 of dirt; the Aether varies it a little with a noise of its own
                    primer.setState(x, y, z, (depth == 0  ? s_grass
                                              : depth < 4 ? s_dirt
                                                            : s_holystone)->defaultBlockState());
                    ++depth;
                }
            }
        PlaceClouds(m_level->getSeed(), chunkX, chunkZ, ground, &primer);
        m_structures.place(chunkX, chunkZ, ground, &primer);
        LevelChunk* chunk = new LevelChunk(m_level, &primer, chunkX, chunkZ);
        arrayWithLength<unsigned char> biomes = chunk->getBiomes();
        for (unsigned int i = 0; i < biomes.length; ++i)
            biomes.data[i] = static_cast<unsigned char>(Biome::getId(Biome::PLAINS));
        chunk->recalcHeightmap();
        return chunk;
    }
    virtual void postProcess(int chunkX, int chunkZ)
    {
#ifdef AETHER_TEST
        const clock_t started = clock();
#endif
        FallingBlock::fallInstantly = true;
        Random random(m_level->getSeed());
        const long long a = random.nextLong() | 1, b = random.nextLong() | 1;
        random.setSeed((chunkX * a + chunkZ * b) ^ m_level->getSeed());
        const BlockPos middle(chunkX * 16 + 8, 0, chunkZ * 16 + 8);
        Decorate(m_level, random, middle, m_noise.biome(middle.x + 8, middle.z + 8));
        m_structures.placeChests(m_level, random, chunkX, chunkZ);
        FallingBlock::fallInstantly = false;
#ifdef AETHER_TEST
        s_decorateMs += clock() - started;
        ++s_decorated;
#endif
    }
    virtual bool postProcessLoadedChunk(LevelChunk*, int, int) { return false; }
    virtual std::vector<Biome::MobSpawnerData*>* getMobsAt(MobCategory* category, const BlockPos&)
    {
        return 0; // none of the Overworld's; SpawnAnimals has the Aether's own
    }
    virtual BlockPos* findNearestMapFeature(Level*, const std::wstring&, const BlockPos&, bool) { return 0; }
    virtual void recreateLogicStructuresForChunk(LevelChunk*, int, int) {}
    virtual bool isPosInFeature(Level*, const std::wstring&, const BlockPos&) { return false; }

private:
    Level* m_level;
    AetherTerrain::Noise m_noise;
    Structures m_structures;
};

// Colours from worldgen/biome/skyroot_*.json. The chunks still say plains, which every version of the game knows.
Vec3* AetherFog(float celestialAngle)
{
    const float day = Mth::clamp(Mth::cos(celestialAngle * 6.2831855f) * 2.0f + 0.5f, 0.0f, 1.0f);
    const float light = day * 0.94f + 0.06f;
    return Vec3::newTemp(0x93 / 255.0f * light, 0x93 / 255.0f * light, 0xBC / 255.0f * (day * 0.91f + 0.09f));
}

const int BIOME_ID = 200; // only while it is being made: the game puts every new biome in its table
class AetherBiome : public Biome
{
public:
    AetherBiome()
        : Biome(static_cast<EBiomeIDs>(BIOME_ID), eBiomeType_Plains,
                (new BiomeProperties(L"Aether"))->setTemperatureAndDownfall(0.8f, 0.4f))
    {
        biomes[BIOME_ID] = 0;
        id = PLAINS->id;
        mNameId = PLAINS->mNameId;
        mDescriptionId = PLAINS->mDescriptionId;
        mWaterColour = PLAINS->mWaterColour;
        mSkyColour = PLAINS->mSkyColour;
        mPreviewColour = PLAINS->mPreviewColour;
    }
    virtual EBiomeBaseClass getBaseClass() { return eBiomeBaseClass_Plains; }
    virtual unsigned int getSkyColor(float) { return 0xC0C0FF; }
    virtual unsigned int getGrassColor(const BlockPos&) { return 0xB1FFCB; }
    virtual unsigned int getFoliageColor(const BlockPos&) { return 0xB1FFCB; }
    virtual Vec3* getFogColor(float celestialAngle, float) const { return AetherFog(celestialAngle); }
};
Biome* s_biome = 0;

class AetherDimension : public Dimension
{
public:
    explicit AetherDimension(bool client) : m_client(client) { mSeaLevel = 63; }

    virtual void init()
    {
        mHasSkyLight = 1;
        mBiomeSource = new FixedBiomeSource(Biome::PLAINS, 0.5f);
    }
    virtual ChunkGenerator* createRandomLevelGenerator() const { return new AetherSource(mLevel); }
    virtual ChunkGenerator* createFlatLevelSource() const { return new AetherSource(mLevel); }
    virtual const DimensionType* getType() const
    {
        return !m_client ? s_hostType : s_storingLevel ? DimensionType::THE_END : s_clientType;
    }
    virtual int getXZSize() { return mXZSize < WORLD_CHUNKS ? mXZSize : WORLD_CHUNKS; }
    virtual AABB* getPlayerConstraints(const BlockPos&) // open below: other worlds have an invisible floor at 0
    {
        const double size = getXZSize() * 8.0;
        return AABB::newTemp(-size, -512.0, -size, size, 512.0, size);
    }
    virtual bool mayRespawn() const { return false; }
    virtual float getCloudHeight() { return 8.0f; } // below the islands
    virtual Vec3* getFogColor(float celestialAngle, float) { return AetherFog(celestialAngle); }
    virtual BlockPos* getSpawnPos() const
    {
        static BlockPos spawn(0, 76, 0);
        return &spawn;
    }
    virtual int getSpawnYPosition() { return 76; }
    virtual bool isValidSpawn(int, int) const { return false; }

private:
    bool m_client;
};

bool IsAether(Level* level) { return level != 0 && dynamic_cast<AetherDimension*>(level->mDimension) != 0; }

// ---- the world on the host

const DimensionType* (*s_getById)(int);
const DimensionType* GetById(int id) { return id == HOST_ID ? s_hostType : s_getById(id); }

Dimension* (*s_create)(const DimensionType*);
Dimension* Create(const DimensionType* self)
{
    if (self == s_hostType)
        return new AetherDimension(false);
    if (self == DimensionType::THE_END && s_makeClientAether)
        return new AetherDimension(true);
    return s_create(self);
}

ServerLevel* (*s_serverGetLevel)(MinecraftServer*, int);
ServerLevel* ServerGetLevel(MinecraftServer* self, int id)
{
    if (id == HOST_ID && self->mLevels.length > 3)
        return self->mLevels.data[3];
    return s_serverGetLevel(self, id);
}

void (*s_serverSetLevel)(MinecraftServer*, int, ServerLevel*);
void ServerSetLevel(MinecraftServer* self, int id, ServerLevel* level)
{
    if (id != HOST_ID) // AddWorld stores the Aether; the game would put it in the Overworld's place
        s_serverSetLevel(self, id, level);
}

ChunkStorage* (*s_createStorage)(McRegionLevelStorage*, Dimension*);
ChunkStorage* CreateStorage(McRegionLevelStorage* self, Dimension* dimension)
{
    if (dimension != 0 && dimension->getType() == s_hostType)
        return new McRegionChunkStorage(self->mSaveFile, L"AETHER/", self->mFixer);
    return s_createStorage(self, dimension);
}

// loadLevel calls this once its three worlds are made, before it generates and saves every world in mLevels.
void (*s_listSetLevel)(PlayerList*, arrayWithLength<ServerLevel*>);
void AddWorld(PlayerList* self, arrayWithLength<ServerLevel*> levels)
{
    s_listSetLevel(self, levels);
    MinecraftServer* server = self->mServer;
    if (levels.length != 3 || Minecraft::InMiniGame(eMiniGameId_Any, true))
        return;
    ServerLevel* overworld = levels.data[0];
    ServerLevel* aether = static_cast<ServerLevel*>(
        (new DerivedServerLevel(server, overworld->mLevelStorage, HOST_ID, overworld))->postConstruct());
    arrayWithLength<ServerLevel*> all(4, true);
    for (int i = 0; i < 3; ++i)
        all.data[i] = levels.data[i];
    all.data[3] = aether;
    server->mLevels = all;
    s_endSlot.clear();
    s_stays.clear();
    s_travellers.clear();
    s_followers.clear();
    Log("the Aether is ready");
}

// The game ticks random blocks through tables with three places, so the Aether does its own.
void (*s_tickBlocks)(ServerLevel*);
void TickBlocks(ServerLevel* self)
{
    if (self->mDimension->getType() != s_hostType)
    {
        s_tickBlocks(self);
        return;
    }
    self->mChunksToPoll.clear();
    self->Level::tickBlocks();
    for (int i = 0; i < self->mChunksToPoll.end(); ++i)
    {
        const ChunkPos at = self->mChunksToPoll.get(i);
        if (!self->hasChunk(at.x, at.z, true))
            continue;
        LevelChunk* chunk = self->getChunk(at.x, at.z);
        self->tickClientSideBlocks(at.x * 16, at.z * 16, chunk);
        chunk->tick(false);
        for (int n = 0; n < 48; ++n)
        {
            self->mRandValue = self->mRandValue * 3 + self->mAddend;
            const int value = self->mRandValue >> 2;
            const BlockPos pos(at.x * 16 + (value & 15), (value >> 16) & 255, at.z * 16 + ((value >> 8) & 15));
            const BlockState* state = self->getBlockState(pos);
            if (state->getBlock()->isTicking())
                state->getBlock()->tick(self, pos, state, self->mRandom);
        }
    }
}

Biome* (*s_getBiome)(LevelChunk*, const BlockPos&, BiomeSource*);
Biome* GetBiome(LevelChunk* self, const BlockPos& pos, BiomeSource* source)
{
    if (s_biome != 0 && IsAether(self->level))
        return s_biome;
    return s_getBiome(self, pos, source);
}

// ---- the world in the player's game

// The server's thread may still be reading a world the player's game has let go of (it sends chunks straight into it), so
// that world is kept until the next swap or until the player leaves the game.
MultiPlayerLevel* s_oldLevel;
void DeleteOldLevel()
{
    delete s_oldLevel;
    s_oldLevel = 0;
}

void MakeRoom(bool forAether)
{
    Minecraft* mc = Minecraft::GetInstance();
    MultiPlayerLevel* old = mc->mLevels[END_SLOT];
    if (old == 0 || IsAether(old) == forAether)
        return;
    mc->mGameRenderer->DisableUpdateThread(0);
    old->setSavedDataStorage(0);
    mc->mLevels[END_SLOT] = 0;
    DeleteOldLevel();
    s_oldLevel = old;
    memset(gLevelRenderer->mGlobalChunkFlags + gChunkDimensionBases[END_SLOT], 0,
           gChunkDimensionBases[END_SLOT + 1] - gChunkDimensionBases[END_SLOT]);
    mc->mGameRenderer->EnableUpdateThread(0);
}

// Asked by the host's side for the world its chunks and changes belong to.
unsigned long s_clientThread;
MultiPlayerLevel* (*s_clientGetLevel)(Minecraft*, int);
MultiPlayerLevel* ClientGetLevel(Minecraft* self, int id)
{
    if (id != HOST_ID && id != END_ID)
        return s_clientGetLevel(self, id);
    // the player's own thread, entering the Aether, asks for it by the End's number
    const bool aether = id == HOST_ID || (s_makeClientAether && GetCurrentThreadId() == s_clientThread);
    MultiPlayerLevel* level = self->mLevels[END_SLOT];
    return level != 0 && IsAether(level) == aether ? level : 0;
}

void (*s_setLevel)(Minecraft*, MultiPlayerLevel*, int, boost::shared_ptr<Player>, bool, bool);
void SetLevel(Minecraft* self, MultiPlayerLevel* level, int dimension, boost::shared_ptr<Player> player, bool save,
              bool signedOut)
{
    if (level == 0)
        DeleteOldLevel();
    s_storingLevel = true;
    s_setLevel(self, level, dimension, player, save, signedOut);
    s_storingLevel = false;
}

void (*s_handleRespawn)(ClientPacketListener*, boost::shared_ptr<ClientboundRespawnPacket>);
void HandleRespawn(ClientPacketListener* self, boost::shared_ptr<ClientboundRespawnPacket> packet)
{
    const bool aether = packet->m_dimension == HOST_ID;
    if (aether)
        packet->m_dimension = END_ID;
    if (packet->m_dimension == END_ID)
        MakeRoom(aether);
    s_clientThread = GetCurrentThreadId();
    s_makeClientAether = aether;
    s_handleRespawn(self, packet);
    s_makeClientAether = false;
}

void (*s_handleLogin)(ClientPacketListener*, boost::shared_ptr<ClientboundLoginPacket>);
void HandleLogin(ClientPacketListener* self, boost::shared_ptr<ClientboundLoginPacket> packet)
{
    const bool aether = packet->mGameMode == HOST_ID; // the field is the dimension
    if (aether)
        packet->mGameMode = END_ID;
    s_clientThread = GetCurrentThreadId();
    s_makeClientAether = aether;
    s_handleLogin(self, packet);
    s_makeClientAether = false;
}

void (*s_handleBlockEntity)(ClientPacketListener*, boost::shared_ptr<ClientboundBlockEntityDataPacket>);
void HandleBlockEntity(ClientPacketListener* self, boost::shared_ptr<ClientboundBlockEntityDataPacket> packet)
{
    if (packet->dimension == HOST_ID)
        packet->dimension = END_ID;
    s_handleBlockEntity(self, packet);
}

// The game turns each texture's place in the sheet into whole pixels by cutting off the fraction. With the rows mods add,
// 160 can come out as 159.9999, and that texture is one pixel off: go a hair over, the exact place is worked out next.
void (*s_addModSprites)(TextureAtlas*);
void AddModSprites(TextureAtlas* self)
{
    s_addModSprites(self);
    for (boost::unordered_map<std::wstring, TextureAtlasSprite*>::iterator it = self->mSprites.begin();
         it != self->mSprites.end(); ++it)
    {
        it->second->mV0 += 0.00001f;
        it->second->mV1 += 0.00001f;
    }
}

// Item icons are shapes made once for the sheets' own height (39 and 18 rows; 34 and 17 without the 1.14 update). In the
// taller sheets mods make, they reach into the texture below: squeeze them back. Set from scratch, so two mods can do it.
struct Icon { float u, v, scale; } s_icon = {0.0f, 0.0f, 0.0f}; // scale 0: not drawing one
unsigned long long (*s_renderItem3D)(ItemInHandRenderer*, Tesselator*, float, float, float, float, int, int, float,
                                     ItemInHandRenderer::eItemRenderMode);
unsigned long long RenderItem3D(ItemInHandRenderer* self, Tesselator* t, float u0, float v0, float u1, float v1, int width,
                                int height, float depth, ItemInHandRenderer::eItemRenderMode mode)
{
    const bool blocks = mode == ItemInHandRenderer::ITEM_RENDER_MODE_NONE || mode == ItemInHandRenderer::ITEM_RENDER_MODE_GUI;
    const bool items = mode == ItemInHandRenderer::ITEM_RENDER_MODE_3D || mode == ItemInHandRenderer::ITEM_RENDER_MODE_FLAT;
    if ((blocks || items) && height > 0)
    {
        const int rows = PcUpdate114Enabled() ? (blocks ? 39 : 18) : (blocks ? 34 : 17);
        s_icon.u = u0;
        s_icon.v = v0;
        s_icon.scale = rows * (width / 16) / (float)height;
    }
    const unsigned long long result = s_renderItem3D(self, t, u0, v0, u1, v1, width, height, depth, mode);
    s_icon.scale = 0.0f;
    return result;
}

void (*s_callList)(int);
void CallList(int list)
{
    if (s_icon.scale != 0.0f) // between the game's own translate and the shape, in the texture matrix
    {
        GlStateManager::loadIdentity();
        GlStateManager::translatef(s_icon.u, s_icon.v, 0.0f);
        GlStateManager::scalef(1.0f, s_icon.scale, 1.0f);
    }
    s_callList(list);
}

// ---- the portal

bool IsFrame(Level* level, const BlockPos& pos) { return level->getBlock(pos) == Blocks::glowstone; }
BlockPos Step(const BlockPos& pos, bool alongX, int n) { return alongX ? pos.offset(n, 0, 0) : pos.offset(0, 0, n); }

const int MAX_FRAME = 21;

// The empty inside of a glowstone frame around pos, 2 to 21 wide and 3 to 21 high (corners do not matter).
bool FindFrame(Level* level, BlockPos pos, bool alongX, std::vector<BlockPos>* inside)
{
    inside->clear();
    int n = 0;
    while (level->isEmptyBlock(pos.below()) && ++n < MAX_FRAME)
        pos = pos.below();
    n = 0;
    while (level->isEmptyBlock(Step(pos, alongX, -1)) && ++n < MAX_FRAME)
        pos = Step(pos, alongX, -1);
    int width = 0;
    while (width <= MAX_FRAME && level->isEmptyBlock(Step(pos, alongX, width)))
        ++width;
    int height = 0;
    while (height <= MAX_FRAME && level->isEmptyBlock(pos.above(height)))
        ++height;
    if (width < 2 || width > MAX_FRAME || height < 3 || height > MAX_FRAME)
        return false;
    for (int x = 0; x < width; ++x)
    {
        if (!IsFrame(level, Step(pos, alongX, x).below()) || !IsFrame(level, Step(pos, alongX, x).above(height)))
            return false;
        for (int y = 0; y < height; ++y)
        {
            const BlockPos at = Step(pos, alongX, x).above(y);
            if (!level->isEmptyBlock(at))
                return false;
            inside->push_back(at);
        }
    }
    for (int y = 0; y < height; ++y)
        if (!IsFrame(level, Step(pos, alongX, -1).above(y)) || !IsFrame(level, Step(pos, alongX, width).above(y)))
            return false;
    return true;
}

bool PortalWorld(Level* level)
{
    return IsAether(level) || level->mDimension->getType() == DimensionType::OVERWORLD;
}

void FillPortal(Level* level, const std::vector<BlockPos>& inside, bool alongX)
{
    for (size_t i = 0; i < inside.size(); ++i) // no neighbour updates until every block is there
        level->setBlock(inside[i], s_portal->defaultBlockState()->setValue(PortalBlock::AXIS, alongX ? Direction::Axis::X : Direction::Axis::Z),
                        Block::UPDATE_CLIENTS, false);
}

bool (*s_emptyBucket)(BucketItem*, boost::shared_ptr<Player>, Level*, const BlockPos&, not_null_ptr<ItemInstance>);
bool EmptyBucket(BucketItem* self, boost::shared_ptr<Player> player, Level* level, const BlockPos& pos,
                 not_null_ptr<ItemInstance> item)
{
    std::vector<BlockPos> inside;
    bool alongX = true;
    if (self == Items::waterBucket && PortalWorld(level) && level->isEmptyBlock(pos)
        && (FindFrame(level, pos, true, &inside) || FindFrame(level, pos, alongX = false, &inside)))
    {
        if (!level->mIsClientSide)
            FillPortal(level, inside, alongX);
        return true;
    }
    return s_emptyBucket(self, player, level, pos, item);
}

// The game's own portal, but for its frame, its colour and where it goes.
class AetherPortalBlock : public PortalBlock
{
public:
    AetherPortalBlock()
    {
        mTextureName = s_portalSprite;
        setIconName(s_portalSprite);
        setTicking(false); // no zombie pigmen
        setDestroyTime(-1.0f);
        setSoundType(SoundType::GLASS);
        setLightEmission(0.75f);
    }
    virtual void addCollisionAABBs(const BlockState*, Level*, const BlockPos&, const AABB*, std::vector<AABB*>*,
                                   boost::shared_ptr<Entity>, bool)
    {
    }
    virtual bool trySpawnPortal(Level*, const BlockPos&, bool) { return false; }

    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block*, const BlockPos&)
    {
        const bool alongX = state->getValue(AXIS) == Direction::Axis::X;
        if (!level->mIsClientSide && !(held(level, pos.above()) && held(level, pos.below())
                                       && held(level, Step(pos, alongX, 1)) && held(level, Step(pos, alongX, -1))))
            level->setBlockAndUpdate(pos, Blocks::air->defaultBlockState());
    }

    virtual void entityInside(Level* level, const BlockPos& pos, const BlockState*, const boost::shared_ptr<Entity>& entity)
    {
        if (entity->GetType() == EntityType::EXPERIENCE_ORB || entity->isPassenger()
            || (entity->isVehicle() && !WornBunny(entity.get()))
            || !entity->canChangeDimensions())
            return;
        if (level->mIsClientSide)
        {
            if (entity == Minecraft::GetInstance()->mPlayer)
                s_blueSwirl = true;
            entity->handleInsidePortal(pos); // the wobble, the sound and the swirl on the screen
            return;
        }
        if (!PortalWorld(level))
            return;
        if (!eTYPE_DERIVED_FROM(EntityType::SERVER_PLAYER, entity->GetType()))
        {
            if (entity->mPortalCooldown == 0)
                s_travellers.push_back(entity);
            entity->mPortalCooldown = entity->getDimensionChangingDelay();
            return;
        }
        // Arriving puts the player in a portal too: they have to step out before the next trip.
        Stay& stay = s_stays[entity->getId()];
        const int away = s_ticks - stay.last;
        if (away == 0)
            return; // they touch several blocks of it
        if (entity->mTickCount < 40)
            stay.spent = true; // a world saved inside a portal: their game is still loading
        else if (away > 20)
            stay.spent = false;
        stay.time = away > 1 ? stay.time - 4 * away : stay.time;
        stay.time = stay.time < 0 ? 1 : stay.time + 1;
        stay.last = s_ticks;
        if (!stay.spent && stay.time > entity->getPortalWaitTime())
            entity->changeDimension(IsAether(level) ? 0 : HOST_ID);
    }

private:
    bool held(Level* level, const BlockPos& pos) { return level->getBlock(pos) == this || IsFrame(level, pos); }
};

// Animals and items go once the world is done with its tick.
void MoveTravellers()
{
    std::vector<boost::shared_ptr<Entity> > going;
    going.swap(s_travellers);
    for (size_t i = 0; i < going.size(); ++i)
    {
        if (going[i]->mRemoved)
            continue;
        s_leaving = IsAether(going[i]->mLevel);
        SendTo(going[i], s_leaving ? 0 : HOST_ID);
        s_leaving = false;
    }
}

// ---- how the portal looks

const int FRAMES = 16;
std::wstring s_frameSprites[FRAMES];

// The frames are textures of their own in the sheet; the game plays its animations from separate pictures.
void (*s_makeAnimated)(TextureAtlas*, TexturePack*, TextureAtlasSprite*);
void MakeAnimated(TextureAtlas* self, TexturePack* pack, TextureAtlasSprite* sprite)
{
    s_makeAnimated(self, pack, sprite);
    if (self->mIconType != 0 || sprite->getName() != s_frameSprites[0])
        return;
    Texture* sheet = self->mStitchedTexture;
    std::vector<Texture*>* frames = new std::vector<Texture*>();
    std::vector<std::pair<int, int> >* order = new std::vector<std::pair<int, int> >();
    for (int i = 0; i < FRAMES; ++i)
    {
        TextureAtlasSprite* from = self->mSprites[s_frameSprites[i]];
        Texture* frame = new Texture(sheet->m_name, 2, from->mWidth, from->mHeight, sheet->m_depth, sheet->m_wrap,
                                     sheet->m_format, sheet->m_minFilter, sheet->m_magFilter, 0, sheet->m_mipmap);
        for (int level = 0; level < sheet->m_mipLevels && frame->getData(level) != 0; ++level)
            for (int row = 0; row < from->mHeight >> level; ++row)
                memcpy((int*)frame->getData(level)->getBuffer() + row * (from->mWidth >> level),
                       (int*)sheet->getData(level)->getBuffer()
                           + ((from->mY >> level) + row) * (sheet->getWidth() >> level) + (from->mX >> level),
                       (from->mWidth >> level) * 4);
        frames->push_back(frame);
        order->push_back(std::make_pair(i, 2));
    }
    sprite->init(sheet, frames, sprite->mX, sprite->mY, sprite->mWidth, sprite->mHeight, false);
    sprite->mAnimationFrames = order;
    sprite->mFrame = 0;
    sprite->mFrameTime = 0;
    self->mAnimatedSprites.push_back(sprite);
}

void (*s_overlay)(Gui*, float, int, int);
void PortalOverlay(Gui* self, float portalTime, int width, int height)
{
    boost::shared_ptr<Player> player = Minecraft::GetInstance()->mPlayer;
    if (player && player->mLevel->getBlock(BlockPos(player)) == Blocks::portal)
        s_blueSwirl = false;
    TextureAtlasSprite* purple = Blocks::portal->mIcon;
    if (s_blueSwirl)
        Blocks::portal->mIcon = s_portal->mIcon;
    s_overlay(self, portalTime, width, height);
    Blocks::portal->mIcon = purple;
}

Particle* (*s_portalParticle)(void*, ePARTICLE_TYPE, Level*, double, double, double, double, double, double,
                              arrayWithLength<int>);
Particle* PortalParticle(void* self, ePARTICLE_TYPE type, Level* level, double x, double y, double z, double xa,
                         double ya, double za, arrayWithLength<int> params)
{
    Particle* particle = s_portalParticle(self, type, level, x, y, z, xa, ya, za, params);
    if (particle != 0 && level->getBlock(BlockPos((int)floor(x), (int)floor(y), (int)floor(z))) == s_portal)
        particle->setColor(0.45f, 0.75f, 1.0f);
    return particle;
}

void* MakePortal(int) { return s_portal = new AetherPortalBlock(); }

// ---- travel

// The game keeps three lists of players by world; adding someone in the Aether puts them in the Overworld's.
int (*s_removeReceiving)(PlayerList*, boost::shared_ptr<ServerPlayer>, bool, int);
int RemoveReceiving(PlayerList* self, boost::shared_ptr<ServerPlayer> player, bool usePlayers, int dimension)
{
    if (usePlayers)
        dimension = player->mDimension;
    return s_removeReceiving(self, player, false, dimension == HOST_ID ? 0 : dimension);
}

void (*s_toggle)(PlayerList*, boost::shared_ptr<ServerPlayer>, int);
void Travel(PlayerList* self, boost::shared_ptr<ServerPlayer> player, int dimension)
{
    const int from = player->mDimension;
    const std::wstring name = player->getName();
    if (from == HOST_ID || from == END_ID)
        s_endSlot[name] = from;
    if (dimension == HOST_ID || dimension == END_ID)
    {
        // The host remembers which chunks a player has by slot: forget them when the slot changes worlds.
        std::map<std::wstring, int>::iterator had = s_endSlot.find(name);
        if (had != s_endSlot.end() && had->second != dimension)
            CGameNetworkManager::sInstance.SystemFlagClearAll(player->mConnection->getNetworkPlayer());
        s_endSlot[name] = dimension;
    }
    if (from == HOST_ID || dimension == HOST_ID)
        BringBunny(player, s_falling);
    s_leaving = from == HOST_ID;
    s_toggle(self, player, dimension);
    s_leaving = false;
    Stay& stay = s_stays[player->getId()];
    stay.last = s_ticks;
    stay.time = 0;
    stay.spent = true;
}

const int SEARCH = 48; // blocks from where the player went in: an old portal, else ground to build one on

bool FindPortal(Level* level, int x, int z, BlockPos* out)
{
    int best = 0x7fffffff;
    for (int dx = -SEARCH; dx <= SEARCH; ++dx)
        for (int dz = -SEARCH; dz <= SEARCH; ++dz)
        {
            const int distance = dx * dx + dz * dz;
            if (distance >= best)
                continue;
            for (int y = 1; y < 255; ++y)
            {
                const BlockPos at(x + dx, y, z + dz);
                if (level->getBlock(at) == s_portal && level->getBlock(at.below()) != s_portal)
                {
                    *out = at;
                    best = distance;
                    break;
                }
            }
        }
    return best != 0x7fffffff;
}

int GroundAt(Level* level, int x, int z) // the first block above it
{
    int y = level->getHeightmapPos(BlockPos(x, 0, z)).y;
    if (IsAether(level)) // not on a tree or a cloud
        while (y > 0 && !IsSoil(level->getBlock(BlockPos(x, y - 1, z))) && !IsHolystone(level->getBlock(BlockPos(x, y - 1, z))))
            --y;
    return y;
}

BlockPos BuildPortal(Level* level, int x, int z)
{
    int y = 0;
    for (int r = 0; r <= SEARCH && y < 5; r += 4) // the nearest ground, ring by ring
        for (int dx = -r; dx <= r && y < 5; dx += 4)
            for (int dz = -r; dz <= r && y < 5; dz += dx == -r || dx == r || r == 0 ? 4 : 2 * r)
            {
                y = GroundAt(level, x + dx, z + dz);
                if (y >= 5)
                {
                    x += dx;
                    z += dz;
                }
            }
    if (y < 5 || y > 240)
        y = 72; // nothing below: the portal gets a platform in the sky
    std::vector<BlockPos> inside;
    for (int dx = -1; dx <= 2; ++dx)
        for (int dz = -1; dz <= 1; ++dz)
            for (int dy = -1; dy <= 3; ++dy)
            {
                const BlockPos at(x + dx, y + dy, z + dz);
                const bool edge = dx == -1 || dx == 2 || dy == -1 || dy == 3;
                Block* block = dz == 0 && edge ? Blocks::glowstone : Blocks::air;
                if (dz != 0 && dy == -1)
                {
                    if (!level->isEmptyBlock(at))
                        continue;
                    block = IsAether(level) ? s_dirt : Blocks::dirt;
                }
                level->setBlockAndUpdate(at, block->defaultBlockState());
                if (dz == 0 && !edge)
                    inside.push_back(at);
            }
    FillPortal(level, inside, true);
    return BlockPos(x, y, z);
}

void (*s_force)(PortalForcer*, boost::shared_ptr<Entity>, float, int, int);
void Force(PortalForcer* self, boost::shared_ptr<Entity> entity, float rotation, int x, int z)
{
    if (!s_leaving && !IsAether(self->level))
    {
        s_force(self, entity, rotation, x, z);
        return;
    }
    const int edge = WORLD_CHUNKS / 2 * 16 - 2 * SEARCH;
    const int limit = self->level->mDimension->getXZSize() * 8 - 2 * SEARCH;
    const int most = limit < edge ? limit : edge;
    x = x < -most ? -most : x > most ? most : x;
    z = z < -most ? -most : z > most ? most : z;
    if (s_falling) // as in the Aether: out of the sky, right below
    {
        self->level->getChunk(x >> 4, z >> 4); // an animal put where nothing is loaded is lost
        entity->moveTo(x + 0.5, 254.0, z + 0.5, entity->mYRot, entity->mXRot);
        return;
    }
    BlockPos at;
#ifdef AETHER_TEST
    const clock_t started = clock();
#endif
    if (!FindPortal(self->level, x, z, &at))
        at = BuildPortal(self->level, x, z);
#ifdef AETHER_TEST
    char took[48];
    snprintf(took, sizeof(took), "portal found or built in %u ms", (unsigned int)(clock() - started));
    Log(took);
#endif
    entity->moveTo(at.x + 0.5, at.y, at.z + 0.5, entity->mYRot, 0.0f);
    entity->mXd = entity->mYd = entity->mZd = 0.0;
}

// What the game uses for anything but players.
bool (*s_findPortal)(PortalForcer*, boost::shared_ptr<Entity>, float, int, int);
bool FindPortalFor(PortalForcer* self, boost::shared_ptr<Entity> entity, float rotation, int x, int z)
{
    if (!s_leaving && !IsAether(self->level))
        return s_findPortal(self, entity, rotation, x, z);
    // With nobody there that part of the world isn't loaded; for players the game sees to this itself.
    ServerChunkCache* chunks = static_cast<ServerChunkCache*>(self->level->getChunkSource());
    const bool create = chunks->m_createOnRequest;
    chunks->m_createOnRequest = true;
    Force(self, entity, rotation, x, z);
    chunks->m_createOnRequest = create;
    return true;
}

struct Fallen
{
    boost::shared_ptr<Entity> mount;
    boost::shared_ptr<ServerPlayer> player;
    int when;
};
std::vector<Fallen> s_fallen;

void DropHome()
{
    if (gMinecraftServer == 0 || gMinecraftServer->getPlayers() == 0)
        return;
    const std::vector<boost::shared_ptr<ServerPlayer> > players = *gMinecraftServer->getPlayers()->getPlayers();
    for (size_t i = 0; i < players.size(); ++i)
    {
        if (players[i]->mDimension != HOST_ID || players[i]->mY > 0.0 || !players[i]->isAlive())
            continue;
        const boost::shared_ptr<Entity> mount = players[i]->getVehicle();
        players[i]->stopRiding();
        s_falling = true;
        players[i]->changeDimension(0);
        if (dynamic_cast<Phyg*>(mount.get()) != 0) // or any other of the Aether's mounts
        {
            s_leaving = true;
            const Fallen next = {SendTo(mount, 0), players[i], s_ticks + 20};
            s_leaving = false;
            if (next.mount)
                s_fallen.push_back(next);
        }
        s_falling = false;
    }
    for (size_t i = 0; i < s_fallen.size(); ++i)
    {
        const Fallen f = s_fallen[i];
        if (s_ticks < f.when) // the player's game has to load the world first
            continue;
        s_fallen.erase(s_fallen.begin() + i--);
        if (f.mount->mRemoved || f.player->hasDisconnected() || !f.player->isAlive() || f.player->mOnGround
            || f.player->mLevel != f.mount->mLevel)
            continue;
        f.mount->moveTo(f.player->mX, f.player->mY, f.player->mZ, f.player->mYRot, 0.0f);
        f.mount->mXd = f.mount->mYd = f.mount->mZd = 0.0;
        f.player->mFallDistance = 0.0f;
        f.player->startRiding(f.mount);
    }
}

void HostTick(void*);
#ifdef AETHER_TEST
#include "AetherTest.inc"
#endif
void HostTick(void*)
{
    ++s_ticks;
    MoveTravellers();
    DropHome();
    MoveFollowers(s_leaving, s_falling);
    if (s_ticks % 100 == 0)
        SpawnAnimals();
#ifdef AETHER_TEST
    TestTick();
#endif
}
}

extern "C" __declspec(dllexport) int PcNativeModRegister(const PcNativeRegister* reg)
{
    s_hostType = new DimensionType(HOST_ID, L"Aether", L"_aether");
    s_clientType = new DimensionType(HOST_ID, L"Aether", L"_aether");
    for (int i = 0; i < FRAMES; ++i)
    {
        char name[24];
        snprintf(name, sizeof(name), i == 0 ? "aether_portal" : "aether_portal_%02d", i);
        s_frameSprites[i] = reg->addTexture(PC_NATIVE_ATLAS_BLOCKS, name);
    }
    s_portalSprite = s_frameSprites[0].c_str();
    const struct
    {
        const char* name;
        void* replacement;
        void* original;
    } hooks[] = {
        {"DimensionType::getById", (void*)&GetById, &s_getById},
        {"DimensionType::create() const", (void*)&Create, &s_create},
        {"MinecraftServer::getLevel", (void*)&ServerGetLevel, &s_serverGetLevel},
        {"MinecraftServer::setLevel", (void*)&ServerSetLevel, &s_serverSetLevel},
        {"McRegionLevelStorage::createChunkStorage", (void*)&CreateStorage, &s_createStorage},
        {"PlayerList::setLevel", (void*)&AddWorld, &s_listSetLevel},
        {"ServerLevel::tickBlocks", (void*)&TickBlocks, &s_tickBlocks},
        {"Minecraft::setLevel", (void*)&SetLevel, &s_setLevel},
        {"ClientPacketListener::handleRespawn", (void*)&HandleRespawn, &s_handleRespawn},
        {"ClientPacketListener::handleLogin", (void*)&HandleLogin, &s_handleLogin},
        {"ClientPacketListener::handleBlockEntityData", (void*)&HandleBlockEntity, &s_handleBlockEntity},
        {"BucketItem::emptyBucket", (void*)&EmptyBucket, &s_emptyBucket},
        {"LevelChunk::getBiome", (void*)&GetBiome, &s_getBiome},
        {"PlayerList::removePlayerFromReceiving", (void*)&RemoveReceiving, &s_removeReceiving},
        {"Minecraft::getLevel", (void*)&ClientGetLevel, &s_clientGetLevel},
        {"PlayerList::toggleDimension", (void*)&Travel, &s_toggle},
        {"PortalForcer::force", (void*)&Force, &s_force},
        {"PortalForcer::findPortal", (void*)&FindPortalFor, &s_findPortal},
        {"TextureAtlas::makeTextureAnimated", (void*)&MakeAnimated, &s_makeAnimated},
        {"Gui::renderPortalOverlay", (void*)&PortalOverlay, &s_overlay},
        {"NetherPortalParticle::Provider::createParticle", (void*)&PortalParticle, &s_portalParticle},
        {"TextureAtlas::AddModSprites", (void*)&AddModSprites, &s_addModSprites},
        {"ItemInHandRenderer::renderItem3D", (void*)&RenderItem3D, &s_renderItem3D},
        {"GlStateManager::callList", (void*)&CallList, &s_callList},
        {"Bush::mayPlaceOn", (void*)&MayPlaceOn, &s_mayPlaceOn},
        {"PickaxeItem::canDestroySpecial", (void*)&CanMine, &s_canMine},
        {"DiggerItem::getDestroySpeed", (void*)&DigSpeed, &s_digSpeed},
        {"HoeItem::useOn", (void*)&Till, &s_till},
    };
    for (size_t i = 0; i < sizeof(hooks) / sizeof(hooks[0]); ++i)
        if (!reg->hookFunction(hooks[i].name, hooks[i].replacement, static_cast<void**>(hooks[i].original)))
            return 1; // the log has the reason
    reg->addBlock("aether_portal", "Aether Portal", PC_NATIVE_TAB_NONE, &MakePortal);
    RegisterContent(reg);
    RegisterTools<MATERIALS * KINDS>(reg);
    RegisterMobs(reg);
    RegisterBunny(reg);
    RegisterStructures(reg); // new blocks go last: worlds remember the order
    RegisterMoa(reg);
    return 0;
}

PC_NATIVE_MOD_RECORD
{
    s_host = host;
    s_biome = new AetherBiome();
    s_puffed = SynchedEntityData::defineId<bool>(s_puffType, EntityType::SHEEP, EntityDataSerializers::BOOLEAN);
    StartMoa(host);
#ifdef AETHER_TEST
    host->onFrame(MoaFrame, 0);
#endif
    host->onHostTick(HostTick, 0);
    host->onMessage(OnMessage, 0);
    return 0;
}
