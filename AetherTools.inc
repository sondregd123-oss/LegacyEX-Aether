// Tools (numbers from AetherItemTiers.java, abilities from item/tools/abilities, LGPL-3.0). Part of Aether.cpp.

enum { SKYROOT, HOLYSTONE, ZANITE, GRAVITITE, MATERIALS };
enum { SWORD, SHOVEL, PICKAXE, AXE, HOE, KINDS };
const char* const TOOL_IDS[MATERIALS] = {"skyroot", "holystone", "zanite", "gravitite"};
const char* const TOOL_KINDS[KINDS] = {"sword", "shovel", "pickaxe", "axe", "hoe"};
Item* s_tools[MATERIALS][KINDS];

const Item::Tier* ToolTier(int material)
{
    static const Item::Tier* tiers[MATERIALS];
    if (tiers[0] == 0)
    {
        tiers[SKYROOT] = new Item::Tier(0, 59, 2.0f, 0.0f, 15, 0);
        tiers[HOLYSTONE] = new Item::Tier(1, 131, 4.0f, 1.0f, 5, 1);
        tiers[ZANITE] = new Item::Tier(2, 250, 6.0f, 2.0f, 14, 2);
        tiers[GRAVITITE] = new Item::Tier(3, 1561, 8.0f, 3.0f, 10, 3);
    }
    return tiers[material];
}

bool Repairs(int material, not_null_ptr<ItemInstance> with)
{
    return with->getItem() == (material == ZANITE ? s_zaniteGemstone
                                                  : Item::byBlock(material == SKYROOT     ? s_planks
                                                                  : material == HOLYSTONE ? s_holystone
                                                                                          : s_enchantedGravitite));
}

// shortcut: gravitite tools do not lift blocks yet (needs a floating block entity).
template <class Base> class AetherDigger : public Base
{
public:
    explicit AetherDigger(int material) : Base(ToolTier(material)), m_material(material) {}
    virtual float getDestroySpeed(not_null_ptr<ItemInstance> item, const BlockState* state)
    {
        const float speed = Base::getDestroySpeed(item, state);
        if (m_material != ZANITE || speed <= 1.0f)
            return speed;
        return speed * (2.0f * item->getDamageValue() / item->getMaxDamage() + 0.5f); // faster as it wears down
    }
    virtual bool mineBlock(not_null_ptr<ItemInstance> item, Level* level, const BlockState* state, const BlockPos& pos,
                           boost::shared_ptr<LivingEntity> entity)
    {
        if (m_material == HOLYSTONE && !level->mIsClientSide && state->getDestroySpeed(level, pos) > 0.0f
            && Base::getDestroySpeed(item, state) > 1.0f && level->mRandom->nextInt(50) == 0)
            Block::popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(s_ambrosiumShard)));
        return Base::mineBlock(item, level, state, pos, entity);
    }
    virtual bool isValidRepairItem(not_null_ptr<ItemInstance>, not_null_ptr<ItemInstance> with)
    {
        return Repairs(m_material, with);
    }

private:
    int m_material;
};

template <class Base> class AetherHandTool : public Base // swords and hoes
{
public:
    explicit AetherHandTool(int material) : Base(ToolTier(material)), m_material(material) {}
    virtual bool isValidRepairItem(not_null_ptr<ItemInstance>, not_null_ptr<ItemInstance> with)
    {
        return Repairs(m_material, with);
    }

private:
    int m_material;
};

template <int N> void* MakeTool(int)
{
    const int material = N / KINDS, kind = N % KINDS;
    Item* item = kind == SWORD     ? static_cast<Item*>(new AetherHandTool<SwordItem>(material))
                 : kind == SHOVEL  ? static_cast<Item*>(new AetherDigger<ShovelItem>(material))
                 : kind == PICKAXE ? static_cast<Item*>(new AetherDigger<PickaxeItem>(material))
                 : kind == AXE     ? static_cast<Item*>(new AetherDigger<AxeItem>(material))
                                   : static_cast<Item*>(new AetherHandTool<HoeItem>(material));
    item->setIconName(s_itemSprites[std::string(TOOL_IDS[material]) + "_" + TOOL_KINDS[kind]]);
    return s_tools[material][kind] = item;
}

template <int N> void RegisterTools(const PcNativeRegister* reg)
{
    RegisterTools<N - 1>(reg);
    static const char* const materials[MATERIALS] = {"Skyroot", "Holystone", "Zanite", "Gravitite"};
    static const char* const kinds[KINDS] = {"Sword", "Shovel", "Pickaxe", "Axe", "Hoe"};
    const int m = (N - 1) / KINDS, k = (N - 1) % KINDS;
    const std::string id = std::string(TOOL_IDS[m]) + "_" + TOOL_KINDS[k];
    s_itemSprites[id] = reg->addTexture(PC_NATIVE_ATLAS_ITEMS, id.c_str());
    reg->addItem(id.c_str(), (std::string(materials[m]) + " " + kinds[k]).c_str(), PC_NATIVE_TAB_TOOLS, MakeTool<N - 1>);
}
template <> void RegisterTools<0>(const PcNativeRegister*) {}

bool UsedSkyrootPickaxe(not_null_ptr<ItemInstance> tool)
{
    return tool->getItem() == s_tools[SKYROOT][PICKAXE] && Enchanted(tool, Enchantments::SILK_TOUCH) == 0;
}
bool UsedAmberAxe(not_null_ptr<ItemInstance> tool)
{
    return (tool->getItem() == s_tools[ZANITE][AXE] || tool->getItem() == s_tools[GRAVITITE][AXE])
           && Enchanted(tool, Enchantments::SILK_TOUCH) == 0;
}

// Any shovel digs the Aether's ground, and any hoe tills it (into the game's own farmland).
float (*s_digSpeed)(DiggerItem*, not_null_ptr<ItemInstance>, const BlockState*);
float DigSpeed(DiggerItem* self, not_null_ptr<ItemInstance> item, const BlockState* state)
{
    Block* block = state->getBlock();
    if ((IsSoil(block) || block == s_quicksoil) && dynamic_cast<ShovelItem*>(self) != 0)
        return self->mSpeed;
    return s_digSpeed(self, item, state);
}

InteractionResult::EInteractionResult (*s_till)(HoeItem*, boost::shared_ptr<Player>, Level*, const BlockPos&,
                                                InteractionHand::EInteractionHand, const Direction*, float, float, float,
                                                bool);
InteractionResult::EInteractionResult Till(HoeItem* self, boost::shared_ptr<Player> player, Level* level,
                                           const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                           const Direction* direction, float x, float y, float z, bool simulate)
{
    const InteractionResult::EInteractionResult result =
        s_till(self, player, level, pos, hand, direction, x, y, z, simulate);
    if (result != InteractionResult::eInteractionResult_Pass || direction == Direction::DOWN
        || !IsSoil(level->getBlock(pos)) || !level->isEmptyBlock(pos.above()))
        return result;
    if (!simulate)
        self->setBlock(player->getItemInHand(hand), player, level, pos, Blocks::farmland->defaultBlockState());
    return InteractionResult::eInteractionResult_Success;
}
