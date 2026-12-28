# Creature Terrain Tilt Fix

NVSE plugin for Fallout: New Vegas.

Creatures walking on slopes far away from you often stand at a weird angle, with their legs in the air or in the ground.
That's because the game keeps using the slope they were on earlier. This plugin makes it check the ground again.

It also fixes corpses that sink into the ground. When a creature died with a leg or two below the surface, the body could
fall through the map, stretch, or stay half buried and twitch. Now it gets pushed back up.

## Install

Needs [xNVSE](https://github.com/xNVSE/NVSE) and game version 1.4.0.525. Get the archive from
[Releases](../../releases) and install it with a mod manager, or unpack it into `Data`.

To check that it works, open `logs/CreatureTerrainTiltFix.log` in the game folder. It should say `All fixes installed.`
If it doesn't, some other plugin probably changes the same code.

## Known issues

A corpse has no collision while it's being pushed up, so it can go through other objects, and sometimes it may move in
the wrong direction. Corpses stuck inside each other stay that way.

## Building

`./build.sh` on Linux (clang and 32-bit MinGW), or CMake with 32-bit MSVC.

If you're curious how it works, I wrote it all down in [FINDINGS.md](FINDINGS.md).

## Credits

SafeWrite comes from WallSoGB's [Fallout-Real-Time-Menus](https://github.com/WallSoGB/Fallout-Real-Time-Menus). The rest
is in [CREDITS.md](CREDITS.md).

GPL-3.0
