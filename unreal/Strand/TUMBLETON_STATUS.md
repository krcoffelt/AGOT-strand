# First Tumbleton · environment status

## 24 December 2026 - Next build checklist

**Planned work from the playtest.** Older models appeared during play. Start by confirming which build each contributor ran. The issues below still need verification on the shared build.

### Establish a shared build

- [ ] Compare revisions, local changes, baked assets and launchers. Preserve both contributors' work and flag competing versions for review before merging.
- [ ] Record the agreed revision, asset sources, build steps and starting scene. Have both contributors launch the same scenario and compare the models.
- [ ] Reproduce each report. Record the launcher, role, camera, input device and trigger, including anything that only happens in one build.

### 1. Controls, visibility and collisions

- [ ] Reproduce the PS5 controller losing input until the mouse moves. Check focus, menus, pause and device switching. Trace unexpected interruptions to the game, editor, saves or background activity.
- [ ] Verify the documented Circle binding on a grounded dragon and show the active takeoff control in the game.
- [ ] Check camera angles where the player disappears. Keep the rider's gear attached and clear of the dragon, and prevent wings from crossing, vanishing or folding incorrectly in flight.
- [ ] Investigate dragons getting trapped inside buildings and fallen soldiers popping upward when the player runs past.
- [ ] Fix the archer's arm passing through the chest at the start of a draw. Align the bow, arrow path, reticle and impact in first and third person.

### 2. Dragon flight and combat

- [ ] Ease into fire breath and tune its shape, intensity and duration. Check how flames spread and smoke dissipates on the ground from both ground and flight views.
- [ ] Check that AI dragons aim at enemies and structures. Keep deliberate attacks on terrain available to the player.
- [ ] Give wingbeats a sense of air resistance. Check the rig and animation blends in flight and on land before changing leg proportions.
- [ ] Aim bites toward the player's target. Test biting down at nearby soldiers and timing a pass at another dragon's neck. Match hits and misses to visible contact.

### 3. Battle start and soldier behavior

- [ ] Check the wait for input on each launcher. Once play begins, have attackers advance on the castle automatically and make the start clear to the player.
- [ ] Break up square formations and thin out crowded areas. Place soldiers by role and terrain, including defenders on walls and towers. Reuse existing equipment variants, including soldiers without shields.
- [ ] Test enemy reactions up close, within sight and outside awareness. Have allies make room for a player moving through the ranks on foot.
- [ ] Vary running strides, smooth limb transitions and center ladders over their carriers' hands.

### 4. Scenery and movement

- [ ] Soften distant scenery with fog, vary grass and city surfaces, and review ridge tree density and shadows in the latest captures.
- [ ] Preserve first-person movement and archer zoom. If testing sprint blur, keep it subtle and let players reduce or disable it.

#### Performance ideas to test in the active battle area

**Goal.** Keep the fight sharp and frame times steady on foot and in flight. Compare these options before choosing a battle boundary or changing how the battle progresses.

- [ ] **Compare a circle and a square around the active fight.** Use the highest detail near the player and current objective. Step down model detail, foliage, shadows and effects toward the perimeter. Skip distant scenery that cannot be seen. Check that targets stay readable from the air and through archer zoom.
- [ ] **Test a soft flight boundary.** Warn the rider as the dragon nears the edge. If it keeps flying outward, guide it into a gradual banking turn back toward the battle. Leave room to turn at full speed and return steering to the rider as soon as the dragon heads back.
- [ ] **Blend the distant landscape.** Try light distance blur, fog, cloud cover or slightly darker terrain to soften changes in detail. Measure the cost of each effect separately and keep enemies and landmarks visible.
- [ ] **Try rendering by battle stage.** Start with preparation at the encampment, then shift detail to the approach and siege. Once inside the castle, skip exterior areas hidden by walls. Keep views through gates and windows and from the battlements. Load the next area before the player reaches it, and test turning back or taking flight.
- [ ] **Compare with the current build.** Repeat the same route and battle seed for each option. Record CPU and GPU frame times and the slowest 1% of frames. Compare matching views for lost detail, sudden scenery changes and stutters, especially on fast flyovers and at the castle gate.

### 5. Optional ideas to evaluate after fixes

- [ ] Improve first-person arrow visibility without enlarging hitboxes. Try gradual sway after a prolonged full draw and check accessibility.
- [ ] Explore stronger arrows for consecutive accurate shots or headshots, plus flame arrows. Define the trigger, feedback and limits for each.
- [ ] Assess claw grabs against soldiers and claw attacks against dragons. Check controls, animation, collision, release and balance.

### Next playtest

- [ ] Switch between PS5 and keyboard/mouse during menus, pause, role changes, movement, aiming, flight and attacks. Verify control returns without a mouse click.
- [ ] Replay the castle advance, crowd reactions, building collisions, dragon combat and archery in both camera views. Measure frame rate with large armies, foliage and fire on screen.
- [ ] Record confirmed causes, changes, test results and open decisions. Add repeatable tests where practical and flag anything still needing an in-game check.

## Infantry at Stone Bridge

