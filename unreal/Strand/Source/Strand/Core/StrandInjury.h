// One temporary wound at a time for the player on foot, as plain C++17 rules around FFighter. No engine types.
// A hurt arm, leg or trunk changes how he fights for a while, never whether he can. INJURY.md has the lines for StrandBattle.
//
// Each frame, while a fighter is being played:
//     In = Injury.Before(Dt, In, bBind, bOnFoot);      // after FDuel::Before, if there is a duel
//     Fighter.Update(Dt, In, EnemyDragon);             // or whatever calls it, such as the saddle
//     Injury.After(Dt);                                // after FDuel::After
// It writes no soldier's state, only the player's own.
#pragma once
#include "StrandHeroes.h"
#include <functional>

namespace Strand
{
enum class EWound : uint8_t { None, Arm, Leg, Torso };

// Times in seconds. The shares are of what a whole man does.
struct FInjuryTuning
{
	float Least = 9.f;                      // health that one blow must take to leave a wound. A soldier's light thrust takes 7.3, his cut 8.8 and more if he is closing, his heavy blow 11.5
	float LeastLeg = 7.5f;                  // his legs have no mail on them
	float HeavyRecovery = 1.25f;            // arm: how much longer a heavy blow takes to recover from. Light blows and every wind-up stay as they are
	float DrawPace = .82f;                  // arm: how fast a bow is drawn
	float SprintPace = .80f;                // leg: of the sprint only. That is still 1.36 times his walk
	float WindPace = .60f;                  // trunk: how fast stamina comes back
	float Lull = 5.f;                       // it passes this long after he was last struck
	float Most = 14.f;                      // and after this long whatever happens, so that nobody is held down by it in a losing fight
	float Bind = 2.2f, BindPace = .40f;     // how long the binding takes, and how fast he can walk while he does it
	float Replace = 3.f, Spared = 9.f;      // a new wound can take the place of one this old, and none comes this soon after one has passed
	float Fade = 2.2f;                      // how fast the effect goes once it is over, a second
};

class FInjury
{
public:
	FInjury(FBattle& InBattle, FFighter& InFighter);
	~FInjury();                             // let go of this before the duel, the fighter and the battle
	FInjury(const FInjury&) = delete; FInjury& operator=(const FInjury&) = delete;

	// HeavyBy: where the duel keeps its own share for heavy recoveries. Without it, the third blow of FFighter's chain is slowed instead.
	FHeroInput Before(float Dt, FHeroInput In, bool bBind, bool bOnFoot, float* HeavyBy = nullptr);
	void After(float Dt);

	EWound Wound = EWound::None;            // the one he has now
	bool bLeft = false;                     // which leg
	float Weight = 0.f;                     // how much of the effect is felt, 0 to 1. It outlasts Wound by a moment
	float Binding = 0.f;                    // 0 to 1 while he binds it
	std::array<float, 4> Stain{};           // blood on each part, by EWound. It stays when the wound has passed, until he falls
	float Blood() const;                    // the worst of them, for a body that can show only one
	bool bHurt = false, bExhale = false, bRegrip = false, bBinding = false, bBound = false, bPassed = false;      // things that happened this update, for sound
	int Wounds = 0, Bound = 0;
	FInjuryTuning Tuning;

	// How it looks. Both work on poses in the layout of FFigure and FBearing, and give way while he strikes, guards or draws.
	void Pose(float* Mat) const;            // his body in third person, before the feet are planted
	void View(float* Mat) const;            // his hands in first person, after FViewMotion
	float Dip() const;                      // metres that the eye sinks as he comes down on a hurt leg
	static EWound Where(int Move);          // which part a soldier's attack reaches, from where its clip meets a man
private:
	EBlow Taken(float Damage, float DirX, float DirZ);
	EWound Find(float DirX, float DirZ) const;
	void Clear();
	void Pass();
	float Limp() const;                     // 0 to 1 while his weight is on the hurt leg
	FBattle& B; FFighter& F;
	std::function<EBlow(float, float, float)> Inner;
	EWound Shown = EWound::None;            // what Weight belongs to
	float Age = 0.f, Quiet = 0.f, Rest = 0.f, Clock = 0.f, Grip = 0.f, Heave = 0.f, Calm = 1.f, Bent = 0.f;
	float StaminaWas = 1.f, DrawWas = 0.f, DrawRate = 0.f, AttackWas = 0.f, PhaseWas = 0.f;
	bool bFoot = false, bOwnSwing = true, bMustRelease = false, bStruck = false, bNew = false;
};
}
