# Changelog

Each release needs a `## <version>` section here matching `VERSION`. The release workflow publishes that section as the GitHub release notes and fails if it is missing.

## 3.1

- Fixed mod bug: creatures could still fly off after the game stuttered if NVTF (New Vegas Tick Fix) wasn't installed or its FPS fix was off.

## 3.0

- Fixed vanilla bug: scorpions still tilted on slopes, like the yellow ones at Hidden Valley. Earlier versions fixed only part of it.
- Fixed vanilla bug: creatures stood with their legs in the ground, or walked below it when far away.
- Fixed vanilla bug: creatures jerked to the side when turning on a slope.
- Fixed vanilla bug: scorpions and other creatures that tilt could fly off after the game stuttered.
- Fixed mod bug: corpses could be pushed deeper into rocks and floors instead of out.
- Works better alongside other mods. If one gets in the way, the log tells you which when it can.

## 2.3

- Fixed: corpse penetration recovery stopped after five seconds, so corpses buried later or moved with the grab key could stay buried and twitch. For dying and dead NPCs, detection now stays on for as long as the ragdoll is moving and stops five seconds after it comes to rest. Living actors and the player retain the time limit.

## 2.2

- Reverted the 2.0 tilt-angle change: it could make distant creatures twitch and rotate sharply on rocks, and did not improve their appearance enough to justify these problems.
- Fixed: creatures could hop instead of being knocked back when killed. Penetration recovery no longer erases the killing blow's knockback.

## 2.1

- Fixed: the player's own ragdoll could lose collision and fall through the ground.
- Better compatibility with other NVSE plugins that change the same parts of the game.
- New log file `logs\CreatureTerrainTiltFix.log` in the game folder. It says whether the fixes were installed and, if another plugin got in the way, where.

## 2.0

- Fixed: a corpse lying partly in the ground could lose all collision, fall through the terrain and be dragged back stretched. The engine's ragdoll penetration recovery now moves the whole ragdoll out together, and stops after `fDetectionUpdateTimeSec`.
- Fixed: a creature that died with part of its body under the terrain stayed half buried and twitched. The repaired recovery now carries it out.
- Fixed: creatures tilted less than the slope they stood on, so their uphill legs sank into the ground. The engine divided the height difference between its ground samples by the controller's full length, not by the distance between the samples.

## 1.0

- Initial release. Fixed: creatures with horizontal (probe) character controllers kept the pitch and roll of terrain they had already left while moving far from the player. The cached support heights are now refreshed before each distant update.
