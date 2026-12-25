// The player's close combat as plain C++17 rules around FFighter: three kinds of attack, light and heavy, feints, kicks, counters, a guard
// that can be broken, and enemies who read what he does. No engine types.
//
// It goes round FFighter::Update and changes nothing inside it. Each frame, while a fighter is being played:
//     In = Duel.Before(Dt, In, Ask, bOnFoot);
//     Fighter.Update(Dt, In, EnemyDragon);          // or whatever calls it, such as the saddle
//     Duel.After(Dt, EnemyDragon);
// Archers, riders and anyone in the saddle pass through untouched. DUEL.md has the lines for StrandBattle.
#pragma once
#include "StrandHeroes.h"
#include <functional>
#include <vector>

namespace Strand
{
enum class EStroke : uint8_t { None, Slash, Overhead, Thrust, Kick };
enum class EDuelPhase : uint8_t { Idle, Windup, Release, Recover };

// What the player asks for on top of FHeroInput. Press is set only on the frame a button goes down, and bHeld for as long as it stays down.
// FHeroInput::bAttack counts as a slash, or as an overhead while bAlt is down, so a caller that knows nothing of this still gets a working sword.
struct FDuelInput { EStroke Press = EStroke::None; bool bHeld = false, bAlt = false; };

// Times in seconds, distances in metres, stamina from 0 to 1. Damage is a share of the hero's own.
struct FStrokeSpec
{
	float Quick, Heavy, Release;            // the wind-up of a tapped blow, of a held one, and how long the weapon is dangerous
	float Hit, Miss, Caught;                // the recovery after each outcome. A heavy blow that misses takes half as long again
	float Reach, Damage, HeavyDamage, Cost, HeavyCost;
};
struct FDuelTuning
{
	FStrokeSpec Blade[5]{
		{},
		{.30f, .64f, .20f, .24f, .36f, .42f, 1.95f, .50f, 1.32f, .07f, .13f},      // slash: wide, and a heavy one carries on into the next man
		{.36f, .70f, .16f, .28f, .42f, .46f, 2.00f, .80f, 1.65f, .09f, .16f},      // overhead: hardest, and narrow
		{.25f, .56f, .15f, .22f, .34f, .40f, 2.15f, .54f, 1.15f, .06f, .11f},      // thrust: quickest and longest, one man only
		{.24f, .24f, .10f, .30f, .48f, .40f, 1.35f, .04f, .04f, .06f, .06f}};      // kick: opens a raised guard
	FStrokeSpec Spear[5]{
		{},
		{.36f, .70f, .20f, .28f, .42f, .46f, 2.20f, .42f, .88f, .07f, .13f},       // the haft swung to make room
		{.38f, .72f, .16f, .30f, .46f, .48f, 2.70f, .66f, 1.35f, .09f, .16f},
		{.29f, .60f, .16f, .24f, .38f, .44f, 3.02f, .68f, 1.40f, .06f, .11f},
		{.24f, .24f, .10f, .30f, .48f, .40f, 1.35f, .04f, .04f, .06f, .06f}};
	float LightArc = .62f;                  // a tapped slash is a short cut at the man in front, a held one clears the whole arc
	float TooNear = 1.05f, TooNearShare = .5f;      // a spear point is past a man who stands closer than this
	float Tired = .12f, TiredSlow = 1.4f, TiredShare = .55f;      // below this much stamina his blows are slow and weak, and none are heavy
	float Rest = .42f;                      // stamina comes back only this long after he last spent any
	float FeintCost = .04f, MorphCost = .05f, FeintBy = .85f;      // a blow can be pulled or changed until this share of the light wind-up
	float TurnRate = 2.8f;                  // radians a second he can turn while the weapon is in flight
	float CounterFor = .34f, FromGuard = .22f;      // a counter: the same attack begun out of a guard no longer than this before the blow lands
	float Riposte = .55f, RiposteQuick = .62f, OpenShare = 1.75f;      // after a parry or a counter his next wind-up is this much shorter, and harder
	float Flow = .40f;                      // after a parry the raised guard stops one more man in front of him for this long
	float BlockCost[5]{.04f, .03f, .06f, .015f, .08f};      // on top of what FFighter takes: unknown, slash, overhead, thrust, shove
	float Broken = .85f;                    // how long he stands open when his guard is beaten down
	float Exposed = 1.25f;                  // blows taken in a kick, a heavy recovery or with a broken guard
	float Flinch = .9f;                     // having been struck out of one wind-up, he cannot be struck out of another for this long
	float BackShare = 1.4f, StaggerShare = 1.2f, FrontShare = .72f;      // FrontShare: a tapped blow on the mail of a man who is ready for it
	float See = .20f, SeeDull = .33f;       // how long the sharpest and the dullest enemy take to see an attack for what it is
	float Habit = .34f, HabitWeight = .5f, HabitFade = .07f;      // what repeating one attack teaches the men in front of him
	float CoverBlade = 2.2f, CoverSpear = .8f, CoverFor = 1.25f;      // how often a second, and for how long, a man between blows stands behind his guard
	float Recovers = 1.5f, Wary = .6f;      // how much sooner a man recovers from a tapped blow, and how often he then has his guard up
	float Answer = .85f;                    // having stopped a blow, he is this far through his guard already, and free to strike
	float Veteran = .72f;                   // men above this skill, from 0 to 1, vary their timing and are hard to feint
	float Drag = .62f, DragShare = .55f;    // a veteran holds back this much of the speed of his wind-up, in this share of his attacks
};

class FDuel
{
public:
	FDuel(FBattle& InBattle, FFighter& InFighter, uint32_t Seed = 1u);
	~FDuel();                               // let go of this before the fighter and the battle
	FDuel(const FDuel&) = delete; FDuel& operator=(const FDuel&) = delete;

