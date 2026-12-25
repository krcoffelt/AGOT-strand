// The physics of dragonfire without Unreal. From unreal/Strand:
//   g++ -std=c++17 -O2 -ISource/Strand/Core Tests/flame_test.cpp Source/Strand/Core/*.cpp -o /tmp/flame && /tmp/flame
#include "StrandFx.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
using namespace Strand;
static int Bad = 0; static void Check(bool b, const char* What, double V) { std::printf("%s  %-70s %.3f\n", b ? "ok  " : "FAIL", What, V); Bad += !b; }

// A dragon that hangs still or flies level over flat ground and breathes at a fixed angle.
struct FRun { float FirstTouch = -1, Miss = 0, Lowest = 1e9f, Rise = 0, LastTouch = -1, Flux = 0, Wide = 0, Patches = 0, Smoke = 0; int Touches = 0; bool bSound = true; };
static FRun Fly(float High, float Down, float Speed, float Seconds, float Dt, float WallAt = 0, FVec Wind = {}, float Side = 0)
{
	FFlame F; FFlameWorld W; W.Ground = [](float, float) { return 0.f; }; W.Wind = Wind;
	if (WallAt > 0) W.Solid = [WallAt](const FVec& A, const FVec& E, float& K, FVec& N) { if (A.Z > WallAt || E.Z <= WallAt) return false; K = (WallAt - A.Z) / (E.Z - A.Z); N = {0, 0, -1}; return A.Y + (E.Y - A.Y) * K < 60.f; };
	FRun R; const FVec Aim = Heading(0, -Down), Vel{Side, 0, Speed}; FVec M{0, High, 0}; const float Reach = std::min(95.f, High / std::sin(Down)); double Sum = 0; int Counted = 0;
	for (float T = 0; T < Seconds + 4.f; T += Dt)
	{
		M = M + Vel * Dt; const FVec Hit = M + Aim * Reach; F.Step(W, M, Vel, Hit, Vel, {}, T < Seconds, Dt);
		for (const FFlameTouch& C : F.Touches)
		{
			if (R.FirstTouch < 0) R.FirstTouch = T; R.LastTouch = T; ++R.Touches; const FVec Off = C.At - Hit; if (T > 1.6f && T < Seconds) { Sum += Off.Length(); ++Counted; }
		}
		std::vector<FHotSpot> Hot; F.Heat(Hot); R.Patches = std::max(R.Patches, float(Hot.size())); for (const FHotSpot& S : Hot) if (T > 1.6f && T < Seconds) { R.Flux = std::max(R.Flux, S.Flux); R.Wide = std::max(R.Wide, S.Radius); }
		R.Smoke += float(F.Smoke.size());
		for (size_t I = 0; I < FFlame::Count; ++I) if (const FPuff& P = F.Puffs[I]; P.bOn)
		{
			R.bSound &= std::isfinite(P.At.Length() + P.Vel.Length() + P.Radius + P.Above) && P.Radius < 20.f && P.Vel.Length() < 400.f; R.Lowest = std::min(R.Lowest, P.At.Y); if (WallAt > 0) R.Rise = std::max(R.Rise, P.At.Z); else if (I >= FFlame::Fuel && std::fabs(P.At.Z - M.Z - Reach * std::cos(Down)) < 8.f) R.Rise = std::max(R.Rise, P.At.Y);
		}
	}
	R.Miss = Counted ? float(Sum / Counted) : 999.f; if (F.bAlive) { std::printf("still alight\n"); R.bSound = false; } return R;
}
int main()
{
	// It lands where the rules of the battle say it does, but not at once.
	const FRun Near = Fly(15, 0.5f, 0, 4, 1 / 60.f), Far = Fly(38, 0.45f, 0, 4, 1 / 60.f), Pass = Fly(25, 0.45f, 38, 4, 1 / 60.f), Slip = Fly(25, 0.45f, 20, 4, 1 / 60.f, 0, {}, 25);
	Check(Near.Miss < 2.5f, "31 m from the jaws: mean distance from the target, metres", Near.Miss); Check(Far.Miss < 5.f, "87 m: the same", Far.Miss); Check(Pass.Miss < 4.f, "flying ahead at 38 m/s: the same", Pass.Miss); Check(Slip.Miss < 4.f, "and sideways at 25 m/s", Slip.Miss);
	Check(Near.FirstTouch > 0.25f && Near.FirstTouch < 0.6f, "the fire needs time to cross 31 m, seconds", Near.FirstTouch); Check(Far.FirstTouch > 0.7f && Far.FirstTouch < 1.4f, "and longer to cross 87 m", Far.FirstTouch);
	Check(Far.LastTouch > 4.5f && Far.LastTouch < 5.6f, "what was already thrown still lands after the breath stops at 4", Far.LastTouch);
	// hot gas rises, cools and turns to smoke
	Check(Near.Rise > 5.f && Near.Rise < 20.f, "where it lands the flames stand, metres high", Near.Rise); Check(Near.Smoke > 60.f, "clouds that end as smoke", Near.Smoke); Check(Near.Lowest > -0.01f && Far.Lowest > -0.01f, "nothing goes under the ground, lowest", std::min(Near.Lowest, Far.Lowest));
	// heat on the ground, in the units the damage rules take
	Check(Near.Flux > 100.f && Near.Flux < 300.f, "heat where it lands, kW a square metre", Near.Flux); Check(Far.Flux > 100.f && Far.Flux < 300.f, "and at 87 m", Far.Flux); Check(Near.Patches <= 24.f, "patches at once", Near.Patches); Check(Near.Wide > 1.5f && Near.Wide < 9.f, "widest patch, metres", Near.Wide);
	// a wall stops it
	const FRun Wall = Fly(15, 0.2f, 0, 3, 1 / 60.f, 30); Check(Wall.Rise < 30.01f, "a wall at 30 m: the farthest any of it gets", Wall.Rise); Check(Wall.Touches > 100, "and all of it strikes there", Wall.Touches);
	// it comes in breaths, and no two are alike
	{
		FFlame F; FFlameWorld W; W.Ground = [](float, float) { return 0.f; }; const FVec M{0, 15, 0}, Hit = M + Heading(0, -0.5f) * 31.3f; std::vector<float> Tops; float Top = 0, Idle = 0, Longest = 0, Hot = 0, Cool = 1e9f;
		for (int I = 0; I < 20 * 60; ++I)
		{
			F.Step(W, M, {}, Hit, {}, {}, true, 1 / 60.f); if (F.Force > 0.f) { Top = std::max(Top, F.Force); Idle = 0; } else { Idle += 1 / 60.f; Longest = std::max(Longest, Idle); if (Top > 0.f) { Tops.push_back(Top); Top = 0; } }
			std::vector<FHotSpot> Now; F.Heat(Now); float Sum = 0; for (const FHotSpot& S : Now) Sum += S.Flux * S.Radius * S.Radius; if (I > 120) { Hot = std::max(Hot, Sum); Cool = std::min(Cool, Sum); }
		}
		Check(Tops.size() >= 7 && Tops.size() <= 14, "breaths in 20 seconds", double(Tops.size())); const auto [Lo, Hi] = std::minmax_element(Tops.begin(), Tops.end()); Check(*Hi - *Lo > 0.2f && *Lo > 0.4f, "difference between the strongest and the weakest", *Hi - *Lo);
		Check(Longest > 0.25f && Longest < 1.1f, "longest pause, seconds", Longest); Check(Cool < 0.35f * Hot, "heat on the ground at its least, as a part of its most", Cool / Hot);
	}
	// it does not depend on the frame rate
	for (float Rate : {30.f, 144.f, 11.f}) { const FRun R = Fly(25, 0.45f, 38, 4, 1 / Rate); Check(std::fabs(R.FirstTouch - Pass.FirstTouch) < 0.03f + 1.1f / Rate && std::fabs(float(R.Touches) / float(Pass.Touches) - 1.f) < 0.08f, "the same at another frame rate, first touch", R.FirstTouch); Check(R.bSound, "and sound, frames a second", Rate); }
	Check(Near.bSound && Far.bSound && Pass.bSound && Slip.bSound && Wall.bSound, "every number stays sane and every fire ends", 1);
	Check(Fly(25, 0.45f, 0, 4, 1 / 60.f, 0, {12, 0, 0}).Miss < 7.f, "a gale moves it but does not take it away, metres", Fly(25, 0.45f, 0, 4, 1 / 60.f, 0, {12, 0, 0}).Miss);

	// in the battle: a pass over the field, then a house in the way
	FBattle B(7, 0.06f); FDragon D[2]{FDragon(0), FDragon(1)}; const FDragon* P[2] = {&D[0], &D[1]}; FFx F; const float X = 60, Z = -90;
	D[1].Pos = {X, HeightAt(X, Z) + 30, Z}; D[1].Yaw = -1.5708f; D[1].Speed = 38; float Jet = 0, Bed = 0, Most = 0; double Ms = 0; int N = 0; float Off = 0;
	for (int I = 0; I < 420; ++I)
	{
		D[1].Aim = Heading(D[1].Yaw, -0.45f); D[1].Fly(B, 1 / 60.f, -1.5708f, 0, 0.6f, I > 20 && I < 200, false); const auto T0 = std::chrono::steady_clock::now(); F.Step(B, P, {0, 60, 0}, {0, 0, 1}, 1 / 60.f); Ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count(); ++N; for (auto& New : F.New) New.clear(); F.Marks.clear();
		if (I > 120 && I < 200 && F.Jets[1].Flame.bLanding) Off = std::max(Off, (F.Jets[1].Flame.Land - D[1].Hit).Length());
		for (const FHotSpot& S : F.Hot) { if (I < 200) Jet = std::max(Jet, S.Flux); else if (I > 380) Bed = std::max(Bed, S.Flux); } Most = std::max(Most, float(F.Hot.size()));
	}
	Check(Off < 9.f, "in the battle: farthest from where the rules burn, metres", Off); Check(Jet > 100.f && Jet < 300.f, "FFx::Hot under the jet", Jet); Check(Bed > 25.f && Bed <= 60.f, "and from the burning ground afterwards", Bed); Check(Most < 90.f, "patches at once", Most); Check(Ms / N < 0.3, "ms a frame", Ms / N);

	// the hardest turn that a rider still aims in, over the same ground
	{
		FFx G; FDragon A[2]{FDragon(0), FDragon(1)}; const FDragon* R[2] = {&A[0], &A[1]}; A[1].Pos = {X, HeightAt(X, Z) + 20, Z}; A[1].Speed = 34; float Wide = 0;
		for (int I = 0; I < 200; ++I) { A[1].Aim = Heading(A[1].Yaw, -0.45f); A[1].Fly(B, 1 / 60.f, A[1].Yaw + 0.5f, 0, 0.5f, I > 20, false); G.Step(B, R, {0, 60, 0}, {0, 0, 1}, 1 / 60.f); for (auto& New : G.New) New.clear(); G.Marks.clear(); if (const FFlame& U = G.Jets[1].Flame; U.bLanding && U.Blown > 0.95f && U.Force > 0.3f) Wide = std::max(Wide, (G.Jets[1].Flame.Land - A[1].Hit).Length()); }
		Check(Wide < 30.f, "turning at 50 degrees a second at full reach: the same", Wide);
	}

	FFx T; FDragon E[2]{FDragon(0), FDragon(1)}; const FDragon* Q[2] = {&E[0], &E[1]}; const FVec Home{X - 40, HeightAt(X - 40, Z), Z}; T.Town.Build({FHouse{Home, 5.5f, 4, 0.4f, 5, 9}}); float Through = 0, When = -1;
	E[1].Pos = {X, Home.Y + 12, Z}; E[1].Yaw = -1.5708f; for (int I = 0; I < 120; ++I) { E[1].bBreathing = E[1].bScorching = true; E[1].Vel = {}; E[1].Aim = (Home + FVec{0, 4, 0} - E[1].Mouth()).Unit(); E[1].Hit = Home; T.Step(B, Q, {0, 60, 0}, {0, 0, 1}, 1 / 60.f); for (auto& New : T.New) New.clear(); for (const FPuff& U : T.Jets[1].Flame.Puffs) if (U.bOn) { const FVec V = U.At - Home; if (std::hypot(V.X, V.Z) < 3.2f && V.Y < 4.5f) ++Through; } if (When < 0 && T.Town.Alight) When = float(I) / 60.f; }
	Check(Through == 0, "a house stops the fire: puffs inside it", Through); Check(When > 0.1f && When < 0.8f, "and catches when the fire gets there, seconds", When);
	return Bad;
}
