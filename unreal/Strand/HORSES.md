# Falling horses

Today a dying horse plays one of two clips, `Death` or `Fall`, so every one goes down the same way. With `Core/StrandHorseFall.h` it becomes a body of 22 parts that falls from the pose it had: onto its knees, onto its haunches or sideways, away from the blow, with the speed it was carrying. It meets the ground, its rider and other fallen horses, breathes its last, and lies still. No two falls are alike, and the same horse always falls the same way.

The new files change nothing by themselves. **None of this has been built or run in Unreal yet.**

## Set up

From the repository root:

    git apply unreal/Strand/HORSES.patch

To take it out again: `git apply -R unreal/Strand/HORSES.patch`. It fits `main` at `ddedc5d`, and the combined branch (pull request 8, at `82294ed`) after `COMBINED.patch`, with or without `SPEED.patch`. Generate the project files again, because there is a new header, and build.

| File | What the patch adds |
|---|---|
| `StrandCavalry.h/.cpp` | `Falls`, called once a frame for each horse after `Pose`. Thrown men come down on fallen horses. The thud and the dust come when the body lands. The siege part below |
| `Core/StrandHorse.h/.cpp`, `Core/StrandSaddle.cpp` | The horse remembers which way the last blow went. No rule changes |
| `StrandBattle.cpp` | Two conditions: a dead siege rider is drawn by the cavalry, not by the crowd |

## The siege

`main` drops a siege horse from view in the frame its rider dies, and the dead man continues on foot. With the patch the horse goes down with him and stays for as long as the siege keeps the dead. The same goes for your own mount when you die in the saddle. This is only what is drawn: siege rules, deaths and collision are as before.

## What to look at

1. `Play-Field.cmd`: watch a charge meet spearmen, from the side and from close by. Look for legs through bodies, hooves in the ground, and horses that slide too far.
2. Ride with E and let your horse be killed at a gallop, in third and first person.
3. `Play-Melee.cmd`: watch the mounted men in the centre take losses. A dead horse should stay, and exactly one dead rider should lie by it.
4. A killed horse beyond 95 m still plays its clip. If you ride up to it, it stays as the clip left it.

## Settings, in `FHorseFalls`

- `Watched` (95 m): beyond it, the clip.
- `Fine` (45 m): within it, 240 steps a second, otherwise 160.
- `Most` (24): bodies moving at once. Any above that play the clip. Those that lie still do not count.

## What was checked

- `Tests/horse_fall_test.cpp`: 128 falls from eight situations, on the flat and on a slope. All end on a side, still within 10 s, at most 5 cm into the ground. 1 of 128 rolls over its back on the way.
- Cost on the cloud machine: 0.07 to 0.09 ms a frame to watch 40 live horses, about 1.4 to 1.9 ms while 24 fall at once within 45 m, and 0.002 ms once they lie still. The middle figure is the one to measure: a whole charge falling in the same second is rare, but if it shows, lower `Most` or `Fine`.
- All tests of the combined branch pass with this patch, `COMBINED.patch` and the new files in place: 52 runs, 0 failed.
- `StrandCavalry.cpp` was read by clang against stand-ins for Unreal's headers. The patch adds no errors or warnings. `StrandBattle.cpp` was not checked that way.
- `tools/horse/fall_film.cpp` films old and new side by side without Unreal.

## Limits

- Horses do not push living soldiers, and soldiers walk through a fallen horse. That needs a rule in `StrandSim`.
- A gallop ends 10 to 16 m further on, and the exact spot shifts by up to 3 m with the frame rate. No rule depends on that spot: a dead horse is out of the fight.
- Straps and stirrups follow the horse's own bones, as before.