[Start as Alys](Play-Melee.cmd) or [watch the four first-person exchanges](../../outputs/Tumbleton/Dragons/Steel-and-impact.mp4). The launcher opens a 1920 by 1080 window and uses seed 948 to start within reach of the shield line. It requests a 3 GiB texture streaming pool. The battle waits for input. Press **Enter** to begin or hold **C** to inspect faces and gear. Use **WASD** to move, left mouse to strike, right mouse to guard and **Space** to dodge. The silent recording uses scripted input at 1600 by 900 and a fixed 30 Hz timestep. Alys, Ellyn, Pate and Wat each enter a fresh 21,000-soldier battle at 95 seconds. This recording predates the final adjustment to attack selection. The live build also excludes swings interrupted before their first visible frame when choosing the next attack.

Up to 36 nearby soldiers have independently animated faces, hair and beards. The 18 heads have sculpted eyelids and lips, new stubble and cheek hair. Each can pair with different armor. The close models have quilted helmet liners, cheek straps, fitted gorgets and overlapping shoulder plates. The eyes track an opponent, and the brows, lips and jaw react to effort, pain and breathing. The three closest piers have new stone courses and weathering. Blade and shield impacts use the corrected poses to place sparks and wood fragments.

Fighters choose among six standing attacks, including a feint, a rising cut and a reverse cut. Spearmen use a low scoop and an overarm thrust. Range, the opponent�s guard and lateral movement influence the choice. Consecutive standing attacks use different moves. The 150-second movement test at 30 Hz saw 3,048 standing attacks with no consecutive repeats per soldier. All six moves appeared, with 370 to 676 uses each. A shield catch slows the weapon longer than a clean hit. Heavy hits can trigger a longer stagger in four directions.

Soldiers now adjust their stance as their opponents turn and start to swing. A blocked soldier steps to the side, and a spearman lifts his point behind a comrade. The player can no longer cut through a whole file in one swing. A thrust hits at most one opponent. A sword can catch a second exposed opponent at reduced strength. The movement test includes allied screening and attacks across multiple ranks.

The 12-spearman test measured 11,880 directed weapon and neighbor pairs over 90 frames. It detected 378 upper-arm intersections and 552 shield intersections before correction, with zero remaining in those samples. The contact test found 2,081 weapon intersections with shields before correction and zero after correction in 12,420 sampled frames. The overarm thrust test caught a shaft passing through a shield at 1.55 m plus the spear range allowance. Near-normal thrusts now deflect at the point where the shaft crosses the shield plane. These include 2,484 first-person samples. The sample set covers swords and spears across several angles, distances and offsets. It cannot rule out all clipping in a crowd. The solver limits how far a hand can move. Loose hair can still touch armor and falling bodies can overlap equipment. Damage uses reach and attack timing.

Run `tools/battle/verify_soldiers.py` and `tools/battle/verify_close.py` from the repository root after a bake. Build `Tests/contact_test.cpp` with assertions enabled and pass the path to `Content/StrandData/` including its trailing slash. Build `Tests/reaction_test.cpp` with the three core sources listed in the file for the 24 to 144 Hz face and hair checks.

## 23 December 2026 - first-person bridge start

