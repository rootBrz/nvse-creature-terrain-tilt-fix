# Creature Terrain Tilt Fix

NVSE plugin for Fallout: New Vegas.

Creatures walking on slopes far away from you often stand at a weird angle, with their legs in the air or in the ground.
That's because the game keeps using the slope they were on earlier, or misses the ground when it checks. This plugin
makes it check again, from above the ground, and tilts them as much as the slope, which the game doesn't. It also keeps them from walking below the surface.

It also fixes corpses that sink into the ground. When a creature died with a leg or two below the surface, the body could
fall through the map, stretch, or stay half buried and twitch. Now it gets pushed back up.

## Install

Needs [xNVSE](https://github.com/xNVSE/NVSE) and game version 1.4.0.525. Get the archive from
[Releases](../../releases) and install it with a mod manager, or unpack it into `Data`.

To check that it works, open `logs/CreatureTerrainTiltFix.log` in the game folder. It should say
`installed.` for `Tilt fix (near)`, `Tilt fix (distant)`, `Turn fix (near)`, `Turn fix (distant)`, `Height fix` and `Corpse fix`. Once the main menu is up, it also says whether
each fix is `still in place`. If another plugin got in the way, the log names it when it can; the other fixes still work.

## Known issues

A corpse has no collision while it's being pushed out, so it can go through other objects. One that is mostly inside a
wall may come out on the wrong side. Corpses stuck inside each other stay that way.

## Building

`./build.sh` on Linux (clang and 32-bit MinGW), or CMake with 32-bit MSVC.

If you're curious how it works, I wrote it all down in [docs/FINDINGS.md](docs/FINDINGS.md).

## Credits

See [CREDITS.md](CREDITS.md).

GPL-3.0