	FHeroInput Before(float Dt, FHeroInput In, FDuelInput Ask, bool bOnFoot);
	void After(float Dt, FDragon& EnemyDragon);

	// for drawing, sound and effects
	EDuelPhase Phase = EDuelPhase::Idle; EStroke Stroke = EStroke::None;
	bool bHeavy = false, bFromLeft = false;
	float Broken = 0.f, Riposte = 0.f;      // seconds left
	bool bFeinted = false, bCountered = false, bBroke = false, bClanged = false, bOpened = false, bBegan = false;      // things that happened this update
	int Clip() const;                       // which of the soldiers' ten attacks this is, for S.Attack
	int Counters = 0, Feints = 0, Opened = 0, Breaks = 0;
	FDuelTuning Tuning;
	float HeavyRecovery = 1.f;              // set from outside, as by an injured arm: the recovery after a heavy blow takes this many times as long. Never reset here

	static EStroke Reads(int Move);         // what kind of attack a soldier's Move is. None for a shove
private:
	const FStrokeSpec& Spec(EStroke S) const { return F.Hero.Kind == EHeroKind::Spear ? Tuning.Spear[int(S)] : Tuning.Blade[int(S)]; }
	bool Fights() const { return F.Hero.Kind == EHeroKind::Blade || F.Hero.Kind == EHeroKind::Spear; }
	void Drop();
	void Start(EStroke What);
	bool Spend(float Cost);
	void Finish(float Seconds);
	EBlow Taken(float Damage, float DirX, float DirZ);
	int Striker(float DirX, float DirZ) const;
	void Sweep(float U0, float U1, float K0, float K1);
	bool Touch(const FVec& At, float Way, float Reach, float Wide, bool bWall);
	float Wall(const FVec& At, float Way, float Reach) const;
	void Land(int K, const FVec& At);
	float Pose() const;
	void Show();                            // the enemies in front of him see a wind-up
	void Read(float Dt);                    // and answer it
	void Cover(float Dt);
	void Drags();
	void Put(int I, EAct What, float Seconds, int Which);

	struct FEye { int Who; float Wait, Skill; EStroke What; };
	struct FHeld { int Who; float Rate; };
	struct FShaken { int Who; float Left; };
	struct FGuess { int Who; EStroke What; };
	FBattle& B; FFighter& F; FRandom Rand;
	std::function<EBlow(float, float, float)> Inner;
	std::vector<FEye> Eyes; std::vector<FHeld> Held; std::vector<FGuess> Guesses; std::vector<FShaken> Shaken; std::vector<int> Judged;
	std::vector<int> Met;                   // whom this blow has already touched
	FVec Was; float YawWas = 0.f, StaminaWas = 1.f;
	float T = 0.f, Wind = 0.f, Rest = 0.f, Over = 0.f, SinceGuard = 9.f, Flow = 0.f, FlinchFor = 0.f, Pause = 0.f, Energy = 1.f, Buffer = 0.f, Age = 0.f;
	EStroke Wanted = EStroke::None;
	bool bFoot = false, bHolding = false, bChanged = false, bGuarded = false, bFromGuard = false, bBonus = false, bTired = false, bWasAttack = false, bWasGuard = false,
		bStopped = false, bShown = false, bPending = false, bLastHeavy = false, bReached = false;
	std::array<float, 5> Habit{};
};
}
