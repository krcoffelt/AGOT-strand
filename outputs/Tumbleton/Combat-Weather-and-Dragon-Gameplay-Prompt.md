# Strand | Combat, weather and dragon landings

Implement these systems in the existing Unreal project at `unreal/Strand`. Apply them across the game and use the [nine-phase First Tumbleton siege](First-Tumbleton-Implementation-Prompt.md) as the main playtest. Preserve its television continuity, original fighters and dragon designs, both camera views, squad orders, keyboard and mouse, and DualSense support. Keep the siege playable from muster to retreat. Inspect the current project first and preserve work already in progress.

**The player should be able to read a fight with the HUD switched off.** They can tell when an opponent commits, where a strike lands, how much room they have to swing and when to brace for a dragon overhead. Prioritize precise controls and readable contact over spectacle.

## 1. Give the player control of every swing

Use [Chivalry 2's combat design](https://chivalry2.com/faq/) as a reference for attack timing, momentum and initiative. Build on Strand's existing guards, parries, ripostes, dodges and stamina. Give players deliberate attack choices with original animations and tuning.

- **Slash** to sweep open ground. **Overhead** to reach past a shield edge or fight in a narrow lane. **Thrust** through a gap in the ranks. Offer alternate sides, tap for quick attacks and hold for heavier, more committed strikes. Give spears a short grip in close quarters.
- **Control timing through footwork and rotation.** Turning into a cut brings contact forward. Turning away delays it. Limit rotation during release so the body and feet support the strike. A missed heavy attack leaves an opening. Allow one deliberate feint or attack change during windup. After commitment, the fighter must follow through.
- **Defend with intent.** Face the incoming weapon to block. Blocking costs stamina. Answer a block quickly with a riposte, or match the incoming attack type from guard just before impact to counter and conserve stamina. A jab interrupts a slow windup. A kick breaks a held guard and leaves the kicker exposed against an opponent already swinging. A successful defense gives a brief chance to catch another visible frontal strike. Keep flanks vulnerable.
- **Make contact authoritative.** During the active swing, sweep the weapon's moving striking surface between poses. Resolve the first real obstruction in travel order. A sword hitting a doorpost stops or glances off. A shield only covers its physical area. A thrust stops at the first body. A committed cut can carry into a second exposed target with reduced energy. Keep allies, armor, walls and elevation relevant. Prevent duplicate hits on the same target in one swing.
- **Give opponents the same rules.** Show intent through hands, shoulders, hips and foot placement. AI reacts to visible motion with a human delay. Veterans can bait a parry or punish a miss. Nearby enemies coordinate around available space. Avoid attacks passing through the front rank, instant turns and repeated stun chains.

Map the three attacks directly to accessible inputs on both devices. Preserve existing guard, dodge, movement and camera controls. Provide remapping and an optional practice yard with a sparring partner, a shield bearer and a narrow doorway. Keep instruction prompts out of normal combat.

## 2. Show the impact on the weapon, body and surroundings

Drive damage, reaction, sound and effects from the same contact position, direction, speed and material. Steel on plate rings and glances. A blade bites into a wooden shield and pulls free. A hard parry checks both arms. A penetrating wound produces directional blood splatter that follows the strike and falls with gravity.

Let blood accumulate on blades, gloves, shields, clothing, nearby masonry and the correct floor beneath the fight. A cut on a parapet must not stain the street through solid stone. Keep fresh blood wet, let it darken and allow rain to thin exposed stains. Blocked hits produce the correct material response without blood. Keep the camera clear by default. Offer full, reduced and off settings for blood.

Use brief weapon resistance, reactive poses, breath and distinct impact sounds. Keep the camera stable enough to read the next attack. Expose independent sliders for camera shake and head motion.

## 3. Make injuries noticeable and easy to manage

Retain health and stamina internally. Add **one temporary injury at a time**, triggered by a substantial unblocked hit. Start with these three effects and tune them through playtests.

| Hit area | What the player notices | Brief effect |
|---|---|---|
| Arm or shoulder | A loose grip, then a deliberate regrip | Slightly slower heavy recovery or bow draw |
| Leg | A shortened step and uneven footfalls | Reduced sprint speed, with walking and climbing preserved |
| Torso | A sharp exhale and guarded posture | Slower stamina recovery until breathing settles |

Keep penalties modest. Preserve input response and basic attack timing. Allow recovery after a short lull or one uninterrupted hold to bind a wound in cover. A new injury can replace the old one. Keep blood and damaged clothing visible after function returns. Avoid inventory management, wound menus, random incapacitation and penalties that trap the player in a losing fight.

## 4. Make mass and momentum matter

Use speed, direction, footing, formation density and bracing to transfer pressure through nearby soldiers. A running fighter can stagger someone off balance. A planted shield line can absorb a push. A file backing into a locked gate compresses, slows and spills toward open space. Horses hesitate before a packed spear front and need room to turn.

Let players brace behind a raised shield, turn sideways to squeeze through a gap, shove for space or order a squad to hold back. In a crush, a broad cut can catch on a friendly shield while a short thrust stays viable. Signal rising pressure through shoulders touching, shields scraping and shortened strides. Keep looking, guarding and backing out responsive. Cap impulses, let AI yield and clear jams, and prevent ordinary crowd contact from launching bodies or repeatedly knocking the player down.

## 5. Give the battlefield one weather system

Begin the story battle in clear or overcast daylight. Evolve wind, gusts, cloud cover, rain and ground wetness gradually. Let battle smoke and ash account for most of the darkening during the inferno. Make rain possible rather than inevitable. Support repeatable weather seeds and a dry and wet test start.

Use one shared wind direction and strength for banners, grass, cloaks, dust, smoke, embers and fire spread. Walls provide shelter. Streets channel gusts. A wind shift can expose archers on a wall while smoke obscures a market escape route. AI sight and targeting must respect the same visibility as the player. Give long shots a small, predictable crosswind effect. Wet ground reduces dust, changes footfalls and lengthens a hard stop. Avoid random slips. Rain slows ordinary spread while dragonfire remains dangerous.

## 6. Give dragons weight before, during and after landing

Support low passes, voluntary landings, grounded movement and takeoff for playable and AI dragons. Check approach, wing clearance, body footprint, slope and exit space. Let the rider abort a bad approach. Keep the defending dragon grounded during the television siege as specified in the main prompt.

1. **Approach.** A moving shadow crosses the formation. Horses shy, soldiers look up and banners start to snap. Synchronize short local gusts with the actual downstrokes. Strength falls with height and distance. A gliding dragon creates a different wake from one braking hard.
2. **Flare.** Wings cup the air. Grass flattens, smoke parts and loose debris skitters outward before the feet touch. Let this briefly reveal a hidden route or blow embers toward a vulnerable awning. Stone walls shield people behind them.
3. **Touchdown.** Feet reach for the surface, limbs compress under load, claws settle and the body absorbs forward momentum. Drive the impact from actual foot placement, vertical speed and mass. Dry earth throws a rolling dust cloud, wet ground throws mud, shallow water sprays and stone scatters grit. A hard landing forces nearby soldiers to brace or stumble. A gentle landing leaves them standing.
4. **Grounded.** Give the body, legs, wings and tail credible collision. Soldiers route around the animal. The rider can turn, walk, threaten, breathe fire and choose a takeoff lane. Dust settles, banners return to the prevailing wind and footprints remain where the surface permits.
5. **Takeoff.** Show a crouch, push from the legs and distinct bursts of wind as the wings drive downward. Scatter straw and ash, bend vegetation and disturb nearby formations. Restore ordinary weather smoothly after departure.

The dragon's wake modifies local airflow temporarily. It must never change the weather for the entire map. Preserve grounded controls and visibility around the rider. Let a player on foot hear and see enough warning to brace or move behind cover.

## 7. Keep combat readable without HUD clutter

Default to a clean view during play. Hide enemy bars, floating damage, hit markers, attack arrows, combo labels, kill feeds, screen blood overlays and permanent stamina gauges. Read exhaustion through breath, grip and guard posture. Signal orders through banners, horns and squad voices. Keep subtitles, accessibility cues, an optional aiming aid and an on-demand objective check independently available. Keep menus and settings accessible.

## Build and verify

Start with `Core/StrandHeroes.cpp`, `Core/StrandSim.cpp`, `Core/StrandContact.h`, `StrandCloseCombat.h`, `Core/StrandFx.cpp`, `StrandEffects.cpp`, `StrandBattle.cpp` and the input, sound and settings systems. Replace the player's single attack-arc check at 48% progress with continuous near-field contact. Reuse the existing hit reactions, blood pools, dust effects and flight rig. Share weather data with the current smoke and foliage systems.

Keep fine weapon sweeps, crowd contacts and surface effects concentrated near the player. Use cheaper formation and airflow calculations farther away. Preserve outcomes across distance changes. Pool particles and decals, prioritize nearby impacts and test at the existing 21,000-soldier scale.

Demonstrate these five playable situations before calling the work complete.

1. **Doorway duel.** A slash hits the frame. A thrust clears it. A feint draws a premature block. A counter restores initiative. Repeat at 30, 60 and 120 fps in both camera views.
2. **Gate crush.** A retreating formation meets incoming troops. Bracing, turning sideways and redirecting a file produce different outcomes. The player retains control and AI clears the jam.
3. **Wounded escape.** An injured player recognizes the effect without a meter, reaches cover, binds the wound and rejoins the fight. A shield block leaves no wound or blood.
4. **Dragon landing.** Repeat the same approach on dry earth, wet ground and stone. Compare a nearby braced soldier, an exposed runner and a soldier behind a wall. Show the approach, touchdown, settling and takeoff from the ground and saddle.
5. **Wind shift in the burning market.** Smoke, banners, embers, AI sight and escape routes respond together. A low pass briefly clears the street before prevailing wind fills it again.

Deliver the working build, control bindings, test results, short gameplay captures and measured frame-time cost against the same baseline. Report any missing assets, hardware or unverified behaviors. Preserve the nine-phase scenario and verify the player can still complete it.
