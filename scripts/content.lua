-- Recipes from the Aether's own (LGPL-3.0). Its Altar is not in yet: a furnace enchants gravitite instead.
local plank, stick, stone, gem, float = "skyroot_planks", "skyroot_stick", "holystone", "zanite_gemstone",
                                        "enchanted_gravitite"

content.recipe{result = plank, count = 4, group = "structures", ingredients = {"skyroot_log"}}
content.recipe{result = plank, count = 4, group = "structures", ingredients = {"golden_oak_log"}}
content.recipe{result = stick, count = 4, group = "misc", pattern = {"#", "#"}, key = {["#"] = plank}}
content.recipe{result = "ambrosium_torch", count = 4, group = "misc", pattern = {"A", "/"},
               key = {A = "ambrosium_shard", ["/"] = stick}}
content.recipe{result = "holystone_bricks", count = 4, group = "structures", pattern = {"##", "##"},
               key = {["#"] = stone}}
content.recipe{result = "incubator", group = "structures", pattern = {"###", "#T#", "###"},
               key = {["#"] = stone, T = "ambrosium_torch"}}
content.recipe{result = "zanite_block", group = "structures", pattern = {"###", "###", "###"}, key = {["#"] = gem}}
content.recipe{result = gem, count = 9, group = "misc", ingredients = {"zanite_block"}}

-- the game's own things, from the Aether's materials
content.recipe{result = "crafting_table", group = "structures", pattern = {"##", "##"}, key = {["#"] = plank}}
content.recipe{result = "chest", group = "structures", pattern = {"###", "# #", "###"}, key = {["#"] = plank}}
content.recipe{result = "furnace", group = "structures", pattern = {"###", "# #", "###"}, key = {["#"] = stone}}
content.recipe{result = "ladder", count = 3, group = "structures", pattern = {"/ /", "///", "/ /"},
               key = {["/"] = stick}}

local shapes = {
    sword = {"#", "#", "/"},
    pickaxe = {"###", " / ", " / "},
    axe = {"##", "#/", " /"},
    shovel = {"#", "/", "/"},
    hoe = {"##", " /", " /"},
}
for name, material in pairs{skyroot = plank, holystone = stone, zanite = gem, gravitite = float} do
    for tool, pattern in pairs(shapes) do
        content.recipe{result = name .. "_" .. tool, group = "tools", pattern = pattern,
                       key = {["#"] = material, ["/"] = stick}}
    end
end

content.smelt{input = "ambrosium_ore", result = "ambrosium_shard", xp = 0.1}
content.smelt{input = "zanite_ore", result = gem, xp = 0.7}
content.smelt{input = "gravitite_ore", result = float, xp = 1}
content.smelt{input = "skyroot_log", result = "coal@1", xp = 0.15}
content.smelt{input = "golden_oak_log", result = "coal@1", xp = 0.15}
