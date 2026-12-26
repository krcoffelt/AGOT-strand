# Close combat that takes skill: hooking it in

The player's sword or spear gets three attacks, light and heavy blows, feints, kicks, counters and a guard that can be beaten down. The men in front of him read what he does. This is section 1 of `outputs/Tumbleton/Combat-Weather-and-Dragon-Gameplay-Prompt.md`, as a layer around `FFighter`. Everything is in new files. No existing file was changed.

| File | What it is |
|---|---|
| `Source/Strand/Core/StrandDuel.h`, `.cpp` | The rules, as plain C++17. Every number is in `FDuelTuning` |
| `Source/Strand/StrandDuelInput.h` | The buttons |
| `Tests/skill_test.cpp` | Checks each rule at 20 to 144 frames a second |
| `Tests/skill_playtest.cpp` | Simulated players in the press at Stone Bridge, old rules against new |

**None of this has been compiled in Unreal or played there.** The rules compile and pass with GCC. `StrandDuelInput.h` and the lines below were only checked by eye and against stand-in types.

## Why

Under the present rules, holding the attack button does as well as playing well. Jeyne, 16 runs of 30 seconds from the same moment:

| Rules | Player | Kills | Falls | Health lost |
|---|---|---|---|---|
| Old | Mashes attack | 36.2 | 0.50 | 126 |
| Old | Times his guard and his blows | 34.3 | 0.00 | 13 |
| New | Mashes attack | 6.8 | 0.94 | 144 |
| New | Only heavy blows | 10.0 | 0.50 | 121 |
| New | Hides behind the shield | 3.8 | 0.06 | 59 |
| New | Reads, parries, counters, mixes | 14.8 | 0.00 | 54 |

The others go the same way (8 runs of 18 s, skilled against masher): Alys 11.8 against 7.9 kills, Pate 8.9 against 5.4, Wat 6.9 against 3.4, each for a third or less of the health. Wat does as well with nothing but heavy blows (7.0), so his numbers want another look. These are scripts, not people. Expect to tune by hand.

Fights are less than half as deadly as before. If that is too slow, raise `Damage` and `FrontShare` in `FDuelTuning` before anything else.

## The lines

`StrandBattle.h`

    #include "Core/StrandDuel.h"
    TUniquePtr<Strand::FDuel> Duel;              // on a line after Fighter and Sim, so that it goes before them

`StrandBattle.cpp`

    #include "StrandDuelInput.h"

In `EndPlay` and in `Muster`, before `Fighter.Reset()`:

    Duel.Reset();

In `Begin`, after the line that makes `Fighter`:

    if (Fighter) Duel = MakeUnique<FDuel>(*Sim, *Fighter, uint32(FMath::Rand()) + 1u);

In `Tick`, before and after `if(Story) Fighter->Update(...); else Cavalry->Play(...);`

    const bool bOnFoot = Story ? !Story->Mounted && !Story->Engine && !Story->Climbing(Sim->Player) : !Cavalry->HidesPlayer();
    if (Duel) In = Duel->Before(Dt, In, bDemo || bAwaitControl ? FDuelInput() : StrandDuelInput(UGameplayStatics::GetPlayerController(this, 0)), bOnFoot);
    // the existing line stays as it is
    if (Duel) Duel->After(Dt, *Dragons[1 - Hero().Side]);

In `DrawArmies`, so that each attack is drawn with its own clip in third person, change the two lines after `else if (F.Attack > 0.f)`:

    const int32 Blow = Duel && Duel->Stroke != EStroke::None ? Duel->Clip() : F.Combo % 3;
    Base.Action=1; Base.Variation=Blow;
    C=S.Attack[Blow]->Row(F.Attack);

Without that last change the wrong attack is shown for an overhead.

## Buttons

| | Mouse and keyboard | DualSense |
|---|---|---|
| Slash | Left button | R2 |
| Thrust | Wheel up, or forward thumb button | R1 |
| Overhead | Wheel down, or back thumb button | L1 + R2 |
| Kick | Middle button, or Z | L1 + R1 |
| Heavy | Keep the button down. After the wheel, the left button | Keep the button down |
| Feint | Guard during the wind-up | L2 during the wind-up |
| Change attack | Press another during the wind-up, once | the same |
| Counter | From guard, the same attack as his, just before it lands | the same |

L1 still zooms in first person, so an overhead or a kick from there zooms for a moment. The controls page in `StrandScreens.cpp` needs these rows, and remapping is not done.

## How it works

- **It goes round `FFighter::Update`.** While he swings, `Attack` holds a harmless value during `Update`, so `FFighter` never strikes by itself, then gets the real pose. `OnPlayerHit` is wrapped, and given back when `FDuel` goes. Archers, riders and anyone in the saddle, on a ladder or at an engine pass through unchanged.
- **The weapon is swept.** Bodies, friends, walls and bridge piers are met in the order in which the edge reaches them. Turning with a cut brings it there sooner. Wounds still go through `FBattle::Arc`, one man at a time, so armour, morale, events and falls stay the game's own.
- **Men react to what they saw**, 0.20 to 0.38 s late. A slash changed for a thrust gets past a man who is guarding against the slash. Repeating one attack teaches them. The best quarter sometimes hold a blow back to catch an early guard, and are hard to feint.
- **No stun-lock.** A tapped blow on a man who is ready does less, does not stop a blow he has already begun, and leaves him guarding soon after. Heavy blows, parries, counters and kicks are what open him.
- **It writes soldiers' state in five places**, all in `StrandDuel.cpp`: `Put`, `Land` (opening a guard, letting a man finish his blow, recovering), `Cover` (his target), `Read` (breath, target and the step aside) and `Drags` (the pace of a veteran's wind-up). TEAM.md asks other threads to change none of `FBattle`'s arrays, so please look at these first.

## Still to do or to check

- First person draws only its three cuts, so a thrust and a kick look like a cut there. They need poses in `StrandViewMotion.h`, from `Duel->Stroke`.
- `bCountered`, `bBroke`, `bClanged`, `bOpened` and `bFeinted` are set for one frame, for sounds and effects. Nothing uses them yet, except that a blow against stone sends a `Blow` event that met a `Weapon`.
- Left out of section 1: the jab (a light thrust does its work) and the short grip for spears (a spear point only does half damage closer than 1.05 m). Injuries, crowd pressure and the practice yard are not touched.
- In Unreal: is 0.25 to 0.36 s of wind-up readable, does the animation meet the body when the blow lands, and do soldiers' guards against the player look natural?
