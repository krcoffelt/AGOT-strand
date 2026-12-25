# Tumbleton map preview

Run [Play-Town-Test.cmd](Play-Town-Test.cmd) for a first-person walk from High Street or [Explore-Tumbleton.cmd](Explore-Tumbleton.cmd) for the valley view in the shared AGOT-test checkout. [Play-Tumbleton.cmd](Play-Tumbleton.cmd) starts the nine-phase battle on its existing terrain. The preview reuses the same town kit but has no armies, battle triggers or simulated civilians.

[Local visual comparison](Saved/Scenery/index.html) · [Layout geometry](Source/Strand/StrandPlan.cpp) · [Walking tests](Tests/plan_test.cpp)

## Controls

Use WASD to move, the mouse or arrow keys to look, and Shift for speed. F switches between walking and flying when the position below is clear. E climbs and Q descends in flight. Escape closes the preview. Press H for High Street, M for the market, L for a muddy side street or C for the castle climb. Tab cycles through the additional viewpoints. With a controller use the sticks to move and look, L3 to run, the lower face button to toggle flight, shoulders for height and the upper face button to cycle. The D-pad shortcuts are up for High Street, down for market, left for the lane and right for the castle road.

| Key | View | What to check |
|---|---|---|
| 1 | Town | Open land around the full wall circuit |
| 2 | Market | View east up Castle Street |
| 3 | Mill | Waterwheel on the pond side |
| 4 | North Gate | Camp road and gallery |
| 5 | Keep | Hill, wall and approach |
| 6 | West ford | Shallow crossing below the bend |
| 7 | Northern camp | Sightline to the town |
| 8 | River Gate | Missing central bridge span |
| 9 | South | Open fields toward Bitterbridge |
| 0 | Overhead | North at the top, as on page 5 |

## What the locations mean

The layout follows Kyle's *Tumbleton battle map research and layout plan*, especially pages 1 and 3–5. Coordinates are in metres east and north from the market. North in the preview is negative Unreal Y. The siege uses its own coordinates and navigation.

The [book account](https://awoiaf.westeros.org/index.php/Tumbleton) supports a prosperous market town at the headwaters of the Mander, with a small castle overlooking it. The side of the river, individual roads, millpond and gate positions are design decisions. The [production team](https://transcripts.foreverdreaming.org/viewtopic.php?p=372895) describes the inspiration for the conical roofs. The layout keeps those roofs alongside the tiled houses.

The PDF puts the Wolves' postern on the west for the [book sortie](https://awoiaf.westeros.org/index.php/First_Tumbleton). The [television siege](https://transcripts.foreverdreaming.org/viewtopic.php?p=372793) specifies a northeast postern and incomplete southeast works. The existing siege keeps that arrangement. Decide which approach the ram and evacuation use before moving the battle to the new map.

The new oval measures 480 × 385 m. The keep stands 15 m above the market, which is 6 m above water. The earlier 25 m rise produced a 37.5% slope. The new approach peaks at 15.2% with a parallel stone footway. The curtain wall gained 17% in height and the gatehouses gained 12%. The town has 481 houses. The 92 × 24 m market reservation opens off High Street. Five shapes of pale limestone make up 37,231 individually bedded blocks on the principal routes. Narrower cart streets have wheel grooves and damp soil. The smallest paths link the doorsteps with nearby lanes. The street layout and materials are interpretations. The two inns use different signs. The 25 cultivated parcels and their hedges share the same boundaries. The western and northern fords have 44 cm of water at their centers. The two inns share a model. The warehouse marks the stable lot. The millpond has no built weir. Walking checks approximate the main structures, house footprints, entrances, deep water and bridge deck. The market booths, carts and well have approximate walking bounds. Other decorative props, towers and courtyard walls still need detailed collision. The preview does not simulate the other battles.

## Reproduce the checks

Run Tests/CheckSiegeCore.ps1 from a Visual Studio developer shell. The plan test checks door links, 21 street widths, nine connecting paths, walks from the gates, the street leading to the keep, plot separation, the shallow crossings and the break in the bridge.

Use the Development Editor build with -game -TumbletonPlan -PlanPhotos -RenderOffscreen -unattended -nosound -ForceRes -ResX=3840 -ResY=2160 for thirty stills. For repeatable timing add -benchmark -fps=30 -benchmarkseconds=70 and -ExecCmds="r.DynamicRes.OperationMode 0,r.ScreenPercentage 100". The captures go to Saved/Screenshots/WindowsEditor. PLAN_TIMING lines in the log sample 36 wall-clock frame intervals per view after a camera cut, excluding the screenshot. These are short static samples on an empty map. Use -game -SiegeHero=0 -SiegeScenery to capture the separate live siege views.

The source meshes are in Art/Town. The house and canvas generators run through tools/battlefield/siege_town.py. The additional generators are footly.py, gallery_roof.py, market.py, mill.py, olive.py, refuge.py, works.py, terrace.py, yard.py, market_bay.py, valley_trees.py, hawthorn.py, steps.py, dooryard.py, market_well.py, inn_signs.py, wind_tree.py, shade_tree.py, trail_grit.py and limestone_setts.py in that folder. Each takes Art/Town as its output directory. Use tumbleton.py with the output directory and names willow, rick, fence and barn for the remaining country pieces. Use Blender Python with NumPy, SciPy and scikit-image installed. Normal editor startup handles import. The optional -StrandSceneryOnly editor flag restricts startup generation to the terrain, sky and town.

