# One build with pull requests 1 to 7 and 9 to 15

This branch holds the roadside verges (1), dragonfire (2), destruction and burn damage (3), soldier movement (4), dragon movement (5) and close combat (6). They merged without conflicts. It also has the automatic tests (7) and the faster battle rules (9), temporary injuries (10), falling horses (11), wind and rain (12), ruins that cost less to draw (13), tests with random battles (14), and fairer open-field battles (15). `COMBINED.patch` holds every hookup line of 3, 4, 6, 10, 11 and 12 for the reserved files, so this page replaces the setup steps in `DAMAGE.md`, `GAIT.md`, `DUEL.md`, `INJURY.md`, `HORSES.md` and `WEATHER.md`. Those files still explain how each part works and what its limits are.

**None of this has been built or run in Unreal yet.** See "What was checked" at the end.

## Set up

1. Fetch and check out the branch in a clean copy of the project:

       git fetch origin claude/project-thread-tx46jx
       git checkout claude/project-thread-tx46jx

2. From the repository root, add the hookup:

       git apply unreal/Strand/COMBINED.patch

   Do not apply `GAIT.patch`, `INJURY.patch`, `HORSES.patch` or `WEATHER.patch` as well, and do not add the lines from `DAMAGE.md` or `DUEL.md`: they are already in it. To take it all out again: `git apply -R unreal/Strand/COMBINED.patch`.

   Then add the faster rules, which change only `StrandSim`:

       git apply unreal/Strand/SPEED.patch

   Each patch can be put in or taken out alone, in any order. `SPEED.md` says how to time the battle with and without it.
   Then make the open-field battle fair, which changes three lines of `StrandSim.cpp`:

       git apply unreal/Strand/BALANCE.patch

   This one is a matter of taste, so it stays apart. Without a player the Greens won 14 of 16 full battles. With the patch 16 others went 8 to 8. The number `PlaceLost` sets how even it is, and `BALANCE.md` has a table for it. The siege does not change.
3. Generate the Visual Studio project files again (there are new source files) and build the editor target.
4. Open the project once and wait for "ready" in the Output Log. This first start is long: it imports three larger effect textures, rewrites the fire and smoke materials, builds 98 ruin models, makes the rain material, and makes the ground, grass and flags again so that they read the shared wind.
5. Optional, and best left until the rest has been looked at: `git apply unreal/Strand/LEAVES.patch` keeps the leaves on far trees and hedges. The next start of the editor then builds the whole town again, which takes several minutes. Nothing else depends on it, and `TOWN-COST.md` says what to compare.
6. Look in the log for `things can be damaged` with a number above 0, and for shader errors in `M_Fx*`, `M_Field*` and `M_Rain`.

If the patch does not apply, your copies of the reserved files have moved on since `main` at `ddedc5d`. The table below says what goes where, and the lines are in `DAMAGE.md`, `GAIT.patch`, `DUEL.md`, `INJURY.patch`, `HORSES.patch` and `WEATHER.patch`.

| File | What the patch adds | For |
|---|---|---|
| `StrandBattle.h` | `Duel` and then `Injury`, after `Fighter`, `Sim` and `Dragons`, `Ruins`, after `Effects`, and `Weather` | 3, 6, 10, 12 |
| `StrandBattle.cpp` | `EndPlay`, `Muster`, `Begin`, the player's part of `Tick`, `Ruins.Open` and `Ruins.Frame`, `Strand.Gait`, the middle distance, which attack clip the player shows, his wounds, and who draws a dead siege rider, and the weather | 3, 4, 6, 10, 11, 12 |
| `StrandCloseCombat.h` | Each man's own walk and stance, and the poses of a wounded player | 4, 10 |
| `Core/StrandFootwork.h` | A boot that is still swinging is not held | 4 |
| `StrandMounts.cpp` | A landing or a tread breaks scenery | 3 |
| `StrandScorpions.cpp` | A bolt that misses can break light scenery. Optional | 3 |
| `StrandCavalry.h/.cpp` | Horses that fall as bodies, with the sound and dust when they land | 11 |
| `Core/StrandHorse.h/.cpp`, `Core/StrandSaddle.cpp` | A horse remembers which way the last blow went | 11 |
| `Core/StrandSim.h`, `Core/StrandHeroes.cpp` | A hard stop takes a little longer on soaked ground | 12 |
| `StrandEffects.h/.cpp`, `StrandSound.h/.cpp` | Smoke, dust and splashes follow the weather, and steps on wet ground sound like mud | 12 |
| `init_unreal.py`, `strand_field.py`, `strand_town.py` in `Content/Python` | Grass, ground and flags read the shared wind and wetness | 12 |

