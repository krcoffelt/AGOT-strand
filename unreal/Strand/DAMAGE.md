# Destruction and burn damage: hooking it in

Scenery now warms, catches fire and gives way where it stands, or is knocked down, and is then drawn as a different model. Everything is in new files. No existing file was changed.

| File | What it is |
|---|---|
| `Source/Strand/Core/StrandDamage.h`, `.cpp` | The rules, as plain C++17: heat, burning, spreading, blows, tumbling debris |
| `Source/Strand/StrandRuins.h`, `.cpp` | The Unreal side: swaps the models and draws the debris |
| `Tests/damage_test.cpp` | Runs the rules without Unreal |
| `tools/battlefield/ruins.py` | Makes the ruins out of the finished models in `Art/Town` |

**`StrandRuins` has never been compiled against Unreal.** It was only checked against stand-in headers.

## 1. Build the models

The baked `.sprop` files are already in `unreal/Strand/Art/Town`. Open the project in the editor once. `strand_town.py` then builds them like the rest of the town. To make them again, from `tools/battlefield` (needs numpy and takes a few minutes):

    python ruins.py ../../unreal/Strand/Art/Town
    python ruins.py --check ../../unreal/Strand/Art/Town

There are 98 files: `_burnt`, `_wrecked` and `_razed` (both) for 31 models, and five `debris_` pieces. A model without its three ruins cannot be damaged, so nothing breaks if they are missing.

## 2. Add the hookup lines

`StrandBattle.h`

    #include "StrandRuins.h"
    FStrandRuins Ruins;                          // beside Effects

`StrandBattle.cpp`

    Ruins.Open(this, Keep);                      // after StrandField::Open(this, Keep, Gates)
    Ruins.Reset();                               // in Muster, after Effects.Reset()
    if (bField) Ruins.Frame(Effects, *Dragons[0], *Dragons[1], Eye, Dt);      // in Tick, after Effects.Frame

`StrandMounts.cpp`, in `ShowBeasts`, beside `Effects.Claw`

    Ruins.Claw(N, *Dragons[S], C.Length);

Optional, in `FStrandScorpions::Happened`: `Game.Ruins.Bolt(E);`. For any other heavy blow: `Ruins.Damage.Strike(At, Way, EnergyInKilojoules, RadiusInMetres)`. A house needs about 900 kJ, a wagon 90, a tent 60.

## How it fits with what is there

- **Dragonfire.** `Frame` reads `FFx::Hot` from the new dragonfire (`Core/StrandFlame.h`) if it is there. If not, it uses `FDragon::Hit` while `bScorching`. The two branches can be merged in either order.
- **The town's houses.** `FTownFire` still decides which of them catch. Each frame `FDamage::Join` writes `Town.Fire` to follow the fuel that is left, and lowers `Eaves` and `Ridge` in `Town.Houses` once the roof is in. `Reset` puts them back.
- **Everything else** catches by its own heat and can pass fire to its neighbours, mostly down the wind.
- **Weather.** `FDamage::Breeze` (metres a second) and `FDamage::Rain` (0 to 1) can be set at any time. Rain slows spreading and young fires by up to 60% and puts embers out up to twice as fast. Dragonfire lights things just as fast in it. Left alone, nothing changes.
- **The battle is not touched.** For walking and for arrows, a ruin counts as the thing it replaces.

## What to look at

1. Does it build, and does the log say how many things can be damaged?
2. A dragon's pass over the camp: canvas and thatch catch at once, timber a few seconds later or from the burning ground.
3. A burning house gives way twice: the roof goes in when `FThing::Fuel` passes 0.45, and part of the walls when it passes 0.15. Each time the old model sinks into the ruin for about 3 seconds (`FThing::Give`, `FDamage::Sinking`), and pieces drop beside it. Nothing should be thrown up or outwards. Does any of the old model show outside the walls that stay?
4. Shadows of things that vanish. `Open` changes their `ShadowCacheInvalidationBehavior` from `Static` to `Rigid`, so please check what that costs.
5. Frame time. On the container this was written in, the rules took 0.12 to 0.17 ms on average with 3,000 things and up to 388 alight, with single frames up to 1.7 ms. `TEAM.md` allows Effects 0.3 ms.

## Known limits

- Only a heavy blow to something that has not burnt throws pieces. Once a thing burns, or has lost a fifth of its fuel, a blow makes it crumble in place as well.
- The wrecked models always break down towards their own +X, whichever way the blow came. The loose pieces do fly the right way.
- Pieces of debris do not collide with one another or with walls, only with the ground.
- A thing does not darken before its model changes. `FThing::Char` (0 to 1) is ready for a material that wants it.
- Castle, walls, towers, bridge, mill, inn, forge, sept and the large trees have no ruins yet.
- Burning is much faster than in life: a house falls in after about 80 seconds. The numbers are in one table at the top of `StrandDamage.cpp`.
- Ash and rubble heaps use the Cloth slot, because the kit has no soil material.
