#include "StrandBeastLife.h"
#include "StrandBeast.h"
#include <algorithm>

namespace Strand
{
FBeastManner BeastManner;
namespace
{
constexpr float Tau = 6.2831853f, Level = 0.20f;      // Level: the moment of the downstroke at which they stop beating, to come to rest about where they are held in a glide
float Sat(float V) { return std::clamp(V, 0.f, 1.f); }
float Ease(float T) { T = Sat(T); return T * T * (3.f - 2.f * T); }
float Near(float Rate, float Dt) { return 1.f - std::exp(-Rate * Dt); }
float Bump(float T) { return T <= 0.f || T >= 1.f ? 0.f : Ease(T / 0.35f) * Ease((1.f - T) / 0.45f); }      // up, a while there, and down
}

void FBeastLife::Reset(uint32_t Seed, float Length, size_t InLegs)
{
	*this = FBeastLife{}; Rand = FRandom{Seed * 7919u + 13u}; for (int I = 0; I < 4; ++I) Rand.Next(); Legs = std::min<size_t>(InLegs, 4); Temper = Rand.Next();
	Slow = std::sqrt(std::clamp(Length / 34.f, 0.3f, 3.f));      // everything about a large animal takes longer
	Tempo = Between(0.95f, 1.06f) / Slow; Restless = Between(0.8f, 1.2f) / Slow; Row = Rand.Next(); LungAt = Rand.Next(); GazeFor = Between(0.5f, 2.f); NextHabit = Between(2.f, 5.f); FootFor = Between(3.f, 7.f); ShiftFor = 1.f; for (FLeg& L : Own) L.Wait = Between(0.f, 3.f);
}

void FBeastLife::Step(float Dt, const FBeastWish& W, float Load, float Stride)
{
	Clock += Dt; Wings(Dt, W, Load); Look(Dt, W, Stride); Hang(Dt, W); Stand(Dt, W, Stride); Breathe(Dt, W);
	const int Steps = std::max(1, int(std::ceil(Dt * 120.f))); const float H = Dt / Steps, Rate = 13.f / Slow;      // each rung is pulled by the one before
	for (int K = 0; K < Steps; ++K) { Rung[0].To(0.f, Rate * 0.7f, H); for (size_t I = 1; I < Rung.size(); ++I) Rung[I].To(Rung[I - 1].X, Rate * 1.6f, H); }
}

// Beats come in bouts. When there is height and speed enough it stops with the wings level, soars for a while, and starts again from there.
void FBeastLife::Wings(float Dt, const FBeastWish& W, float Load)
{
	const float Need = std::max(Sat((W.FlapAmount - 0.35f) * 2.6f), W.Beat), Most = std::max(W.Beat, std::clamp((W.FlapAmount - 0.28f) * 2.5f, 0.72f, 1.f));      // Most: the depth of stroke FDragon::Fly keeps clear of the ground for
	const bool bMust = Need > 0.88f || W.Limp > 0.f || W.Thrash > 0.f || BeastManner.Soar <= 0.f, bCannot = Need < 0.04f || W.Ground > 0.5f;
	if (bSoaring) { SoarFor -= Dt; if (bMust || (!bCannot && SoarFor <= 0.f)) { bSoaring = false; Beats = 2 + int(Between(0.f, 3.f) + 6.f * Need * Need); BeatRate = 1.f; BeatDepth = 1.f; } }
	Pace += ((bSoaring ? 0.f : 1.f) - Pace) * Near(5.f, Dt);      // the wings come to rest and start again; they do not stop dead
	if (!bSoaring || Pace > 0.01f)
	{
		// the way down is the work and takes longer; a hard climb or a hover beats faster
		const float Rate = ((0.66f + 0.50f * W.FlapAmount) / 1.6f * (1.f - W.Beat) + 1.1f * W.Beat) * Tempo * BeatRate * Pace * (1.f - 0.15f * std::sin(Tau * Row)), Was = Row; Row += Rate * Dt;
		if (Row >= 1.f)
		{      // over the top: the next one is its own
			Row -= std::floor(Row); if (Beats > 0) --Beats; const float U = BeastManner.Uneven; BeatRate = 1.f + U * Between(-0.13f, 0.13f); BeatDepth = 1.f - U * Between(0.f, 0.24f) * (1.f - 0.6f * W.Beat); for (float& B : Bias) B = U * Between(-0.07f, 0.07f);
		}
		if (!bSoaring && (bCannot || (Beats <= 0 && !bMust)) && Was < Level && Row >= Level) { bSoaring = true; SoarFor = BeastManner.Soar * Slow * (0.5f + Between(1.f, 3.6f) * (1.f - 0.75f * Need)); }
	}
	Soaring += ((bSoaring ? 1.f : 0.f) - Soaring) * Near(3.f, Dt); Depth = std::max(0.f, DepthAt.To(bSoaring ? 0.f : std::min(Most, (0.45f + 0.55f * Need) * Sat(Need * 8.f)) * BeatDepth, 5.f, Dt));
	// in a turn the outer wing has farther to go; held out, each is trimmed by itself
	const float Turn = std::clamp(W.YawRate * 0.28f, -0.22f, 0.22f) * BeastManner.Uneven, Air = 1.f - W.Ground, Free = Air * (1.f - 0.8f * W.Ridden) * BeastManner.Uneven;
	for (int S = 0; S < 2; ++S) { const float Side = S ? -1.f : 1.f; Favour[size_t(S)] += (Bias[size_t(S)] - Side * Turn - Favour[size_t(S)]) * Near(4.f, Dt); Trim[size_t(S)] = Free * (0.035f + 0.045f * Soaring) * (1.f - Load) * Drift(S * 3 + 1, 1.15f / Slow); }
}

// It looks at one thing for a while and then at another. The head goes first and the neck follows; that is StrandBeast's part.
void FBeastLife::Look(float Dt, const FBeastWish& W, float Stride)
{
	const float Free = Sat(1.f - W.Heed) * (1.f - W.Limp) * BeastManner.Gaze; GazeFor -= Dt * Restless;
	if (GazeFor <= 0.f)
	{
		const float Pick = Rand.Next(), Way = Rand.Next() < (GoalYaw > 0.f ? 0.3f : 0.7f) ? 1.f : -1.f; GoalTilt = Between(-0.14f, 0.14f);
		if (Pick < 0.38f) { GoalYaw = Between(-0.08f, 0.08f); GoalPitch = Between(-0.08f, 0.05f); GazeFor = Between(1.2f, 3.4f); }                    // the way it is going
		else if (Pick < 0.72f) { GoalYaw = Way * Between(0.30f, 0.95f); GoalPitch = Between(-0.30f, 0.08f); GazeFor = Between(0.7f, 2.2f); }          // to one side
		else if (Pick < 0.92f) { GoalYaw = Way * Between(0.05f, 0.45f); GoalPitch = Between(-0.55f, -0.25f); GazeFor = Between(0.8f, 2.4f); }         // at the ground below
		else { GoalYaw = Way * Between(0.1f, 0.4f); GoalPitch = Between(0.12f, 0.3f); GoalTilt = Way * Between(0.15f, 0.3f); GazeFor = Between(0.6f, 1.4f); }      // up, head on one side
	}
	const float Calm = Free * (1.f - 0.45f * Stride * W.Ground) * (Habit == EHabit::None || Habit == EHabit::Settle ? 1.f : 0.15f); const float Quick = 7.f / Slow;
	float Side = GoalYaw * Calm, Up = GoalPitch * Calm; if (Habit == EHabit::Scan) { const float T = HabitAt / HabitFor; Side += Free * ScanWay * 0.95f * std::sin(T * Tau * 0.95f) * Bump(T); }
	Yaw = YawAt.To(Side, Quick, Dt) + 0.02f * Calm * Drift(11, 2.1f); Pitch = PitchAt.To(Up, Quick, Dt) + 0.015f * Calm * Drift(12, 1.7f); Tilt = TiltAt.To(GoalTilt * Calm, Quick * 0.8f, Dt);
}

// Legs in the air: drawn back when it is fast, let down when it is slow, never both alike, and now and then one stretches.
void FBeastLife::Hang(float Dt, const FBeastWish& W)
{
	const float Air = (1.f - W.Ground) * BeastManner.Legs, Fast = Sat(W.Vel.Length() / 40.f), Busy = std::max({W.Reach, W.Crouch, W.Ground});
	for (size_t I = 0; I < Legs; ++I)
	{
		FLeg& L = Own[I]; L.Wait -= Dt * Restless; if (L.Wait <= 0.f) { L.Wait = Between(1.4f, 5.f); L.Goal = Between(-1.3f, 0.5f); if (Rand.Next() < 0.42f && L.Kick < 0.f) { L.Kick = 0.f; L.KickFor = Between(0.7f, 1.3f) * Slow; } }
		if (L.Kick >= 0.f) { L.Kick += Dt / L.KickFor; if (L.Kick >= 1.f) L.Kick = -1.f; }
		// the leg on the outside of a turn swings out, the inner one is drawn in
		const float K = L.Kick < 0.f ? 0.f : std::sin(3.1416f * L.Kick), Out = (I & 1 ? -1.f : 1.f) * std::clamp(W.YawRate, -0.8f, 0.8f) * 0.5f;
		Limbs[I].Tuck = Air * (1.f - W.Reach) * L.Tuck.To(std::clamp(L.Goal + 1.1f * (Fast - 0.75f) + Out, -1.5f, 0.35f), 2.4f / Slow, Dt);      // higher than that and the foot would stand above the tail
	 Limbs[I].Kick = Air * K * K * (1.f - Busy);
		Limbs[I].Curl = L.Curl.To(Air * (0.20f + 0.14f * L.Goal + 0.10f * Drift(20 + int(I), 1.9f)) * (1.f - W.Reach) - 0.12f * W.Reach * (1.f - W.Ground) - 0.25f * Limbs[I].Kick, 6.f / Slow, Dt);
	}
}

FBeastLife::FStep FBeastLife::NextStep(size_t Leg, bool bWalking)
{
	const float M = BeastManner.Legs; if (Leg < Stance.size() && !bWalking) return Stance[Leg];
	return {M * Between(-0.016f, 0.020f), M * Between(-0.011f, 0.011f), 1.f + M * Between(-0.22f, 0.38f), 1.f + M * Between(-0.09f, 0.09f)};
}

// Standing: the weight goes from one side to the other, a foot is moved, and every few seconds comes one of its habits.
void FBeastLife::Stand(float Dt, const FBeastWish& W, float Stride)
{
	const float Still = Sat(W.Ground * 4.f - 3.f) * Sat(1.f - 2.f * Stride) * (1.f - Sat(W.Heed * 1.4f)) * (1.f - W.Crouch) * BeastManner.Idle; const bool bStill = Still > 0.25f;
	ShiftFor -= Dt * Restless; if (ShiftFor <= 0.f) { ShiftFor = Between(2.2f, 6.f); GoalLean = (GoalLean > 0.f ? -1.f : 1.f) * Between(0.3f, 1.f); }
	Lean = LeanAt.To(Still * GoalLean * 0.13f, 2.2f / Slow, Dt); Twist = TwistAt.To(Still * (GoalLean * 0.07f + 0.04f * Drift(31, 0.5f)), 1.8f / Slow, Dt);
	if (bStill) { FootFor -= Dt * Restless; if (FootFor <= 0.f && Legs) { FootFor = Between(3.5f, 9.f); FStep& S = Stance[size_t(Rand.Next() * 0.999f * float(Legs))]; const float M = BeastManner.Idle; S = {M * Between(-0.045f, 0.045f), M * Between(-0.012f, 0.022f), Between(0.9f, 1.3f), Between(0.9f, 1.15f)}; } }
	else if (Stride > 0.5f) for (FStep& S : Stance) S = {};
	if (Habit == EHabit::None) { if (bStill && (NextHabit -= Dt * Restless) <= 0.f) { const float P = Rand.Next(); Habit = P < 0.34f ? EHabit::Scan : P < 0.64f ? EHabit::Sniff : P < 0.82f ? EHabit::Shake : EHabit::Settle; HabitAt = 0.f; HabitFor = Slow * (Habit == EHabit::Scan ? Between(3.6f, 5.f) : Habit == EHabit::Sniff ? Between(2.8f, 4.4f) : Habit == EHabit::Shake ? Between(1.1f, 1.5f) : Between(2.f, 3.f)); ScanWay = Rand.Next() < 0.5f ? 1.f : -1.f; } }
	else { HabitAt += Dt * (bStill ? 1.f : 3.f); if (HabitAt >= HabitFor) { Habit = EHabit::None; NextHabit = Between(2.f, 6.f); } }
	const float A = Habit == EHabit::None ? 0.f : Bump(HabitAt / HabitFor) * Still, Snuff = Habit == EHabit::Sniff ? A : 0.f;
	NeckDip = DipAt.To(Snuff * (0.95f + 0.07f * std::sin(Clock * 9.f / Slow)) - (Habit == EHabit::Scan ? 0.95f * A : 0.f), 6.f / Slow, Dt); Sink = SinkAt.To(Habit == EHabit::Settle ? 0.13f * A : 0.05f * Snuff, 6.f / Slow, Dt); Shake = Habit == EHabit::Shake ? A : 0.f; ShakeAt = HabitAt * 17.f / Slow;
}

// Breath. At rest it is slow and deep, after work quick. The fire's own rhythm comes in W.Blast and W.Draw when somebody knows it.
void FBeastLife::Breathe(float Dt, const FBeastWish& W)
{
	const float M = BeastManner.Breath, Work = std::max({W.Beat, Depth, Sat(std::hypot(W.Vel.X, W.Vel.Z) / 18.f) * W.Ground}); Worked += (Work - Worked) * Near(0.25f, Dt); const bool bKnown = W.Blast >= 0.f; const float Fire = Sat(W.Fire), Blast = bKnown ? W.Blast : Fire, Draw = bKnown ? W.Draw : 0.f;
	LungAt = std::fmod(LungAt + Dt * (0.20f + 0.32f * Worked) / Slow, 1.f); Lung = M * (1.f - Fire) * (LungAt < 0.4f ? -std::cos(3.1416f * LungAt / 0.4f) : std::cos(3.1416f * (LungAt - 0.4f) / 0.6f));
	Coil = CoilAt.To(M * (0.55f * std::min(1.2f, Blast) - 0.95f * Draw), bKnown ? 11.f : 5.f, Dt); Heave = HeaveAt.To(M * (Draw - 0.45f * std::min(1.2f, Blast)), 9.f, Dt);
	Tremble = M * std::min(1.2f, Blast) * (0.6f * std::sin(Clock * 31.f / Slow) + 0.4f * std::sin(Clock * 47.f / Slow + 1.f)); Gape = bKnown ? std::max(0.16f * Draw, Blast > 0.f ? 0.42f + 0.5f * std::min(1.f, Blast) : 0.f) : Fire * 0.85f;
}
}
