# Wind and rain: hooking it in

One weather for the whole battle. The same wind now drives smoke, dust, embers, the town fire, burning scenery, grass, flags and arrows, and rain can come over during a battle. Everything is in new files. The lines that other files need are in `WEATHER.patch`.

**The Unreal side has never been compiled or seen in Unreal.** `StrandWeatherView` was only checked against stand-in headers, and the Python only for syntax.

| File | What it is |
|---|---|
| `Source/Strand/Core/StrandWeather.h`, `.cpp` | The rules, as plain C++17: wind, gusts, cloud, rain, wet ground, shelter in the town, dragons' wings |
| `Source/Strand/StrandWeatherView.h`, `.cpp` | The Unreal side: drops, light, fog, sound, and the numbers that the materials read |
| `Content/Python/strand_weather.py` | Makes `MPC_Weather` and the rain material `M_Rain` when the editor opens |
| `Art/Sound/rain.ogg`, `tools/sound/rain.py` | The sound of rain, and what makes it |
| `Tests/weather_test.cpp` | Runs the rules without Unreal. `weather map 0.5` prints the wind in the town |

## Set it up

1. If you use the combined build, apply `COMBINED.patch` first. On main, skip this step.
2. From the top of the repository: `git apply unreal/Strand/WEATHER.patch`. To undo it, add `-R`. It works with Windows line endings.
3. Build, then open the project in the editor once. This makes the rain material and makes the ground, grass and flags again, because they now read the shared wind.

The town fire and burning scenery follow the weather only with pull requests 2 and 3. Without them the patch still builds, and those two keep their own wind.

## What to look at

| Console | |
|---|---|
| `Strand.Weather 0` | Set by the battle's seed. About half of all battles see rain, none in the first 200 s |
| `Strand.Weather 1` | Fair and dry |
| `Strand.Weather 2` | Rain on wet ground |
| `Strand.Weather 3` | Storm |
| `Strand.Rain 0` to `1` | How many drops are drawn. It does not change the weather |

- Smoke from burning roofs leans with the wind, and further in a storm. Behind walls and in yards the air is calmer; along open streets it runs.
- Grass leans in gusts that cross the field. Flags beat faster.
- Rain: the sun dims, fog thickens, puddles spread, dust mostly stops, steps on sand sound like mud, and fire spreads more slowly. Dragonfire burns as hot as ever.
- On soaked ground a hard stop takes a little longer. Nobody slips.
- Long shots drift: 1.8 m to the side for a 3.3 s flight in a storm, always the same way as the wind.
- A dragon low overhead blows smoke and dust outward for a few seconds.

Please check the frame rate with `Strand.Weather 3` against `1`. The drops are 6000 instances of one card that the GPU moves; their cost has not been measured. If it is too much, lower `Drops` in `StrandWeatherView.h`.

## Measured without Unreal

- The rules cost about 0.007 ms a frame, and 0.12 s once when the level opens.
- The weather is the same at 20 and 144 frames a second, and the same for the same seed.
- Losses over the first four minutes, eight seeds at 40% of full size, did not differ beyond chance with no weather, fair weather and storm. A whole battle has not been compared.

## Not done

- Soldiers do not see less in rain or smoke, and their own footing does not change.
- Cloaks do not feel the wind, and flags do not turn to face it.
- Smoke already in the air keeps its course when the wind shifts. New smoke takes the new wind.
- Rain falls through roofs and arches, and does not wash away blood.
- The clouds that dragons fly through are unchanged.
