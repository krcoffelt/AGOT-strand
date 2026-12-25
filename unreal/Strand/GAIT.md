# Soldiers who move like men: hooking it in

Each soldier near the camera now stands and walks in a way of his own, and no two of his steps are quite alike. The movement is in new files. No existing file was changed; the lines that switch it on are in `GAIT.patch`.

| File | What it is |
|---|---|
| `Source/Strand/Core/StrandGait.h` | The movement, as plain C++17. It is laid over the pose after `FCarriage` |
| `Tests/gait_test.cpp` | Checks it on the real clips without Unreal, and can write the poses to a file |
| `tools/battle/gait_film.cpp` | Draws those poses with the game's own soldiers, before above and after below |
| `GAIT.patch` | The hookup, for `StrandBattle.cpp`, `StrandCloseCombat.h` and `Core/StrandFootwork.h` |

**The patch has never been compiled against Unreal.** The movement and the footwork change were compiled and tested with g++; the other two files need the engine.

## Switch it on

From the repository root:

    git apply unreal/Strand/GAIT.patch

Then build as usual. `Strand.Gait 0` in the console shows the plain clips, `1` the new movement, and values up to 1.5 exaggerate it, so the two can be compared on the spot.

## What the patch does

- **`StrandCloseCombat.h`** calls `FGait` for the 36 nearest men, and gives the 200 men of the middle distance both `FCarriage` and `FGait`. Until now those 200 played the plain clips. Their own movement fades out over the last 6 m, so nobody shifts when the crowd's mesh takes over.
- **`StrandBattle.cpp`** adds `Strand.Gait` and passes the time and that fade along.
- **`Core/StrandFootwork.h`** fixes a shuffle. A boot was held as soon as it was near the ground, while it was still swinging forward. It then ran out of reach and hopped up to 16 cm in the middle of a step. In the test 17 of 60 men did this within 1.4 seconds of steady walking; now none do. This part stands on its own and can be taken without the rest.

## What to look at in the game

- A company at rest and the same company setting off, from about 5 m and from 15 m.
- Shields and swords against a man's own body: some carry the shield low or the sword on a long arm. The offsets are `Hang`, `Slung` and `Tuck` in `MannerOf`.
- The frame time. `FGait` took 0.40 ms for 236 men on one core of a cloud machine, and has not been measured in the game.

## What it does not do

- The far crowd, beyond about 20 m, still plays plain clips on the graphics card. Giving it more variety needs new clips in the crowd's bank or a change to its shader.
- In combat it is held back on purpose. In guard the hands stay within 9 cm of the clip and during a blow within 2 cm, because blows are timed on the clip.
- The player's own soldier is unchanged.

## Test it

    cd unreal/Strand/Tests
    c++ -std=c++17 -O2 -I../Source/Strand/Core gait_test.cpp ../Source/Strand/Core/*.cpp -o gait_test
    ./gait_test ../Content/StrandData/ poses.bin
