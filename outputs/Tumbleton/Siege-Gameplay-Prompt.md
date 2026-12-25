# First Tumbleton | Gameplay prompt

## Prompt for the next build

Rework the Unreal battle in `unreal/Strand` around the storming of a fortified market town. Follow the **television version** of First Tumbleton for this scenario. The Blacks are outside trying to get their army in. Hightower's Greens hold the walls. Keep Strand's original fighters, mounts, melee, archery, flight, squad orders and first- and third-person cameras. Use original staging, architecture and dialogue.

**The first playtest should answer one question. Can a handful of soldiers get over the wall and let the army in before the defenders cut them off?** Let the player turn around on the parapet and see their own reserves stranded outside. When the gate finally opens, those same troops should come through underneath them.

### Build the ground the battle needs

Keep the Mander, broken bridge, market and hilltop keep as landmarks. Leave the bridge entrance as a river gate. Put a working main gate on the landward wall, with a dry approach broad enough for shield groups, ladders and mounted reserves. Wrap a second approach around to a smaller, less fortified southern gate. Close the perimeter so troops cannot simply walk around the last wall segment.

Give the main gate two towers, timber doors, a visible locking beam, a covered passage and an inner barricade. Connect the flanking wall walks to a fighting platform, two stairs and the gate yard. Beyond it, build one market street with carts, a side alley and a climb toward the keep. From the approach, show the ladders against the skyline. From the stairs, show the beam and the street where the counterattack will come from.

### Run three attacks at once

1. **Over the wall.** Start on foot under incoming arrows, a short shielded rush from the masonry. One ladder is up, another is being carried and a fallen ladder leaves an exposed gap. Let the player carry, plant, steady, climb, dismount, abandon or shove a ladder away. Give each ladder a limited queue and a contested landing. Keep a hand on the rungs, stow the weapon, allow a retreat and make the last step dangerous. Defenders can lean out to drop stones or tip a finite pot of hot liquid, exposing themselves to covering archers. Signal danger before impact. A lost ladder should strand fighters already above it and send the next file toward another route.
2. **At the southern gate.** A signal sends a smaller force with a ram against the weak entrance. Crew losses slow the blows. Give the defenders one real reserve to send south or keep by the main stairs. Moving it south opens a window for the climbers. Ignoring the ram risks a flank into the market. Carry this out away from the camera too.
3. **Before the main gate.** Hold the main body and cavalry outside until they have a passable lane. A strip of burning ground can isolate the first wave. Leave visible gaps and show troops changing direction. A rider can suppress a dangerous wall section or attempt an emergency breach if the inside party stalls. Give the rider a useful job from the first minute. Avoid an automatic duel over the field.

### Make the gate the turning point

Winning a stretch of wall gives access to the stairs. It leaves the doors locked. Send armored defenders up from the market to intercept the survivors in the yard. Let one fighter work the bar while companions cover them. A hit interrupts the action. Defenders can resecure intact doors before attackers take the passage.

- **Opened by hand.** The doors swing clear, the street stays intact and reserves can move quickly. The ladder party can now protect the flank from above.
- **Forced by dragonfire.** Make the rider line up a low pass, with smoke, exposed wings and friendlies in the line of fire. Let civilians flee, give the player a chance to wave off, and offer the southern route. A burned gate leaves wreckage and a narrower, hotter entrance. Foot soldiers enter first. Horses wait for clearance. Fire can spread to an awning and close the easiest street.
- **Main gate still shut.** A successful ram crew can enter from the south and attack the defenders from behind. If both routes fail and the assault runs out of formed reserves, the defenders win. Never open a door just because a timer expired.

Make cavalry commit only when someone has seen a clear passage and signaled the reserve. Keep horses on the broad road. Let spears check them at a barricade while swordsmen use the alley. Make the market a second fight. A visible stream of reinforcements, a captured street junction and a secured route to the keep steps decide the assault. Defenders can isolate the advance by retaking the passage. Report troops through, survivors evacuated and streets lost to fire separately from victory.

**Later extension, beyond the linked clip.** When the assault seems won, an expected friendly dragon turns on the troops waiting outside. Let the cheering stop as its first pass cuts the reinforcement route. Then threaten both sides in town. Change orders to dispersing, sheltering under stone and getting people out along the river. Use an AI-controlled event for the betrayal so a player never loses control of their mount. Keep this out of the initial gate test.

### Give each role a decision

| Role | Attacking | Defending |
|---|---|---|
| Sword and shield | Protect the carriers, then choose the stairs or the ladder head. | Push a ladder away or rush down to interrupt the beam lift. |
| Spear | Secure the landing for the next climber and hold off the relief force. | Brace at the stair turn or form a second line behind the doors. |
| Bow | Pin the exposed defenders above the next ladder or protect the ram crew. | Target carriers, then withdraw before the wall walk is cut off. |
| Rider | Cover the climb or risk a gate strike near allies. | In optional free play, disrupt the ram or the massing reserve. Keep the defending mount grounded in the show-led opening. |

Use the existing Follow, Hold and Charge orders on specific places. “Hold” at the ladder head keeps space for the next climber. “Follow” takes a small group down the stairs. Communicate events through banners, horns, shouts and visible movement. Give one immediate objective at a time. Update faction briefings, spawn points, fighter descriptions, HUD, chronicle and results to match the new sides and terrain.

### Build and prove this in order

**First playable pass.** Build one gate, one wall section, two ladders, one staircase, one counterattack and one short street with a barricade. Start the attacker beneath the wall or the defender above it. Use a small infantry reserve and simple geometry. Prove both versions of the fight before adding the ram, mounted charge, fire or new art. An attacker must be able to run, climb, fight along the wall, descend, unbar the gate and see allies arrive without a cut, teleport or forced camera change.

