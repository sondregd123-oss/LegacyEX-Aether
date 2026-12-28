# Aether for LegacyEX

An early, unofficial fan port of [The Aether](https://github.com/The-Aether-Team/The-Aether) to
[LegacyEX](https://github.com/Xymifun/LegacyEX-PC) on Windows. It adds a fourth world of floating islands.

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

- The portal: works like a Nether portal, for players and items
- Floating islands, made with the terrain formula of The Aether for 1.21.1
- Aether grass and dirt, holystone, icestone, quicksoil
- Ambrosium, zanite and gravitite ore
- Skyroot, golden oak and crystal trees, saplings, flowers
- Cold, blue and golden clouds, waterfalls and lakes

## What is missing

- Aether mobs, dungeons and bosses
- Tools, armour and recipes
- Berry bushes, golden amber and the biggest clouds
- The Aether's own sky colours
- Falling back into the Overworld: for now, falling off an island kills you
- In split screen, one player cannot be in the End while another is in the Aether

## Which game version

| Aether | LegacyEX |
|---|---|
| 0.3, 0.3.1 | The `v0.1.2` release as updated on 27 December 2026 (content version `27f5a6a254fd9736`) |

The DLL only loads in the game version it was built for. After a game update it may need building again.

## Building

You need the Android NDK's clang, a MinGW-w64 GCC, and the LegacyEX source and native SDK of the exact game version.
Version 0.3.1 was built from LegacyEX commit `b58942f`. The variables are explained at the top of [build.sh](build.sh).

## Credits and license

The Aether was made by The Aether Team. The terrain, generation and block settings here follow the source code of their
1.21.1 version, which is under the [LGPL-3.0](LICENSE-AETHER-CODE.txt). This port is under the [GPL-3.0](LICENSE).

None of their textures, models or sounds are used. The textures here are simple placeholders made for this port.

This project is not made or approved by The Aether Team, the LegacyEX developers, Mojang or Microsoft.
