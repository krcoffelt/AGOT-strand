# What the verges and ruins cost to draw

**Nothing here has been built or run in Unreal.** The figures below are estimates made outside it.

## Far-away copies are not needed

`Strand.BuildTown` makes every `.sprop` a Nanite mesh, and the town and the ruins draw each mesh once for all its places. Nanite thins each mesh with distance by itself, so simpler copies would only take up disk and memory.

Triangles left for an error of one pixel (2560 wide, 90 degree view). Worked out with [meshoptimizer](https://github.com/zeux/meshoptimizer), which is not Nanite's own simplifier, so read them as a guide to the shape of the curve:

| Model | Full | 5 m | 15 m | 40 m | 100 m |
|---|---|---|---|---|---|
| bank_low_a | 64,652 | 13,231 | 857 | 134 | 28 |
| root_skirt | 21,554 | 8,595 | 2,192 | 503 | 94 |
| thorn_gap | 92,591 | 34,017 | 27,982 | 2,304 | 22 |
| home3a, whole | 147,804 | 106,327 | 59,667 | 27,833 | 23,527 |
| home3a_wrecked | 207,761 | 116,760 | 61,947 | 27,916 | 23,869 |
| hawthorn, whole | 135,894 | 124,502 | 90,756 | 40,695 | 2,220 |
| hawthorn_wrecked | 135,894 | 116,294 | 75,189 | 35,136 | 1,894 |

A ruin costs about what the thing it replaces does, and the verge banks almost nothing past 40 m. The models are unchanged.

## What was made cheaper: `StrandRuins`

While something sank, all of its models were sent to the engine again each frame, though only one of them moved. While any debris moved, so were all the pieces lying still. Sending an instance again can have its shadow drawn again. Now only what moves is sent.

Old and new code were run side by side against stand-in engine classes: 620 things, about 7 minutes of fires and blows, and three resets, each with things still sinking. What is drawn was identical on all 26,100 frames. Instances sent fell from 6.67 to 1.99 million. They go in more, smaller batches: 435,000 calls against 337,000.

Debris no longer counts towards distance-field lighting, like the arrows in `StrandEffects`. That side was not part of the comparison.

## Optional: `LEAVES.patch`, so that far trees keep their leaves

A quality fix for `StrandPieces.cpp`, not a saving. Every leaf is a loose piece. Nanite cannot join loose pieces up, so with distance it drops them, and hedges and trees thin out. Epic [recommends Preserve Area for all foliage](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-naniteenabled-content) for this reason, and the project does not set it. The same estimate gives this much leaf area left without it:

| | 40 m | 60 m | 100 m |
|---|---|---|---|
| olive_a | 94% | 55% | 0% |
| hedge_b | 100% | 88% | 8% |
| oak_a | 100% | 88% | 10% |
| hawthorn | 90% | 64% | 40% |
| orchard_oak | 100% | 99% | 88% |

The patch sets it on every piece with a Grass slot. From the repository root:

    git apply unreal/Strand/LEAVES.patch

The next start of the editor then rebuilds the whole town, which takes several minutes. UE 5.9 also offers Voxelize, but Epic still marks that as experimental, so the patch does not use it.

## What to check in Unreal

1. Does `StrandRuins` build? Burn and break a few houses and restart the battle: every ruin must go and every house come back.
2. `Tests/MeasureRendering.ps1` before and after, and `stat gpu` while a street burns: compare the Shadow Depths and Nanite lines.
3. With `LEAVES.patch`: look at an olive, a hedge and an oak from 40, 100 and 200 m, before and after. They should look as full as they do close up. If they look clumsy or cost more, leave the patch out. Nothing else depends on it.