**Then expand.** Add the southern attack and reserve decision, the rider breach, physical clearance for cavalry, street fighting and finally the reversal. Use the same battle state for every role. Preserve the existing field battle as a regression scenario while developing the siege.

**Acceptance tests**

- With both ladders down and the doors locked, nobody leaks through. The defender can win by denying entry. With one ladder up, an unassisted AI party can reach the bar if the stair is clear.
- A defender can stop a climber, retake the landing and interrupt a gate opening. A soldier below the walkway cannot hit someone above through stone. Arrows and flame stop at the first solid obstruction.
- In two runs with the same seed, pulling the reserve south changes opposition at the main stair. A manual opening admits more troops sooner than a burned opening under equivalent pressure.
- From ground level, the player can identify who holds the stairs, why the reserve is waiting and when the way opens without watching a progress bar. From the air, both attack routes and the fire line are distinct.
- Test first and third person, mouse and controller, AI-only runs and several seeds. Measure the busy gate at full army scale against the current build. Report frame time, queue stalls, route failures and any shortcuts still being simulated.

---

## Reference notes for review

The [linked clip](https://www.youtube.com/watch?v=ywRElRSmbRo) covers the opening. These approximate timings come from YouTube's two-second preview frames across the 4:59 clip. Episode recaps supply context for orders, identities and later events. The alternate outcomes and tactical rules above are design proposals.

| Clip | What to carry into gameplay |
|---|---|
| [0:00–0:20](https://www.youtube.com/watch?v=ywRElRSmbRo&t=0s) | The camera starts in a crowd under a defended wall. Shields bunch below multiple ladders as material comes down from above. Make looking up and staying covered compete for attention. |
| [0:20–0:52](https://www.youtube.com/watch?v=ywRElRSmbRo&t=20s) | Mounted figures watch from open ground. Movement along the perimeter draws attention elsewhere. Keep the reserve visible beyond the immediate crush. |
| [0:52–1:34](https://www.youtube.com/watch?v=ywRElRSmbRo&t=52s) | A climber goes from the wall base to close fighting along a narrow timber-reinforced parapet. Preserve that change in height and space under player control. |
| [1:34–2:24](https://www.youtube.com/watch?v=ywRElRSmbRo&t=94s) | A line of fire separates groups outside. A log-bearing crew moves toward another stretch of wall. A player at one entrance should see signs of the fight at the other. |
| [2:24–3:20](https://www.youtube.com/watch?v=ywRElRSmbRo&t=144s) | Armored troops meet the attackers inside. The view returns to the waiting army and the dragon. The climb succeeded while the larger purpose is still unresolved. |
| [3:20–4:32](https://www.youtube.com/watch?v=ywRElRSmbRo&t=200s) | The crowd, gate hardware, low dragon approach and people in the passage all matter. Separate a strike against the defenses from the decision to burn the entrance. |
| [4:32–4:59](https://www.youtube.com/watch?v=ywRElRSmbRo&t=272s) | Mounted troops advance and the view compresses into smoke, wagons and street combat. The breach changes how the player fights. |

**Continuity.** The [Sky Atlantic episode recap](https://www.sky.com/watch/house-of-the-dragon/season-3-episode-8-explained) and [tactical recap](https://winteriscoming.net/house-of-the-dragon-season-3-episode-8-recap-review-next-great-game-of-thrones-battle) explain the Winter Wolves' gate mission, the southern attack, the dragon breach and the later betrayal. The [book account](https://awoiaf.westeros.org/index.php/First_Tumbleton) reverses the initial occupation and has insiders open the gates. Keep those versions separate.

### Strand implementation notes

Paths below are relative to [the Unreal source](../../unreal/Strand/Source/Strand/). These are code observations, not playtest results.

- **Ground and placement.** See the [current town view](Town.png). `StrandField.cpp::MarketTown` places the bridge gate at Z 633 and the keep at X 83, Z 751. Town instances have collision and navigation disabled. `Core/StrandHeroes.cpp` caps foot travel at Z 560. The current gate is an open arch built for the elevated bridge in [town.py](../../tools/field/town.py). Prototype a landward gate on the western return near X −161, facing the dry bank, and regrade its approach in `Core/StrandGround.cpp`. Check the southern approach clears the water and the entire play space fits the simulation bounds.
- **Movement and hits.** `Core/StrandSim.cpp::MoveOnGround` and fighter sync assign one terrain height per horizontal position. Define shared walk surfaces and explicit links for ground, ladder, wall, stairs and gate passage. Render from the same layout. Check elevation and solid cover for targeting, melee, arrows, splash, dragon clearance and camera collision. Simply raising the foot boundary leaves the wall unplayable.
- **Battle logic.** Replace the Sept Hill, Stone Bridge and Mander Ford scoring and rising tide in this scenario. Use a route graph with doors, limited ladder slots and street widths. Split the current 150-person companies into small assault groups near bottlenecks. Keep distant reserves in formation. Count actual passage and sustained control. Keep the 21,000-soldier scale as a performance test, not a requirement to put every soldier in one street.
- **Starting positions and dragons.** Review `Core/StrandMelee.h`, `StrandBattle.cpp`, `Core/StrandHeroes.cpp` and `StrandScreens.cpp`. Replace the Stone Bridge quick start and paired fly-in with role-specific staging. Separate who controls a mount, whom it threatens and when it enters. Preserve the existing rigs and flight handling. Recheck older dialogue for ford, tide and faction references.