Some edits had to be put in order or changed: in `Muster`, `Injury` is let go before `Duel` and `Duel` before `Fighter`, and `Ruins` is reset after `Effects`. In `Tick`, `Ruins.Frame` runs after `Effects.Frame`, because it reads the heat that the fire has just left. `Weather.Before` runs just before `Sim->Step`, and `Weather.Frame` before `Effects.Frame`. A local variable called `Weather` in the code that makes the clouds is now called `Cover`, because it hid the new member and Unreal can refuse that.

The verges are the one part that the patch does not place. Copy the six `.sprop` files from `outputs/Tumbleton/Verges` into `unreal/Strand/Art/Town`, run `Strand.BuildTown` and place them as `HANDOFF.md` beside them says. They can wait: nothing else needs them.

## One test run

**On foot,** `Play-Field.cmd` (the open field, as Alys at Stone Bridge):

1. Slash (left button), thrust (wheel up), overhead (wheel down), kick (Z). Keep the button down for a heavy blow. Guard during the wind-up to feint. In third person each should show its own movement.
2. Raise the guard just before a blow lands, then strike. That should be faster and harder.
3. Press V and do it again. A thrust and a kick still look like a cut in first person.
4. Watch a company from about 5 m and from 15 m, standing and setting off. Then type `Strand.Gait 0` and `Strand.Gait 1` in the console to compare. Look for boots that slide and shields that cut into bodies.
5. Mount with E, ride, strike, get down and fight again. The new attacks are off in the saddle and should be back on foot.
6. Let yourself be hit without guarding, a few times. A hard hit should hurt an arm, a leg or the body for some seconds. Hold B to bind it. Look at the first-person hands above all: nobody has seen those poses yet.
7. Ride at spearmen until your horse is killed, and watch a charge from the side. Horses should go down each in their own way, without legs through bodies or long slides.
8. Leave for the menu and start another battle, once from the saddle. It should not crash, and all scenery should be whole.

**On a dragon,** in the same window: press 4 for a new battle as Gaemon Waters.

1. Fly level, turn hard, climb, soar. Wingbeats should differ, and the view from the saddle should be steady.
2. Hold fire over the camp. It should come in breaths. The neck draws back before each one, and the jaw goes with it.
3. Tents and thatch under the fire should catch when the fire arrives. Later they should sink where they stand, with nothing thrown up.
4. Land among wagons. Those under the dragon should break.
5. Walk, stand for half a minute, and take off.

**The siege,** `Play-Melee.cmd` (Jeyne at the walls), which is also what a plain start opens: play a minute on foot. Ladders, engines and the horse should still take over from the new combat. Watch the mounted men in the centre: a dead horse should stay, with exactly one dead rider by it. The dragons do not land here, so the field is the place for that.

**Weather,** in either window: type `Strand.Weather 1` (fair), `2` (rain) and `3` (storm) in the console, then `0` to go back to the battle's own. Smoke, grass and flags should lean the same way. In rain the sun dims, puddles spread and fire spreads more slowly, but dragonfire is as hot as ever. Without the console, about half of all battles see rain, and none in the first 200 seconds. So if the first test should be plain, set `1`.

