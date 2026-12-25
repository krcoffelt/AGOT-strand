# Tumbleton roadside verges: handoff

Six `.sprop` pieces made by `tools/battlefield/town_verges.py`. Not yet opened in Unreal.

## Build

Python 3 and NumPy, from the repository root:

```
python tools/battlefield/town_verges.py unreal/Strand/Saved/Scenery/Handoff/Verges
python tools/battlefield/town_verges.py unreal/Strand/Saved/Scenery/Handoff/Verges thorn_gap
```

Seeds are fixed. Two separate runs on one machine gave identical files. `Saved/` is ignored by git, so the baked files are kept beside this note in `outputs/Tumbleton/Verges`, with the previews.

## Pieces

Metres. Y up, ground at Y=0, length along X, road towards +Z. "Above ground" includes grass.

| Piece | Length x depth | Above ground | Below ground | Triangles | Slots |
|---|---|---|---|---|---|
| bank_low_a | 2.28 x 0.79 | 0.25 (soil 0.21) | 0.08 | 64,652 | Wood, Cloth, Grass |
| bank_low_b | 1.90 x 0.74 | 0.15 (soil 0.12) | 0.08 | 49,826 | Stone, Cloth, Grass |
| ditch_tuft | 0.98 x 0.85 | 0.38 | 0.02 | 6,300 | Grass |
| thorn_gap | 2.97 x 1.20 | 1.69 | 0.14 | 92,591 | Wood, Grass |
| root_skirt | 2.27 x 2.11 | 0.28 | 0.10 | 21,554 | Wood, Cloth, Grass |
| yard_weeds | 1.88 x 0.40 | 0.42 | 0.04 | 9,986 | Wood, Grass |

## Soil is in the Cloth slot

The kit has no soil surface. `M_KitStone` grows moss on level ground, which put a green edge round the banks in the preview. `M_KitCloth` is matte and takes its colour from the vertices, so soil uses that slot and nothing else in these pieces does. You can override the Cloth slot with the lane mud. Its UVs are all at one point, so the replacement must map from world position.

## Placing

- **Banks:** alternate a and b, about 1.85 m centre to centre, so the tapered ends overlap by about 0.25 m. Yaw within 8 degrees and scale 0.85 to 1.15 hide the repeat. On the far side of a lane, turn the piece 180 degrees so that +Z still faces the road.
- **ditch_tuft:** over the joints between banks, about 0.35 m towards the road. Any yaw within 60 degrees.
- **thorn_gap:** `hawthorn` runs along Z, so turn it 90 degrees. At 0.75 scale its centre sits about 5.8 m from the centre of the gap.
- **root_skirt:** put the origin at the trunk's centre. The open middle is about 0.3 m in radius, and trunks of 0.35 to 0.5 m at the ground cover the root heads. Any yaw.
- **yard_weeds:** the wall goes at local Z = -0.2.
- **Slopes:** tilt each piece to the ground. The soil rims reach at least 0.06 m below Y=0, which is how much unevenness they hide.

## Checked, on the baked files

- All values are finite, all indices are in range, and there are no zero-area triangles.
- Every root, twig, leaf, stone and clod reaches the ground or touches something that does.
- Every open soil edge is at least 0.059 m underground. Wood and stones are closed, apart from the bases of thorns, which sit inside the twigs.
- Under root_skirt, the only gaps are at the root heads, within 0.5 m of the centre, where the trunk stands.
- Viewed from about 1.6 m on a flat lane and on a 9 degree slope, with the project's own hawthorn, trees and terrace wall.

The previews approximate the kit materials in a browser renderer. The lane, grass and lighting in them are stand-ins.

## Still needed in Unreal

1. Import. `Strand.BuildTown` only reads `Art/Town`, so copy the files there first.
2. Match soil colour to the real lane mud, or override the Cloth slot.
3. Check foliage from the garden side. Leaf fronts face the road, and backs are darker.
4. Check Nanite and shadow cost where many banks repeat, and the fallback mesh for thin grass and twigs.
5. Decide on collision. None is included. The banks are low enough to walk over, and thorn_gap probably needs a simple blocker on each side.
