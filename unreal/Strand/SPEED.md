# Faster big battles

The open-field battle of 21,000 men (`-StrandField`, `-StrandDemo`, `-StrandMelee`) spent up to 17 ms a step on its rules once the armies reached the town. The frame has 16.6 ms for everything. With both parts below it spends about half that, and every battle plays out exactly as before.

| Part | Where | State |
|---|---|---|
| Finding the way through the streets, and cover checks in the siege | `Core/StrandTown.*`, `Core/StrandSiege.cpp` | changed here |
| Finding who stands near whom | `Core/StrandSim.*`, which `TEAM.md` reserves for the battle thread | **`SPEED.patch`, for you to apply** |

**Not compiled or timed in Unreal.** Compiled with g++ and timed on one core of a cloud machine, so read the numbers as ratios.

## Switch on the second part

From the repository root:

    git apply unreal/Strand/SPEED.patch

It touches only `StrandSim.h` and `StrandSim.cpp`. No other open pull request changes those two files.

## What it saves

Seed 1, average milliseconds for one step of the rules, over three seconds of battle:

| Moment | Before | This branch | With the patch |
|---|---|---|---|
| 150 s, the lines meet at the bridge | 6.1 | 5.9 | 4.1 |
| 420 s, the attackers reach the walls | 15.2 | 12.3 | 7.3 |
| 700 s, the attack on the walls | 13.3 | 12.2 | 7.5 |
| 970 s, the fight for the castle | 17.0 | 14.1 | 8.7 |

**The siege is a different story.** It is what starts without any of those switches, and its rules took about 0.4 ms a step over the first minute, because only about a thousand men think at a time. These changes make no difference there that I could measure. If the siege is slow on your machine, the rules are not the reason; look at drawing.

## What was slow

1. **Looking for enemies among friends.** Every man searched all the cells around him, though most have only friends near. The patch notes which armies stand in each cell and skips the rest.
2. **Hopping through memory.** The men of a cell were a linked list. The patch packs them side by side, and leaves out neighbouring cells that are beyond reach.
3. **Clearing 614,400 cells every step** to use a few thousand. The patch clears only those that were used.
4. **Maps of the streets.** Each took 1.4 ms and in town up to two are made every step. They now take 0.3 ms.
5. **Numbers too small to be worth adding.** The stride of a man at rest shrank for ever towards zero, and processors are very slow with such numbers. The patch sets it to zero.

## How I know nothing changed

`Tests/speed_test.cpp` prints a fingerprint of the battle: every event, and each second every man's place, heading, health, step, act and target. Run it before and after; the fingerprints must be equal. Compare on one machine and compiler only.

    cd unreal/Strand/Tests
    c++ -std=c++17 -O2 -I../Source/Strand/Core speed_test.cpp ../Source/Strand/Core/*.cpp -o speed_test
    ./speed_test

Three whole battles of 22 minutes, seeds 1, 2 and 3, came out identical before and after both parts.

The rest of `Tests` gives the same results as before, including `siege_test` in its eight variants.

## Please check in Unreal

1. `-StrandDemo=0` before and after the patch. The log line `StrandDemo: average ms` gives `battle rules` and `armies` apart. `battle rules` should fall. Let it run past seven minutes, or the slowest part never comes.
2. Look at `armies` in the same line. That is `DrawArmies`, which I could not time.

## Together with the other new features

I also put these changes and the patch on the combined build (pull request 8) and timed its other parts: 30 seconds at Stone Bridge, 21,000 men, both dragons breathing. Milliseconds a frame, on the same cloud machine:

| Part | Cost | Allowed in `TEAM.md` |
|---|---|---|
| Fire and other effects | 0.33, or 0.16 with the fix below | 0.3, shared with damage |
| Damage | 0.05 | |
| Dragons | 0.13 | 0.2 |
| Soldier movement, 236 men, in its own test | 0.40 | part of the 6.0 for rules, crowd and close-up people |

Half of the effects' cost was not the fire but `FFx::Feet`, which worked on all 21,000 men to find the few whose feet throw up mud. The fix is a small change to `StrandFx.*` that leaves every card and light the same. That file belongs to pull request 2, so the fix goes there and is not in this branch.

No single frame stood out except the first, where effects take 6 ms once to set themselves up. What the graphics card needs for the new fire is still unknown.

## What is left

- **Up to 9 ms remains** when thousands press against the walls, against the 6 ms `TEAM.md` allows for rules, crowd and close-up people together. Your machine is probably faster than the one I used. Nearly all of it is men making room for each other.
- **Routes are made for each man's own place in the ranks**, more places than the 64 maps kept, so in town maps are thrown away and made again nearly every step. One route for a company would end that, but men would walk differently, so I left it.
- **`DrawArmies` looks up every animation clip by name, in every frame**, to fill `Sets`. The answers never change after loading, so they could be kept. A small saving, I expect; not measured.
- All three whole battles I ran, with no player and no dragons, ended at nightfall with the Greens still holding the castle. That was so before these changes. `TEAM.md` wants each side able to win, so it may be worth a look.