**Frame time.** The effects and the damage both come out of the 0.3 ms that `TEAM.md` gives Effects, and dragon bodies have 0.2 ms. On the cloud machine this was written on, with both dragons breathing over 400 damageable things in the full battle, the fire and other effects took about 0.16 ms a frame, the damage 0.06 ms and the dragons 0.12 ms. Soldier movement took 0.40 ms in its own test. So effects and damage together should fit, at about 0.22 ms. Horses that fall are the new thing to measure: about 1.4 to 1.9 ms while 24 fall at once close by, and almost nothing once they lie still. The rules of the weather take about 0.01 ms, but the 6000 drawn raindrops have never been measured: compare `Strand.Weather 3` with `1`. If a charge stutters, lower `Most` in `FHorseFalls`. The graphics cost of the finer fire is not known at all.

## If one part is wrong

| Part | How to turn it off |
|---|---|
| Soldier movement | `Strand.Gait 0`. The footwork fix stays |
| Close combat | Take out the line in `Begin` that makes `Duel`. The old fighting comes back |
| Injuries | Take out the line in `Begin` that makes `Injury` |
| Falling horses | Set `Most` in `FHorseFalls` (`Core/StrandHorseFall.h`) to 0. They then play the old clips |
| Fairer battles | `git apply -R unreal/Strand/BALANCE.patch` |
| Wind and rain | `Strand.Weather 1` for fair weather, `Strand.Rain 0` to draw no drops. It cannot be turned off entirely without its lines |
| Faster rules | `git apply -R unreal/Strand/SPEED.patch` |
| Damage | Take out the line `Ruins.Open`. Nothing is then found to damage |
| Dragon movement | Set all eight numbers in `FBeastManner` (`Core/StrandBeastLife.h`) to 0 |
| Finer fire textures | Set Maximum Texture Size to 2048 on `T_Fx_Burst`, `T_Fx_Flame` and `T_Fx_Smoke` |

The dragonfire itself has no switch.

## Where the parts meet, and what is still open

- **Men burn before the fire arrives.** The rules still burn at `FDragon::Hit` at once, while tents and houses now wait for the visible fire. Side by side this may be easier to notice than before. Pull request 2 says what to change in `StrandHeroes`.
- **L1** makes an overhead or a kick, and still zooms in first person.
- **The controls page** in `StrandScreens.cpp` does not list the new attacks or the button that binds a wound (B, or right on the direction pad). `DUEL.md` and `INJURY.md` have them.
- **Bodies from a pack** (`Troupe.Star`) choose the player's attack from `F.Combo`, which knows only three. With such a body a thrust or a kick plays the first attack.
- **A sharp breath** is missing for a hit to the body. A quiet shout stands in for it.
- **Soldiers walk through a fallen horse.** That needs a rule in `StrandSim`.
- **Rain falls through roofs**, and soldiers do not see less in rain or smoke.
- **The README** still describes the old three-hit chain under "Countering a strike".

## What was checked, and how

- All 41 shorter engine-free tests (56 runs) pass with all three patches applied. To repeat them: `python unreal/Strand/Tests/run_tests.py`. GitHub runs them on every push, and the whole battles of `sim_test` on the pull request.
- `Tests/combined_test.cpp` is new. It runs the duel, wounds, weather, saddle, dragon bodies, fire and damage in one loop, in the order of `Tick`: a pass over tents at 30, 60 and 120 frames a second, a landing among wagons, mounting and getting down with and without a wound, a new battle begun from the saddle, 30 seconds in the press, and the siege. The pass and the press also run in a storm. It also ran clean under the address and undefined-behaviour sanitizers.
- `Tests/chaos_test.cpp` plays battles in which everybody acts at random, and `Tests/check_names.py` finds names in `Core` that Unreal's compiler would refuse. Both pass with the patches applied. GitHub runs them on pull requests.
- The patched files were put through clang with stand-ins for Unreal's headers. The patch adds no error to those the stand-ins cause by themselves. That catches wrong names and arguments, not what Unreal's own headers would refuse.
- The patch applies, and comes out again, in a copy with Windows line endings.
- **Not checked:** the Unreal build, shaders, looks, sound, shadows and real frame time.
