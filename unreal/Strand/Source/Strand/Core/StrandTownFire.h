// Which houses of the town are on fire, as plain C++17 with no engine types. The town stands unharmed at first. Each line the defenders lose
// sets more of it alight, nearest first, and a dragon that breathes on the roofs lights them at once. StrandFx draws the flames and the smoke. A house keeps burning until the battle ends.
#pragma once
#include "StrandHeroes.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace Strand
{
struct FHouse
{
	FVec At;                                      // the middle of its floor, metres
	float HalfX = 5.5f, HalfZ = 4, Yaw = 0;       // half its length and width; at yaw 0 the ridge runs along x
	float Eaves = 5, Ridge = 9;                   // heights above At
	FVec Out(float Along, float Up, float Across) const { const float S = std::sin(Yaw), C = std::cos(Yaw); return At + FVec{Along * C + Across * S, Up, Across * C - Along * S}; }
};
class FTownFire
{
public:
	static constexpr int Later = 28, Most = 40;      // the most that catch from the battle alone, and with dragonfire
	std::vector<FHouse> Houses; std::vector<float> Fire;         // for each house: 0 not alight, up to 1 fully ablaze
	int Alight = 0;
	FVec Air{2.3f, 0, -1.1f}; float Rain = 0;      // the wind, metres a second, and how hard it rains, 0 to 1. A new battle leaves both as they are

	void Build(std::vector<FHouse> In) { Houses = std::move(In); Reset(); }
	void Reset() { Fire.assign(Houses.size(), 0.f); Alight = Goal = 0; Clock = 0; Rand = FRandom{733}; }
	// the fighting has reached this spot: roofs near it catch one after another until this many burn in all. A smaller number than before changes nothing.
	void Reach(const FVec& At, int Roofs) { if (Roofs <= Goal) return; Goal = std::min(Roofs, Later); Front = At; Clock = 0; }
	// dragonfire is washing over this spot
	void Scorch(const FVec& At, float Radius) { for (size_t I = 0; I < Houses.size(); ++I) if (std::hypot(Houses[I].At.X - At.X, Houses[I].At.Z - At.Z) < Radius + Houses[I].HalfZ && At.Y < Houses[I].At.Y + Houses[I].Ridge + Radius) Light(int(I)); }
	void Step(float Dt)
	{
		Clock -= Dt; if (Alight < Goal && Clock <= 0.f) { Clock = (2.f + 5.f * Rand.Next()) * (1.f + 1.5f * std::clamp(Rain, 0.f, 1.f)); if (const int H = Next(); H >= 0) Light(H); }
		for (float& F : Fire) if (F > 0.f) F = std::min(1.f, F + Dt / 14.f);
	}
private:
	void Light(int I) { if (Fire[size_t(I)] > 0.f || Alight >= Most) return; Fire[size_t(I)] = 0.05f; ++Alight; }
	// how much sparks from the burning houses reach this one, 0 to 1: most close behind one of them, straight downwind
	float Sparked(const FHouse& H, const FVec& Way) const
	{
		float Spark = 0; for (size_t J = 0; J < Houses.size(); ++J) if (Fire[J] > 0.f) { const float X = H.At.X - Houses[J].At.X, Z = H.At.Z - Houses[J].At.Z, Far = std::hypot(X, Z); if (Far > 0.1f && Far < 70.f) Spark = std::max(Spark, (X * Way.X + Z * Way.Z) / Far * (1.f - Far / 70.f)); }
		return Spark;
	}
	// the next to catch: near the fighting, but not strictly in order, so that the fires stand in loose groups. A wind stronger than the usual breeze carries them downwind, fully so at 12 metres a second
	int Next()
	{
		int Best = -1; float Least = 1e9f; const float Blow = std::hypot(Air.X, Air.Z), Breeze = std::hypot(2.3f, 1.1f), Push = std::clamp((Blow - Breeze) / (12.f - Breeze), 0.f, 1.f); const FVec Way = Push > 0.f ? FVec{Air.X / Blow, 0, Air.Z / Blow} : FVec{};
		for (size_t I = 0; I < Houses.size(); ++I) { const float Far = std::hypot(Houses[I].At.X - Front.X, Houses[I].At.Z - Front.Z) + 45.f * Rand.Next() - (Push > 0.f && Fire[I] <= 0.f ? 110.f * Push * Sparked(Houses[I], Way) : 0.f); if (Fire[I] <= 0.f && Far < Least) { Least = Far; Best = int(I); } }
		return Best;
	}
	int Goal = 0; FVec Front; float Clock = 0; FRandom Rand{733};
};
}
