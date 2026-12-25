# Temporary injuries: hooking them in

A hard, unblocked hit gives the player one injury at a time, to the arm, leg or torso. It changes how he fights for a few seconds and then passes. This is section 3 of `outputs/Tumbleton/Combat-Weather-and-Dragon-Gameplay-Prompt.md`. Everything is in new files. No existing file was changed.

| File | What it is |
|---|---|
| `Source/Strand/Core/StrandInjury.h`, `.cpp` | The rules and the poses, as plain C++17. Every rule number is in `FInjuryTuning` |
| `Source/Strand/StrandInjuryInput.h` | The one button |
| `INJURY.patch` | The hookup for `StrandBattle` and `StrandCloseCombat.h` |
| `Tests/injury_test.cpp` | Checks the rules, mostly at 20 to 144 frames a second |

**None of this has been compiled in Unreal or played there.**

## Set up

The patch goes on top of the combined build (pull request 8), after `COMBINED.patch`. From the repository root:

    git apply unreal/Strand/COMBINED.patch
    git apply unreal/Strand/INJURY.patch

To take it out: `git apply -R unreal/Strand/INJURY.patch`. To switch it off, take out the line in `Begin` that makes `Injury`.

It also works without the new close combat of pull request 6. The patch will not apply there, so add its lines by hand, leave out those that mention `Duel`, and pass `nullptr` as the last argument of `Injury->Before`. The third blow of the old chain is then the one that recovers slowly.

## What the player gets

| Hit | What he sees | What it does |
|---|---|---|
| Arm | The sword sinks, then he takes a fresh grip | A heavy blow takes 25% longer to recover from. A bow draws at 82% speed |
| Leg | He dips on one side, with uneven footfalls | Sprint at 80%. Walking and climbing are unchanged |
| Torso | He stoops and heaves for breath | Stamina returns at 60% speed |

- **It follows the blow.** Each soldier attack hurts the part its animation reaches. Arrows hurt where they go in. A horse or a dragon's tail hurts a leg.
- **What counts:** a hit that takes 9 health, or 7.5 on the leg. Light thrusts, shoves, fire, blocks and parries never cause one.
- **It passes** 5 seconds after he was last struck, or 14 seconds after it began, whatever happens. No new one comes for 9 seconds after that. A new one can replace one that is at least 3 seconds old.
- **Binding:** hold **B**, or **right on the direction pad**, for 2.2 seconds. He can walk slowly meanwhile. Being struck, or attacking, guarding, dodging or running, breaks it off.
- **Blood stays** until he falls, as a faint red over the whole body. The material has no way to stain one limb.
- On a horse, a ladder or an engine nothing new is inflicted and he cannot bind, but an injury he already has still passes.

## How often

Simulated players in the press at Stone Bridge, new close combat, 12 runs of 30 seconds each. The share of the time each was injured:

| | Jeyne | Pate | Alys | Wat |
|---|---|---|---|---|
| Mashes attack | 60% | 47% | 55% | 14% |
| Reads, parries, mixes | 29% | 11% | 12% | 1% |

For Alys, with and without injuries: kills 18.0 against 18.2 when played well, and 16.7 against 16.7 when mashing. So they are felt, but do not decide fights. These are scripts, not people. Arms are hurt most often, because the hard blows come from above. If legs are too rare, lower `LeastLeg`.

## Checked, and not

- `injury_test.cpp` passes on `main` and with the combined build, where it also checks the link to `FDuel`.
- The patched `StrandBattle.cpp` went through clang with stand-ins for Unreal's headers. The patch added no errors. That catches wrong names, not everything Unreal would refuse.
- The third-person poses were drawn on the levy swordsman. **The first-person ones were only checked for smoothness, not looked at.** Please look at those first.
- Cost: well under 0.001 ms a frame.

## Still to do

- **A sharp breath.** The game has no such sound. A quiet shout stands in for it (`bExhale`).
- **Torn clothing** needs art.
- **The controls page** in `StrandScreens.cpp` needs the bind button.
- **Bodies from a pack** (`Troupe.Star`) do not show the poses. The effects still apply.
