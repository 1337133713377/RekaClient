# The 3D models of the knives

| File | Original | Author | License |
| --- | --- | --- | --- |
| `butterfly.knife` | [Butterfly knife](https://sketchfab.com/3d-models/butterfly-knife-b25e6886da224169b733edcb9aae1600) | [小明一米七 (2251387929a)](https://sketchfab.com/2251387929a) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `karambit.knife` | [Karambit](https://sketchfab.com/3d-models/karambit-b3d7b23c4b834c3891030085ae3d001c) | [abbyrobb1417](https://sketchfab.com/abbyrobb1417) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| `m9.knife` | [M9 - army bayonet knife](https://sketchfab.com/3d-models/m9-army-bayonet-knife-b1d4e3823eb247a19dad7da85cece1f2) | [Maxim Lukyanov (Kakobychno)](https://sketchfab.com/Kakobychno) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

Thank you to them! We found these files in [Objaverse](https://objaverse.allenai.org), which shares the free models of Sketchfab.

**What we changed:** fewer triangles, a new texture with the shadows and the reflections painted in it, our own colors instead of theirs, no brand on the blade, and small boxes hidden inside. The animations are ours. Nothing comes from the games of Valve.

`convert.py` makes the `.knife` files from the originals. It explains how at its start.

## Add a knife

1. Find a model that may be shared and modified, such as CC0 or CC BY. Many "CS:GO" models on the Internet were taken out of the game: whoever put them online cannot give the right to use them.
2. Write how to place it in `convert.py`, run it, and add it to the list in `../Knives.cpp`. How it moves is in `../KnifeMoves.cpp` when it is held like a sword, and in `../ArmMoves.cpp` with the arm of the player.
3. Name the author here and in [THIRD_PARTY.md](../../THIRD_PARTY.md).

## If the knives become invisible after an update of Minecraft

The game calls these triangles `poly_mesh`. They work in 1.26.71, but its documentation says that they are deprecated. If a new version ignores them, the boxes inside of the models show up instead: the knife is less pretty, but it is there.
