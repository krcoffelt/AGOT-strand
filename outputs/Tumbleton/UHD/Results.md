# Stone Bridge at 3840 × 2160

Launch [Play-4K.cmd](../../../unreal/Strand/Play-4K.cmd) after [building the editor target](../../../unreal/Strand/README.md). Press **Cross** or **Enter** to join on Ashwing. Press **Options** or **Esc** for settings. D-pad right opens the fighter picker at the crossing.

[Opening view](UI-Bridge.png) · [Fighter selection](UI-Menu.png) · [Settings](UI-Settings.png) · [Controller hints](UI-Fighters.png) · [Pause](UI-Pause.png) · [Chronicle](UI-Chronicle.png) · [Flight](Flight.png) · [Melee](Combat.png) · [Silent 4K wing study](../Dragons/Ashwing-UHD60.mp4)

## Real-time performance

Unreal 5.9 Development on Windows 11, Ryzen 7 9800X3D and Radeon RX 9070 XT. Seed 948, 21,000 deployed, third person, HUD enabled, audio disabled. Each run used a real-time offscreen viewport, an 8-second warmup and 40 seconds of measurement. The tests check the actual 3840 × 2160 screenshot dimensions. They do not measure display scanout, controller latency or a packaged shipping build.

| Rendering | View | Mean fps | Mean ms | 99th percentile ms | Worst ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Adaptive TSR, 60 cap | Flight | 60.0 | 16.67 | 16.69 | 16.89 |
| Adaptive TSR, 60 cap | Melee | 60.0 | 16.67 | 16.67 | 16.91 |
| Adaptive TSR, uncapped | Flight | 73.8 | 13.56 | 15.00 | 33.31 |
| Adaptive TSR, uncapped | Melee | 69.7 | 14.35 | 21.77 | 35.49 |
| Native TAA, uncapped | Flight | 74.6 | 13.40 | 15.15 | 35.62 |
| Native TAA, uncapped | Melee | 63.1 | 15.84 | 21.12 | 39.00 |

The adaptive profile varies internal resolution while keeping the HUD and output at 4K. With the 60 fps limit, internal width and height averaged 92.8% in flight and 67.0% in melee. Uncapped, they averaged 92.3% and 69.2%, respectively. At native 4K, 41.4% of melee frames exceeded the 16.67 ms budget. Adaptive rendering reduced this to 3.3%. The first native melee check averaged 43.1 fps over a shorter 12-second sample with the earlier rendering settings. Treat that as a starting point only.

The original limiter averaged 48.2 fps in flight and 48.3 fps in combat in these offscreen runs. Windows can reduce [timer precision for hidden windows](https://learn.microsoft.com/en-us/windows/win32/api/timeapi/nf-timeapi-timebeginperiod). The game now uses a [high-resolution waitable timer](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createwaitabletimerexw) for Windows frame limits from 30 to 240 fps. Pass `-StrandDefaultPacing` for Unreal’s original timing. Compare percentiles on capped runs. The raw “late” counter includes even tiny clock variations around 16.6667 ms.

[Default timing log](Capped.txt) · [Original limiter](OriginalLimiter.txt) · [Adaptive uncapped](Adaptive.txt) · [Native uncapped](Native.txt)

## What changed and how to check it

- **Flight.** Hold L2 and use the right stick to see the wings from the side. The shoulder and wrist start recovery before the tips fold inward. Thirty membrane joints flex between the spars. In both installed flight clips the tip reverses 11 samples after the elbow (183 ms at 60 Hz). Measured recovery reach is 80.1–80.2% of the extended reference pose. The shape and timing draw on research into [upstroke flexion](https://pmc.ncbi.nlm.nih.gov/articles/PMC3385481/) and [muscle activity in compliant wings](https://pubmed.ncbi.nlm.nih.gov/24855069/). The five-second video uses 300 fixed-step frames for motion review. The timing table uses separate real-time runs.
- **Combat and movement.** Face a strike, tap L2 just before impact and press R2 to counter. Sword combos, buffered dodges, flanking, arrow sweeps, planted feet and wrist corrections use the game's own simulation. The design draws on [defensive timing in melee games](https://chivalry2.com/2022/03/24/advanced-combat-twitch-stream-recap/), [foot contact constraints](https://graphics.cs.wisc.edu/Papers/2002/KSG02/) and [swept collision tests](https://box2d.org/documentation/md_collision.html). Close weapons can still clip in a crowd. Flight clearance checks canopy bounds and bridge geometry, with no per-branch collision.
- **Graphics.** The 4K profile balances virtual shadows, Lumen, cloud samples and crowd detail. See [Epic’s Lumen guide](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine?lang=en-US) and [temporal super resolution](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine). The settings menu also offers native TAA, fixed 75% TSR and a 15-second display rollback timer.
- **DualSense.** The Windows listener uses [Raw Input](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerrawinputdevices) with the [USB and Bluetooth report layouts](https://github.com/libsdl-org/SDL/blob/main/src/joystick/hidapi/SDL_hidapi_ps5.c). A regular windowed launch registered the listener. Synthetic reports covered joining, flying, firing, changing views, pausing, resuming, opening and canceling settings, switching roles, guarding and striking. No physical controller was connected. Pairing, stick feel and real-device latency remain untested.

## Reproduce

From the repository root with Unreal closed, run these separately in PowerShell.

```powershell
& ./unreal/Strand/Tests/MeasureRendering.ps1 -Capped
& ./unreal/Strand/Tests/MeasureRendering.ps1
& ./unreal/Strand/Tests/MeasureRendering.ps1 -Native
& ./unreal/Strand/Tests/CheckDualSense.ps1
node --test tools/battle/flight_motion.test.mjs
```

The C++17 checks in [Tests](../../../unreal/Strand/Tests) include packet decoding, guard timing, counterattacks, projectile interception, foot planting and close weapon contact. The C++ flight test exercises both mounts at seven simulation rates from 20 to 144 Hz across terrain passes, loaded turns, AI ground attacks and aerial duels. The test uses a conservative flight envelope. It cannot detect every intersection of the animated skin.
