# Fair battles

In the open field (`Play-Field.cmd`) with no player, the Greens won 14 of 16 full battles. With `BALANCE.patch`, 16 new battles went 8 to 8. The patch changes two lines and adds one number to tune, all in `Core/StrandSim.cpp`, which `TEAM.md` reserves, so it is yours to apply. The siege (`Play-Melee.cmd`) is scored by its own rules and does not change.

**Not built or played in Unreal.** Everything here comes from the rules running by themselves.

## Apply it

From the repository root:

    git apply unreal/Strand/BALANCE.patch

It goes on `main` alone, or on the combined build (pull request 8) with or without `COMBINED.patch` and `SPEED.patch`. `git apply -R` takes it out.

## Why the Greens kept winning

They were winning on time. Both armies lost about 4,500 men by nightfall, which is about 40% of the Blacks and half of the Greens. The Blacks took the bridge, the ford and the market in all 16 battles, but they reached the castle at about 1000 s and night falls at 1320 s. By then the Greens' resolve was usually nearly spent: 1 to 20 of 100 in 12 of the 14 battles they won. Nobody ever took the castle itself, because thousands of Greens stand packed before its open gate, so in practice the Blacks win only by breaking the Greens' resolve.

`sim_test` shows the same thing on seeds 1 to 4 (Greens 4, Blacks 0), but it fights with foot and bowmen alone. The game also has the dragons, the horse and the scorpions, so I measured with those in.

## What the patch does

1. **`PlaceLost`, 0.016 before, now 0.026.** This is how much resolve the Greens lose each second for each of the bridge, the ford and the market that the Blacks hold. It moves no soldier and changes no blow. It only decides how long the Greens can hold on after they have lost the town.
2. **A gate that never shuts.** Sometimes the crowd in the town gate keeps it from closing, and the Blacks walk in. No wall is ever broken then, and the rules waited for a broken wall before they moved the fight on, so the Greens never fell back to the castle even after losing the market. Losing the market now counts too. This happened in 1 of the first 16 battles, and in 3 of the next 16, where the fix took effect. The Blacks won all three of those.

## Tune it

`PlaceLost` is at the top of `StrandSim.cpp`. Because it does not change the fighting, I could score the same 32 recorded battles again with other values:

| `PlaceLost` | Blacks win, of 32 |
|---|---|
| 0.016 (today) | 4 |
| 0.020 | 9 |
| 0.024 | 14 |
| **0.026** | **15** |
| 0.028 | 20 |
| 0.030 | 21 |
| 0.034 | 25 |

With 32 battles, take each as give or take about 5. If you would rather have the Greens as favourites, for a harder game as the Blacks, 0.020 to 0.022 does that. A later `Nightfall` helps the Blacks too, but makes battles longer.

**The player still decides it.** None of these battles had one. A player who fights well takes up to about 4.6 resolve a minute from the other side (`FDeeds::Pressure`), so either side should now be winnable, and losable. I have not measured battles with a player.

## Test

`Tests/balance_test.cpp` checks how a battle is scored, in about a second, and `run_tests.py` finds it by itself. Give it seeds and it also fights whole battles with dragons, horse and scorpions, which `sim_test` leaves out:

    cd unreal/Strand
    g++ -std=c++20 -O2 -ISource/Strand/Core Tests/balance_test.cpp Source/Strand/Core/*.cpp -o /tmp/balance
    /tmp/balance Content/StrandData/ 1 2 3 4

Each battle takes 5 to 10 minutes on one core, so run several at once. Use at least 16 seeds before judging a change: four say almost nothing. A battle that ends one way is not a failure; the test only prints who won.

`run_tests.py --battles` on seeds 1 to 4 also passes with the patch. The Blacks win seeds 1, 2 and 3 and the Greens seed 4, so each side can win there, as `TEAM.md` asks.

## How it was measured

- Seeds 1 to 16 with today's rules at 30 steps a second, seeds 17 to 32 with the patch at 60. Scored with today's number, the second group gives the Blacks 2 of 16, the same as the first, so the two groups are alike.
- All with `COMBINED.patch` and `SPEED.patch` of pull request 8 in. Weather was not in these battles.
- The 41 shorter tests (56 runs) pass with all three patches on.