[Launch the interactive playtest](Play-Melee.cmd) or [watch the 20-second capture](../../outputs/Tumbleton/Dragons/In-battle.mp4). The silent recording uses scripted inputs at 30 frames per second with the gameplay HUD visible. It includes both riders, a swordswoman, a spearman and an archer. Each role starts a separate 21,000-soldier simulation after 95 seconds of combat. See [the controls](README.md#start-in-the-fighting) for switching roles.

The new attachment rings sit farther out on reinforced straps. The reins deflect around the animated neck and spines. The collision test sampled every baked pose on both mounts with a moving load, mounted and unmounted. All 61,152 segment checks cleared the 34 mm margin. Peak whole-chain extension was 1.09%. Intermediate blends and arbitrary maneuvers can differ from these samples.

The finger baker fits glove pads to the weapon wraps, shield handles, bowstring and leather loops. The game blends the fitted poses independently per hand. Arbitrary objects would need new grip data. The validation covered 48 infantry clips and both rider grips.

## Earlier first-person playtest

The main Unreal editor target and the separate capture build compiled. The market town is standing at the start of the battle. The [16-second playtest clip](../../outputs/Tumbleton/Dragons/Tumbleton-closeups.mp4) uses scripted inputs and a final orbit around Ashwing. It is silent, with the HUD hidden. The stills below use 2560 × 1440 at full rendering resolution. Normal play uses dynamic resolution.

| Playtest | What to inspect |
| --- | --- |
| [Alys holding her sword](../../outputs/Tumbleton/Dragons/Sword.png) and [shield raised](../../outputs/Tumbleton/Dragons/Shield.png) | Blade inlay and bevels, plank seams, brass studs, leather straps, fingers and wrist plates |
| [Jeyne in the field](../../outputs/Tumbleton/Dragons/Meadow.png) | Backlit steel, the shaded shield interior and meadow |
| [Gaemon on Ashwing](../../outputs/Tumbleton/Dragons/Ashwing-saddle.png) | Scale relief, collar and reins above the bridge |
| [Aethan on Cindermaw](../../outputs/Tumbleton/Dragons/Cindermaw-saddle.png) and [breathing fire](../../outputs/Tumbleton/Dragons/Cindermaw-fire.png) | Horns, warm scales, fire and the armies below |

The swordsmen use dedicated first-person assets with 34,112 triangles for the arms and 35,272 for the weapons per character. The army keeps its existing four detail levels. Both dragons use the supplied rig with three levels of geometry. The texture and mesh checks covered UV ranges, indices, bone weights, animation loops and the saddle joint. See [the rebuild instructions](README.md#first-person-detail).

The capture session does not establish sustained frame rates in a full battle. Individual foot placement, canopy collisions and final art approval remain open.

## Earlier environment checkpoint

**Paused on 21 December 2026 at 9:15 PM local time.** The market town is standing, the armies are in the field and the sack has yet to begin. The last edit added distant conifers to the valley. The isolated Unreal build started successfully. Capture stopped at the user's request after two frames. Visual approval, performance testing and a rebuild of the main project are still open.

## What to look at

| View | What it shows | Version |
| --- | --- | --- |
| [Town](../../outputs/Tumbleton/Detail/Town-checkpoint.png) and [gate](../../outputs/Tumbleton/Detail/Gate-checkpoint.png) | Hilltop keep, gate arch, masonry, roof slates, river and distant tree line | Latest capture, awaiting review |
| [Grove before](../../outputs/Tumbleton/Detail/Grove-before.png) and [grove after](../../outputs/Tumbleton/Detail/Grove.png) | Same camera looking down the path toward the army | Reviewed before the final ridge change |
| [Battlefield overview](../../outputs/Tumbleton/Detail/Battlefield-before-ridge.png) | Approach across Bell Mound, the broken crossing and town | Before the final ridge change |
| [Editable model kit](../../outputs/Tumbleton/Detail/Tumbleton.glb) | 24 individual models with embedded materials | Verified in Blender 5.3.1 |

The files directly under `outputs/Tumbleton/` are earlier studies. Use the **Detail** subfolder for this checkpoint. The screenshots are Unreal game renders from a temporary fixed-camera capture with the HUD hidden. The GLB is a lineup of reusable assets. The game assembles the landscape, town and armies at runtime.

## Changes in the scene

- The far bank now carries 130 timber houses in six variants, 16 stalls, a hilltop keep, a gatehouse, 48 wall sections and eight towers. Projecting stonework, arched openings, shutters, banners and moss at the foundations break up the façades.
- A worn path bends past the outcrop at Bell Mound. Bark, ferns, broadleaf shrubs, flowering ground cover, loose stones, leaf litter and damp soil provide detail at eye level. Fighting lanes retain lower vegetation.
- The latest startup log counted 19,735 pines and snags, 432,464 small plant instances, 1,792 major rock instances, 26,879 pebble clusters and 66,384 simplified distant conifers. These are placement counts across the map. Distance and view culling reduce the visible set.
- Directional light, skylight, shadows and exposure were adjusted together. The river uses animated ripples and per-pixel fog. The outer hills have geometry, atmospheric shading and a separate tree line.

## Scope and remaining gaps

The chosen moment is the [First Battle of Tumbleton](https://awoiaf.westeros.org/index.php/First_Tumbleton), with an intact [market town](https://awoiaf.westeros.org/index.php/Tumbleton). The layout is an original interpretation. The project still uses Gullmarch's armies, objectives, dialogue, damaged bridge, wrecks and tide. Town streets lie beyond the foot player's boundary. Buildings have no playable interiors or collision. There is no scripted sack.

The [official Fatekeeper gallery](https://fatekeeper.thqnordic.com/#media-h0) informed the path, foliage layers and depth of the stonework. Matching that level of finish remains an art goal. Repeated roof shapes, distant slopes, foliage silhouettes, close material transitions and performance still need review. No game artwork was imported from that reference. The [technical handoff](../../tools/field/HANDOFF.md) identifies the CC0 sources.

## Verification and next decision

| Check | Evidence at the pause |
| --- | --- |
| Isolated Unreal 5.9 editor build | Succeeded with the last ridge code. Material import logged zero errors and one reference-gathering fallback warning. |
| Final game capture | Launched and logged instance counts. Two images saved before the capture was stopped. No complete performance run. |
| Main Unreal project | The earlier town version built and imported successfully. The latest graphics changes are in source and baked assets. The main binaries and generated materials still need rebuilding. |
| Combat simulation | Seeds 1–8 passed with 21,000 soldiers on the earlier riverbank layout. The subsequent graphics pass has no fresh simulation result. |
| Model export | Blender opened 24 meshes with geometry and material slots. In-game shaders and placement are specific to Unreal. |

**Resume by reviewing the two latest captures.** Decide whether the ridge tree density and shadows work before adding more assets. Then check performance in the main project. No comparison slider was completed. No commit, push or project cleanup was performed at the pause.
