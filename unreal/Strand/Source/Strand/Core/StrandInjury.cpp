#include "StrandInjury.h"
#include "StrandBearing.h"

namespace Strand
{
namespace
{
constexpr float Turn = 6.2831853f;
float Ease(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Toward(float A, float To, float Rate, float Dt) { return A + (To - A) * (1.f - std::exp(-Rate * Dt)); }
constexpr float Opens = .55f, Shuts = .17f, GripEvery = 2.7f;      // the hand opens slowly and closes at once
constexpr float BreathEvery = 1.5f;
constexpr FVec ShoulderL{.195f, 1.445f, -.005f}, ShoulderR{-.195f, 1.445f, -.005f}, WristR{-.49083725f, 1.0131373f, .015f};
}

FInjury::FInjury(FBattle& InBattle, FFighter& InFighter) : B(InBattle), F(InFighter), Inner(InBattle.OnPlayerHit)
{
	B.OnPlayerHit = [this](float Damage, float DirX, float DirZ) { return Taken(Damage, DirX, DirZ); };
}
FInjury::~FInjury() { B.OnPlayerHit = Inner; }

void FInjury::Clear()
{
	Wound = Shown = EWound::None; Stain = {}; Calm = 1.f; bMustRelease = bNew = bStruck = false;
	Weight = Binding = Age = Quiet = Rest = Clock = Grip = Heave = Bent = 0.f;
}
void FInjury::Pass() { Wound = EWound::None; Rest = Tuning.Spared; Binding = 0.f; bPassed = true; }
float FInjury::Blood() const { return std::max({Stain[1], Stain[2], Stain[3]}); }

// ---------------------------------------------------------------- what struck him, and where
// The heights are those of Paths in FBattle::Strike: 1.32 to 1.52 m from above is the shoulder, .84 m the thigh.
EWound FInjury::Where(int Move)
{
	switch (Move)
	{
	case 0: case 5: case 8: return EWound::Arm;
	case 3: case 9: return EWound::Leg;
	case 7: return EWound::None;      // a shove with the shield does not cut
	default: return EWound::Torso;
	}
}
EWound FInjury::Find(float DirX, float DirZ) const
{
	// A soldier's blow comes along the line between the two of them, in the instant after the middle of his swing.
	const float X = B.X[B.Player], Z = B.Z[B.Player];
	int By = -1; float Best = .999f;
	B.Near(X, Z, 3.6f, [&](int K, float D)
	{
		if (K == B.Player || B.Side[K] == F.Hero.Side || B.Act[K] != EAct::Swing || B.Target[K] != B.Player || B.ActT[K] <= .5f || B.ActT[K] > .68f) return;
		const float L = std::max(.01f, std::sqrt(D)), Along = ((X - B.X[K]) * DirX + (Z - B.Z[K]) * DirZ) / L;
		if (Along > Best) { Best = Along; By = K; }
	});
	if (By >= 0) return Where(B.Move[By]);
	// An arrow has already been stopped at the place where it went in.
	const auto& A = B.Arrows;
	for (int I = 0; I < FBattle::MaxArrows; ++I)
	{
		if (A.On[I] || A.Side[I] == F.Hero.Side) continue;
		const float DX = A.X[I] - X, DZ = A.Z[I] - Z, High = A.Y[I] - F.Pos.Y; if (DX * DX + DZ * DZ > 1.f || High < -.1f || High > 2.2f) continue;
		const float L = std::max(1.f, std::hypot(A.VX[I], A.VZ[I])); if (std::abs(A.VX[I] / L - DirX) + std::abs(A.VZ[I] / L - DirZ) > 1e-3f) continue;
		return High < .95f ? EWound::Leg : High > 1.42f || (High > 1.1f && std::abs(DX * DirZ - DZ * DirX) > .15f) ? EWound::Arm : EWound::Torso;
	}
	return EWound::Leg;      // a horse, or a dragon's tail: his legs go from under him
}
EBlow FInjury::Taken(float Damage, float DirX, float DirZ)
{
	const float Was = F.Health;
	const EBlow R = Inner ? Inner(Damage, DirX, DirZ) : EBlow::Evaded;
	const float Lost = Was - F.Health;
	if (F.IsDown() || R != EBlow::Landed || Lost <= 0.f || (DirX == 0.f && DirZ == 0.f)) return R;      // fire and deep water have no edge
	bStruck = true; Quiet = 0.f;
	if (Lost < std::min(Tuning.Least, Tuning.LeastLeg) || Rest > 0.f || (Wound != EWound::None && Age < Tuning.Replace)) return R;
	const EWound At = Find(DirX, DirZ); if (At == EWound::None || Lost < (At == EWound::Leg ? Tuning.LeastLeg : Tuning.Least)) return R;
	Wound = Shown = At; Weight = 1.f; Age = Clock = 0.f; Calm = 0.f; ++Wounds; bNew = true;
	Stain[size_t(At)] = std::min(1.f, Stain[size_t(At)] + .45f + .01f * Lost);
	if (At == EWound::Leg) bLeft = DirX * std::cos(F.LookYaw) - DirZ * std::sin(F.LookYaw) < 0.f;      // the side that it came from
	return R;
}

// ---------------------------------------------------------------- what it does to him
FHeroInput FInjury::Before(float Dt, FHeroInput In, bool bBind, bool bOnFoot, float* HeavyBy)
{
	// The blows of a frame fall in the battle step, before this. They are told of here, so that each is told once.
	bHurt = bNew; bExhale = bNew && Shown == EWound::Torso; bNew = bRegrip = bBinding = bBound = bPassed = false; bFoot = bOnFoot && !F.IsDown();
	const float Arm = Shown == EWound::Arm ? Weight : 0.f, Leg = Shown == EWound::Leg ? Weight : 0.f;
	bOwnSwing = !HeavyBy; if (HeavyBy) *HeavyBy = 1.f + (Tuning.HeavyRecovery - 1.f) * Arm;

	// Binding: a hold that anything else he does breaks off, and so does being struck. Then the button has to come up first.
	if (!bBind) bMustRelease = false;
	const bool bBusy = In.bAttack || In.bGuard || In.bDodge || In.bRun || F.Attack > 0.f || F.Draw > 0.f || F.Dodging() > 0.f;
	if (Wound == EWound::None || !bFoot || !bBind || bMustRelease || bBusy || bStruck)
	{
		if (Binding > 0.f || (bStruck && bBind)) bMustRelease = bBind;
		Binding = 0.f;
	}
	else
	{
		bBinding = Binding == 0.f; Binding = std::min(1.f, Binding + Dt / Tuning.Bind);
		In.Forward *= Tuning.BindPace; In.Right *= Tuning.BindPace;
		if (Binding >= 1.f - 1e-4f) { Pass(); ++Bound; bBound = true; bMustRelease = true; }
	}
	bStruck = false;

	// The same test that FFighter makes, so that a walk or a climb is never slowed.
	const float Push = std::hypot(In.Forward, In.Right);
	if (bFoot && Leg > 0.f && In.bRun && Push > .001f && F.Stamina > .02f && F.Attack == 0.f && F.Draw == 0.f && F.Dodging() <= 0.f && !(In.bGuard && F.Hero.Kind != EHeroKind::Bow))
	{
		const float Pace = (1.f - (1.f - Tuning.SprintPace) * Leg) / std::max(1.f, Push); In.Forward *= Pace; In.Right *= Pace;
	}
	StaminaWas = F.Stamina; DrawWas = F.Draw; AttackWas = F.Attack; PhaseWas = F.Phase;
	return In;
}

void FInjury::After(float Dt)
{
	if (F.IsDown()) { Clear(); return; }
	const float Arm = Shown == EWound::Arm ? Weight : 0.f, Leg = Shown == EWound::Leg ? Weight : 0.f, Torso = Shown == EWound::Torso ? Weight : 0.f;
	if (Torso > 0.f && F.Stamina > StaminaWas) F.Stamina = StaminaWas + (F.Stamina - StaminaWas) * (1.f - (1.f - Tuning.WindPace) * Torso);
	if (Arm > 0.f)
	{
		if (F.Draw > DrawWas && Dt > 0.f)
		{      // the last step is cut off at a full draw, so it goes by the pace of the one before, or he would never get there
			const float Pace = (F.Draw - DrawWas) / Dt; DrawRate = F.Draw < 1.f ? Pace : std::max(Pace, DrawRate);
			F.Draw = std::min(1.f, DrawWas + DrawRate * Dt * (1.f - (1.f - Tuning.DrawPace) * Arm));
		}
		if (bFoot && bOwnSwing && F.Combo == 2 && AttackWas > .6f && F.Attack > AttackWas) F.Attack = AttackWas + (F.Attack - AttackWas) / (1.f + (Tuning.HeavyRecovery - 1.f) * Arm);
	}
	if (Leg > 0.f && bFoot && F.Dodging() <= 0.f)
	{      // Shorter steps, and he is off the hurt leg sooner than off the other. The footfalls are heard from this phase, so they limp too.
		const float Gone = std::remainder(F.Phase - PhaseWas, Turn);
		if (Gone > 0.f) F.Phase = std::fmod(F.Phase + Gone * Leg * (.16f + .30f * (bLeft ? 1.f : -1.f) * std::sin(PhaseWas)) + Turn, Turn);
	}

	Rest = std::max(0.f, Rest - Dt);
	if (Wound != EWound::None)
	{
		Age += Dt; Quiet += Dt;
		if (Quiet >= Tuning.Lull || Age >= Tuning.Most) Pass();
	}
	else if (Weight > 0.f) { Weight = std::max(0.f, Weight - Dt * Tuning.Fade); if (Weight == 0.f) Shown = EWound::None; }

	// What can be seen of it. None of this changes a rule.
	const bool bHands = F.Attack > 0.f || F.Draw > 0.f || F.Guard > .3f || F.Dodging() > 0.f;
	Calm = Toward(Calm, bHands ? 0.f : 1.f, bHands ? 30.f : 9.f, Dt); Bent = Toward(Bent, Binding > 0.f ? 1.f : 0.f, 7.f, Dt);
	const float Then = Clock; Clock += Dt;
	if (Shown == EWound::Arm)
	{
		if (bHands) Clock = 0.f;      // he takes a fresh hold after every blow
		else if (Then < Opens && Clock >= Opens) bRegrip = true;
		Grip = Ease(Clock / Opens) * (1.f - Ease((Clock - Opens) / Shuts));
		if (Clock >= GripEvery) Clock = 0.f;
	}
	else Grip = 0.f;
	Heave = Shown == EWound::Torso ? .5f + .5f * std::sin(Turn * Clock / BreathEvery) : 0.f;
	if (F.Health < F.Hero.Health * .35f) Stain[size_t(EWound::Torso)] = std::max(Stain[size_t(EWound::Torso)], .3f);
}

// ---------------------------------------------------------------- how it looks
float FInjury::Limp() const
{      // the left foot is in the middle of its stance a quarter of the way through the phase
	return Shown == EWound::Leg ? Weight * std::clamp(F.Amp * 2.4f, 0.f, 1.f) * std::max(0.f, (bLeft ? 1.f : -1.f) * std::sin(F.Phase)) : 0.f;
}
float FInjury::Dip() const { return .030f * Limp(); }

void FInjury::Pose(float* M) const
{
	if ((Weight <= 0.f && Bent < .01f) || F.IsDown() || F.Dodging() > 0.f) return;
	const int Last = F.Hero.Kind == EHeroKind::Bow ? 19 : 17;
	const auto Upper = [Last](int J) { return (J >= 2 && J < 8) || (J > 10 && J < 14) || J > 16; };
	const float On = Limp(), Side = bLeft ? 1.f : -1.f, Trunk = Shown == EWound::Torso ? Weight * (.35f + .65f * Calm) : 0.f;
	if (On > 0.f)
	{      // he comes down on it short, and his shoulders go over it
		for (int J = 0; J < Last; ++J) M[12 * J + 7] -= .068f * On;
		const FVec Belt = FContact::Joint(M, 1, {0, 1.09f, 0}); const FVec Lean{.11f * On, 0, -.16f * Side * On};
		FBearing::Turn(M, 1, Belt, Lean * .5f); for (int J = 2; J < Last; ++J) if (Upper(J)) FBearing::Turn(M, J, Belt, Lean);
	}
	const float Stoop = Trunk * (.29f + .08f * Heave) * (1.f - .4f * Bent) + .36f * Bent;
	if (Stoop > 0.f)
	{      // bent over the hurt side, with the eyes still up
		const FVec Belt = FContact::Joint(M, 1, {0, 1.09f, 0}); const FVec Bow{Stoop, .05f * Trunk, .04f * Trunk};
		FBearing::Turn(M, 1, Belt, Bow * .5f); for (int J = 2; J < Last; ++J) if (Upper(J)) FBearing::Turn(M, J, Belt, Bow);
		FBearing::Turn(M, 4, FContact::Joint(M, 4, {0, 1.545f, -.009f}), {-.75f * Stoop * (1.f - .6f * Bent), 0, 0});
	}
	if (F.Hero.Kind == EHeroKind::Bow) return;      // both his hands are on the bow
	const float Tuck = Trunk * Calm * .34f + .30f * Bent;
	if (Tuck > 0.f) { const FVec At = FContact::Joint(M, 5, ShoulderL); for (int J = 5; J <= 7; ++J) FBearing::Turn(M, J, At, {-.35f * Tuck, -Tuck, -.5f * Tuck}); }
	const float Arm = Shown == EWound::Arm ? Weight * Calm : 0.f, Slack = Arm * (.35f + .65f * Grip) + .5f * Bent;
	if (Slack > 0.f)
	{      // the shoulder hangs, the point sinks, and then he takes hold again
		const FVec At = FContact::Joint(M, 11, ShoulderR); for (int J = 11; J <= 13; ++J) FBearing::Turn(M, J, At, {.24f * Slack, 0, -.06f * Slack});
		FBearing::Turn(M, 13, FContact::Joint(M, 13, WristR), {.62f * Slack, 0, .10f * Slack});
	}
}
void FInjury::View(float* M) const
{
	if ((Weight <= 0.f && Bent < .01f) || F.IsDown()) return;
	const float Arm = Shown == EWound::Arm ? Weight * Calm : 0.f, Slack = Arm * (.30f + .70f * Grip), Trunk = Shown == EWound::Torso ? Weight * Calm : 0.f, Low = -.022f * Trunk * Heave - .030f * Limp() * Calm - .16f * Bent;
	const auto Shift = [M, Low](int J) { M[12 * J + 7] += Low; };
	if (F.Hero.Kind == EHeroKind::Bow)
	{      // bow, string, arrow and fingers go together
		const FVec At = FContact::Joint(M, 17, {}); for (int J = 17; J <= 61; ++J) { FBearing::Turn(M, J, At, {.10f * Slack, 0, .05f * Slack}); Shift(J); }
		return;
	}
	for (int J = 5; J <= 7; ++J) Shift(J);
	for (int J = 32; J <= 46; ++J) Shift(J);
	const FVec Shoulder = FContact::Joint(M, 11, ShoulderR), Hang{.10f * Slack, 0, -.03f * Slack};
	const auto Drop = [&](int J) { FBearing::Turn(M, J, Shoulder, Hang); };
	for (int J : {11, 12, 13}) Drop(J);
	for (int J = 47; J <= 61; ++J) Drop(J);
	const FVec Wrist = FContact::Joint(M, 13, WristR), Open{.34f * Slack, 0, .12f * Slack};
	FBearing::Turn(M, 13, Wrist, Open);
	for (int J = 47; J <= 61; ++J) FBearing::Turn(M, J, Wrist, Open);
	for (int J : {11, 12, 13}) Shift(J);
	for (int J = 47; J <= 61; ++J) Shift(J);
}
}
