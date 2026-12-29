# Aether for LegacyEX

An early, unofficial fan port of [The Aether](https://github.com/The-Aether-Team/The-Aether) to
[LegacyEX](https://github.com/6finality/LegacyEX) on Windows. It adds a fourth world of floating islands, with
its own animals, dungeons, tools and recipes.

![The Aether portal on an island](screenshot.png)

**LegacyEX only.** It does not work on other versions of Legacy Console Edition.

## Before you install

- **Use a new world.** While the mod is on, every world you open gets an Aether added to its save. Without the mod, its
  blocks and items disappear from that world. Back up worlds you care about.
- **This is an early version.** See what is missing below.
- **Playing together:** everyone needs the same version of this mod. You cannot join games that don't have it. Online
  play has not been tested yet.

## Install

1. Download `Aether.zip` from [Releases](../../releases/latest).
2. Close the game and unzip it into the game folder, next to `Minecraft.Client.exe`. You should end up with
   `Windows64/mods/aether`.
3. Start the game and make a new world.

To remove it, delete `Windows64/mods/aether`. With [Tumble](https://github.com/sondregd123-oss/Tumble) you can also turn
it on and off in the game.

The mod contains a DLL. Only install mods from people you trust.

## Getting there

Build a glowstone frame shaped like a Nether portal, use a water bucket inside it, and stand in it.

## What works

- The portal: works like a Nether portal, for players, animals and items
- Floating islands, made with the terrain formula of The Aether for 1.21.1, under a lilac sky
- Its own dimension next to the Overworld, Nether and End: in split screen each player can be in a different one
- Falling off an island drops you back into the Overworld, together with the animal you are riding
- Aether grass and dirt, holystone, icestone, quicksoil
- Skyroot, golden oak and crystal trees, saplings, flowers, berry bushes, golden amber
- Cold, blue and golden clouds, wide clouds below the islands, waterfalls and lakes
- Bronze dungeons (see below)
- Ambrosium, zanite and gravitite ore
- Survival: planks, sticks, torches, recipes, and swords, pickaxes, axes, shovels and hoes of skyroot, holystone, zanite
  and gravitite

### Animals

Each has a spawn egg in Creative. All but the moa follow blue berries and breed with them.

- **Phyg** and **flying cow**: they glide. Put a saddle on one and hold jump to fly. Flying cows give milk.
- **Sheepuff**: puffs up after eating Aether grass twice, then floats down and gives more wool.
- **Aerbunny**: right-click it to wear it on your head. You fall slowly, and holding jump makes small hops in the air.
- **Moa**: a big gliding bird, blue, white or black. Wild ones cannot be tamed, but they lay eggs. Put an egg in an
  **incubator** (8 holystone around an ambrosium torch) with ambrosium torches as fuel. Feed the baby blue berries three
  times when it is hungry, then saddle it. Press jump in the air to fly higher: 3, 4 or 8 times, by colour.

### Bronze dungeons

Rooms inside the bigger islands, with chests, joined by hallways, and a tunnel out through the side. Look for low broken
stone walls on the grass: most dungeons have them above. Some floor blocks are traps that call a **sentry**, which hops
at you and blows up. In a world from an older version, dungeons are only in places nobody has been yet.

The **Slider** sleeps on the altar in the biggest room. Only a pickaxe hurts it. The first hit wakes it and shuts the
room, and then it slides at you, breaking pillars and blocks you place. It drops a key for the reward chest in the floor
under the altar. If everyone leaves or dies, the room opens and it goes back to sleep. Dungeons made by an older version
have no Slider.

## What is missing

- Silver and gold dungeons, chest mimics, and the Aether's other monsters
- The Altar: for now a furnace turns gravitite ore into enchanted gravitite
- Armour, accessories, darts and other loot
- The Aether's own sounds and music: the game's sounds are used instead

## Which game version

| Aether | LegacyEX |
|---|---|
| 0.3, 0.3.1, 0.8, 0.10, 0.11, 0.12 | The [`v0.1.2` release of 6finality/LegacyEX](https://github.com/6finality/LegacyEX/releases/tag/v0.1.2), exported 27 December 2026 (build `d7890ed5776b`) |

You can find your build in the game's `BUILD.txt`. The DLL only loads in the game version it was built for, and other
builds of LegacyEX have not been tested. After a game update it may need building again.

## Building

You need the Android NDK's clang, a MinGW-w64 GCC, and the LegacyEX source and native SDK of the exact game version.
Version 0.12 was built from LegacyEX commit `b58942f`. The variables are explained at the top of [build.sh](build.sh).

## Credits and license

The Aether was made by The Aether Team. The terrain, generation, dungeon placement, blocks, tools, recipes and animals here follow the source code of their
1.21.1 version, which is under the [LGPL-3.0](LICENSE-AETHER-CODE.txt). This port is under the [GPL-3.0](LICENSE).

None of their textures, models, sounds or room designs are used; the dungeon rooms here are this port's own. The textures here are simple placeholders made for this port.

This project is not made or approved by The Aether Team, the LegacyEX developers, Mojang or Microsoft.
