// What keeps a dragon from moving like a machine, as plain C++17. StrandBeast.cpp makes the body swing with weight; this decides the small things
// an animal does without being asked: how long and deep the next wingbeat is and when to hold the wings out and soar, where it looks, how each leg
// hangs, when it shifts its weight, sniffs the ground or shakes its head, how it breathes, and how a footfall or a breath of fire runs through it.
//
// It only ever adds to the body. It never steers, and nothing here changes where the dragon goes or whom it hurts by itself. No two wingbeats or
// steps are alike, two dragons never fall into step, and the same seed gives the same movement again. Every number to tune is in FBeastManner.
#pragma once
#include "StrandHeroes.h"
#include <array>
#include <cmath>

namespace Strand
{
struct FBeastWish;

// how much of each. 1 is as made and 0 turns it off, unless it says otherwise. Shared by all dragons; each then has its own temper on top, from its seed and size
struct FBeastManner
{
	float Soar = 1.f;          // how long it holds its wings out between bouts of beating when it needs no height or speed. 0: beats all the time
	float Uneven = 1.f;        // how much one wingbeat differs from the next, and the outer wing from the inner one in a turn
	float Wave = 1.f;          // the trunk bending with each stroke: chest first, then hips, then tail
	float Legs = 1.f;          // how much the legs shift, kick and tuck in the air, and how much one step differs from another
	float Gaze = 1.f;          // looking about
	float Idle = 1.f;          // shifting its weight, sniffing, shaking its head, moving a foot while it stands
	float Ripple = 1.f;        // a footfall running up through shoulders and neck
	float Breath = 1.f;        // breathing, and the body's part in breathing fire
};
extern FBeastManner BeastManner;

enum class EHabit : uint8_t { None, Scan, Sniff, Shake, Settle };      // Scan: head up, looking over the field. Settle: sinks a little and comes up again

class FBeastLife
{
public:
	struct FFollow      // comes to a goal without overshooting, at any frame rate
	{
		float X = 0, V = 0;
		float To(float Goal, float Rate, float Dt) { const float D = X - Goal, E = std::exp(-Rate * Dt), T = (V + Rate * D) * Dt; X = Goal + (D + T) * E; V = (V - Rate * T) * E; return X; }
	};
	struct FLimb { float Tuck = 0, Kick = 0, Curl = 0; };      // Tuck: -1 hanging, 1 drawn back along the tail. Kick: 0 to 1, stretched forward for a moment. Curl: claws closing
	struct FStep { float Along = 0, Aside = 0, High = 1, Long = 1; };      // how the next step of a foot differs: shifts in lengths of the dragon, and factors

	void Reset(uint32_t Seed, float Length, size_t Legs);
	void Step(float Dt, const FBeastWish& Wish, float Load, float Stride);      // Load: how hard a turn presses. Stride: 1 walking, 0 standing
	void Footfall(float Weight) { Rung[0].V -= 2.4f * Weight; }
	FStep NextStep(size_t Leg, bool bWalking);

	// wings
	float Row = 0;                         // how far through a wingbeat, 0 at the top, about 0.5 at the bottom. Stands still while it soars
	float Depth = 0;                       // how deep it wants to beat, 0 to 1
	bool bSoaring = false; float Soaring = 0;
	std::array<float, 2> Favour{}, Trim{};      // left and right: a part added to that wing's stroke, and an angle it is held higher by
	// gaze, radians on top of where it was told to look
	float Yaw = 0, Pitch = 0, Tilt = 0;
	// standing
	float Lean = 0, Sink = 0, Twist = 0, NeckDip = 0, Shake = 0, ShakeAt = 0; EHabit Habit = EHabit::None;      // Lean and Sink in parts of its height
	// breathing. Lung: -1 out, 1 in. Coil, Heave and Tremble are the fire's: neck back and forward, chest up, and the shudder of a blast
	float Lung = 0, Coil = 0, Heave = 0, Tremble = 0, Gape = 0;
	std::array<FLimb, 4> Limbs;
	std::array<FFollow, 6> Rung;           // a jolt from the feet as it runs from the chest [1] to the head [5]
	std::array<FStep, 4> Stance;           // where it now likes each foot while it stands
	float Drift(int Which, float Rate) const { const float A = float(Which) * 2.399f + Temper * 9.f; return 0.62f * std::sin(Clock * Rate + A) + 0.38f * std::sin(Clock * Rate * 1.731f + A * 2.3f); }      // -1 to 1, slow and never quite repeating

private:
	struct FLeg { FFollow Tuck, Curl; float Goal = 0, Wait = 0, Kick = -1, KickFor = 1; };
	float Between(float A, float B) { return A + (B - A) * Rand.Next(); }
	void Wings(float Dt, const FBeastWish& W, float Load); void Look(float Dt, const FBeastWish& W, float Stride); void Hang(float Dt, const FBeastWish& W); void Stand(float Dt, const FBeastWish& W, float Stride); void Breathe(float Dt, const FBeastWish& W);
	FRandom Rand{1}; std::array<FLeg, 4> Own; size_t Legs = 0; FFollow DepthAt, YawAt, PitchAt, TiltAt, LeanAt, SinkAt, TwistAt, DipAt, CoilAt, HeaveAt;
	float Clock = 0, Temper = 0, Slow = 1, Tempo = 1, Restless = 1, BeatRate = 1, BeatDepth = 1, Pace = 1, SoarFor = 0, GazeFor = 0, GoalYaw = 0, GoalPitch = 0, GoalTilt = 0, ShiftFor = 0, GoalLean = 0, HabitFor = 0, HabitAt = 0, NextHabit = 0, ScanWay = 1, FootFor = 0, LungAt = 0, Worked = 0; int Beats = 3; std::array<float, 2> Bias{};
};
}
