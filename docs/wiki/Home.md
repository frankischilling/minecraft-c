# minecraft-c

A C17 implementation of Minecraft Beta 1.7.3 for x86-64 Windows and Linux.
Development focuses on the single-player client. Full parity and unrestricted
playability remain incomplete; multiplayer and the dedicated server follow
the client work. Account authentication is the only approved gameplay exception.

Stone Buttons power redstone dust from either mouse button and survive a
save and reload. Charged Creepers draw their scrolling shell. A size-one
Slime can bump into the Player, and a larger Slime can deal damage when it
has a clear view and is in reach. Right-clicking a Bow with ammunition
fires an Arrow immediately. [Stone Buttons](../world/buttons.md),
[charged Creepers](../client/powered-creeper.md), [Slime contact](../entity/player-action.md)
and [Bow use](../item/bow-use.md)

[MobSpawner previews](Spawner-rendering) now draw a cached Pig through the actual
Chunk, TileEntity and Entity renderer paths. A monitor-2 scene returns sixteen
World/HUD frames across save/reselection and rebinds the same preview to the new
World. Spawning, larger new-identity Sets, Sign/Piston drawing and original
whole-frame equality remain unfinished or unqualified.

[Player wake during damage](Combat-and-projectiles#recursive-bed-notification-during-wake)
now reaches the original Bed update through the same wake body as direct Player
damage. A nearby orphan head or foot removes itself through the recursive
neighbor call. The foot publishes one Bed Item before wake finishes. The
[Ladder neighbor](Combat-and-projectiles#ladder-drop-during-wake) also publishes
its Item before the notifying air setter removes the Ladder. Interrupted
observers preserve each completed prefix and inserted Item. Prepared real
Arrow hits cover wake and staged failure cleanup. The
[ordinary Torch neighbor](Combat-and-projectiles#torch-removal-and-scene-inputs)
shares that execution through both support-loss removal paths. The
[Flower neighbor](Combat-and-projectiles#flower-survival-during-wake) keeps
supported Flowers and orders unsupported removal after Item publication.

[Sapling and Tall Grass neighbors](Combat-and-projectiles#sapling-and-tall-grass-during-wake)
now share that retained survival path with their actual virtual drops. Tall
Grass can remove itself without publishing an Item or requiring Math. Finite
original comparisons and actual Arrow-hit controls retain separate scopes.

[Slime removal](Combat-and-projectiles#slime-removal-and-splitting) runs through
ordinary Mob ticks. Two Windows scenes use the usual controls to pause and
save after four children replace the parent. Independent readback finds the
four living Slimes.

Graphical wake from damage, other neighbor hooks, full Mob
environment and particles, original audiovisual equality, and measured FPS
remain open.

## Start here

- [Startup and controls](Startup)
- [Build and resource import](Build-and-tests)
- [Combat and projectiles](Combat-and-projectiles)
- [World simulation](World-simulation)
- [Storage and reference evidence](Storage-and-reference)
- [Architecture](Architecture)
- [Current status](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/status.md)
- [Parity matrix](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/parity.md)
- [Test results and limits](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md)
- [Earlier evidence](History)

Import original resources locally. After import, ordinary runtime operation needs
no JVM, original archive or account services. Original resources and reference
binaries remain outside the distributed project.

[Dead Bush, Crops and Mushroom neighbors](Combat-and-projectiles#dead-bush-crops-and-mushrooms-during-wake)
now share retained wake execution. Prepared original comparisons and native
Arrow-hit controls keep their separate qualification scopes.

[Cactus and Reeds neighbors](Combat-and-projectiles#cactus-and-reeds-during-wake)
also retain recursive drops, reached Sand/Water scheduling and interrupted
range callbacks. Twenty-one prepared original profiles have Windows comparison;
broader platform, graphical and natural-play qualification remains separate.

[Lava mixing and fizz](Combat-and-projectiles#lava-mixing-during-wake) now share
retained Player wake execution. Twenty-nine prepared original profiles cover
replacement, light/height effects, two fizz passes and interrupted callbacks;
natural encounters and whole-game parity remain separate.
