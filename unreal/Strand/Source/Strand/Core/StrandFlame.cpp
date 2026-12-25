#include "StrandFlame.h"
#include <algorithm>
#include <cmath>

namespace Strand
{
namespace
{
constexpr float AirHeat = 288.f, AirDensity = 1.2f, FourPi = 12.566371f, LongestStep = 1.f / 60.f;
float GasDensity(float Above) { return AirDensity * AirHeat / (AirHeat + Above); }
float GasRadius(float Mass, float Above) { return std::cbrt(3.f * Mass / (FourPi * GasDensity(Above))); }
float Volume(float Radius) { return FourPi / 3.f * Radius * Radius * Radius; }
FVec Facing(const FFlameWorld& World, const FVec& P)      // the way out of the ground
{
	const float E = 0.6f; return FVec{World.Ground(P.X - E, P.Z) - World.Ground(P.X + E, P.Z), 2.f * E, World.Ground(P.X, P.Z - E) - World.Ground(P.X, P.Z + E)}.Unit();
}
}

FVec FFlame::Ball() { FVec V; do V = {Between(-1, 1), Between(-1, 1), Between(-1, 1)}; while (V.Dot(V) > 1.f); return V; }
void FFlame::Reset()
{
	Puffs = {}; Touches.clear(); Smoke.clear(); Rand = FRandom{90210}; Lung = FRandom{4177}; Force = Throat = Blown = Length = Pause = Strength = Phase = Valve = Owed = OwedGas = Clock = 0; SinceTouch = 9; NextFuel = 0; bWasOpen = bLanding = bAlive = false; Land = {}; Flight = 0.5f;
}

// Which way to throw so that the fuel meets a target that moves: try, see how far the throw misses, and correct.
FVec FFlame::Throw(const FVec& Mouth, const FVec& MouthVel, const FVec& Target, const FVec& TargetVel)
{
	const float Far = std::max(1.f, (Target - Mouth).Length()); FVec Point = Target; float T = 0;
	for (int Try = 0; Try < 4; ++Try)
	{
		const FVec Way = (Point - Mouth).Unit(); FVec P = Mouth, V = Way * Tuning.Speed + MouthVel; const float H = std::max(0.005f, Far / Tuning.Speed / 40.f); T = 0;
		// in the eyes of someone who moves with the target
		for (int I = 0; I < 160 && (P - TargetVel * T - Mouth).Dot(Target - Mouth) < Far * Far; ++I) { V = V * (1.f / (1.f + V.Length() * H / Tuning.Carry)); V.Y -= Gravity * H; P = P + V * H; T += H; }
		Point = Point + (Target + TargetVel * T - P);
	}
	Flight = std::clamp(T, 0.12f, Tuning.BurnTime); const FVec Straight = (Target - Mouth).Unit(); const FVec Way = (Point - Mouth).Unit(), Aside = Way - Straight * Way.Dot(Straight); const float Most = Tuning.Lead;
	return Way.Dot(Straight) > std::cos(Most) ? Way : Straight * std::cos(Most) + Aside.Unit() * std::sin(Most);
}

void FFlame::Lungs(bool bBreathing, float Dt)
{
	const auto Smooth = [](float V) { V = std::clamp(V, 0.f, 1.f); return V * V * (3.f - 2.f * V); }; const auto Pick = [this](float A, float B) { return A + (B - A) * Lung.Next(); };
	if (bBreathing && (Valve <= 0.f || Blown > Length + Pause))
	{
		Blown = 0; Length = Pick(Tuning.ShortBreath, Tuning.LongBreath); Pause = Pick(Tuning.ShortPause, Tuning.LongPause); Strength = Pick(Tuning.WeakBreath, Tuning.StrongBreath); Phase = Pick(0.f, 6.2831853f);
	}
	Blown += Dt; Valve = bBreathing ? 1.f : std::max(0.f, Valve - Dt / Tuning.Closing);
	// quickly up, then slowly out, and never steady in between
	const float Waver = 1.f + 0.20f * std::sin(Blown * 9.7f + Phase) + 0.12f * std::sin(Blown * 23.f + Phase * 2.f);
	Force = Valve * Strength * Smooth(Blown / Tuning.Swell) * (1.f - Smooth((Blown - 0.4f * Length) / (0.6f * Length))) * Waver; if (Force < 0.04f) Force = 0.f;
	Throat = Valve * std::clamp((Blown - Length - Pause) / Tuning.Kindling + 1.f, 0.f, 1.f);
}
void FFlame::Spit(const FVec& Mouth, const FVec& MouthVel, const FVec& Way, float Late, const FFlameWorld& World)
{
	FPuff& P = Puffs[NextFuel]; NextFuel = (NextFuel + 1) % Fuel; P = {}; P.bOn = true; P.Seed = Rand.Next(); P.At = Mouth; P.Radius = Between(1.15f, 1.4f) * (0.7f + 0.4f * Force); P.Above = Tuning.FuelTemperature - AirHeat;
	// the throat flutters, and the edge of the stream frays
	const float Pulse = 1.f + 0.05f * std::sin(Clock * 41.f) + 0.03f * std::sin(Clock * 67.f + 1.f); FVec Dir = Way + Ball() * Tuning.Fray + FVec{std::sin(Clock * 13.f), std::sin(Clock * 17.f + 2.f), std::sin(Clock * 11.f + 4.f)} * 0.006f;
	P.Vel = Dir.Unit() * (Tuning.Speed * Pulse * (0.8f + 0.2f * std::min(1.1f, Force))) + MouthVel; if (Late > 0.f) MoveFuel(P, World, Late);
}
FPuff* FFlame::Cloud(const FVec& At, const FVec& Vel, float Radius, float Richness)
{
	FPuff* Best = nullptr; for (size_t I = Fuel; I < Count; ++I) { FPuff& P = Puffs[I]; if (!P.bOn) { Best = &P; break; } if (P.Spent > 0.75f && (!Best || P.Spent > Best->Spent)) Best = &P; }
	if (!Best) return nullptr; FPuff& P = *Best; if (P.bOn) Smoke.push_back(P);
	P = {}; P.bOn = true; P.Seed = Rand.Next(); P.At = At; P.Vel = Vel; P.Radius = Radius; P.Above = Tuning.FlameHeat; P.Mass = GasDensity(P.Above) * Volume(Radius); P.Vapour = P.Rich = P.Mass * Richness; P.Spent = 0.12f; return Best;
}

void FFlame::Strike(FPuff& P, const FVec& Normal)
{
	Touches.push_back({P.At, Normal, P.Vel}); P.bOn = false;
	Land = SinceTouch > 0.4f ? P.At : Land + (P.At - Land) * 0.35f; SinceTouch = 0.f;
	// A stream that strikes a surface turns and runs out along it on all sides, most of it the way it was already going.
	const float Into = std::max(0.f, -P.Vel.Dot(Normal)); const FVec Along = P.Vel + Normal * Into; FVec Out = Ball(); Out = (Out - Normal * Out.Dot(Normal)).Unit();
	const FVec Vel = Along * Between(0.15f, 0.5f) + Out * (Into * Between(0.2f, 0.6f) + Along.Length() * Between(0.f, 0.22f)) + Normal * Between(0.5f, 3.f);
	if (FPuff* G = Cloud(P.At + Normal * 0.6f, Vel, Between(1.5f, 2.6f), Between(9.f, 24.f))) { G->Off = Normal; G->bTouching = true; }
}
void FFlame::MoveFuel(FPuff& P, const FFlameWorld& World, float Dt)
{
	const FVec Was = P.At; P.Age += Dt; const FVec Rel = P.Vel - World.Wind; P.Vel = World.Wind + Rel * (1.f / (1.f + Rel.Length() * Dt / Tuning.Carry)); P.Vel.Y -= Gravity * Dt; P.At = P.At + P.Vel * Dt;
	P.Radius += Tuning.Spread * P.Vel.Length() * Dt * (0.8f + 0.4f * P.Seed) / (1.f + 0.2f * P.Radius); P.Spent = std::max(P.Spent, 0.85f * std::pow(std::min(1.f, P.Age / Tuning.BurnTime), 0.8f));
	float Enter; FVec Normal; if (World.Solid && World.Solid(Was, P.At, Enter, Normal)) { P.At = Was + (P.At - Was) * Enter; Strike(P, Normal); return; }
	if (P.At.Y < World.Ground(P.At.X, P.At.Z))
	{
		FVec Low = P.At, High = Was; for (int I = 0; I < 6; ++I) { const FVec Mid = (Low + High) * 0.5f; (Mid.Y < World.Ground(Mid.X, Mid.Z) ? Low : High) = Mid; }
		P.At = Low; P.At.Y = World.Ground(Low.X, Low.Z); Strike(P, Facing(World, P.At)); return;
	}
	if (P.Age > Tuning.BurnTime) { P.bOn = false; if (FPuff* G = Cloud(P.At, P.Vel * 0.6f, P.Radius * 0.6f, 2.f)) G->Spent = P.Spent; }
}
void FFlame::MoveGas(FPuff& P, const FFlameWorld& World, float Dt)
{
	const FVec Was = P.At; P.Age += Dt; const FVec Rel = P.Vel - World.Wind; const float Lift = Gravity * std::max(0.f, 1.f - GasDensity(P.Above) / AirDensity), Edge = Tuning.Entrain * Rel.Length() + Tuning.Stir * std::sqrt(Lift * P.Radius);
	// The edge draws in air. While there is vapour that air burns and keeps the cloud hot; afterwards it only thins and cools it.
	const float Air = std::min(P.Mass * 1.5f, FourPi * P.Radius * P.Radius * AirDensity * Edge * Dt * (P.bTouching ? 0.6f : 1.f)), Burnt = std::min(Air, P.Vapour);
	const float Heavy = P.Mass + 0.5f * AirDensity * Volume(P.Radius); P.Above = (P.Mass * P.Above + Burnt * Tuning.FlameHeat) / (P.Mass + Air); P.Mass += Air; P.Vapour -= Burnt;
	const float Bright = (P.Above + AirHeat) / 1600.f; P.Above *= std::exp(-0.8f * Bright * Bright * Bright * Dt);      // and it shines its heat away
	const float Density = GasDensity(P.Above); P.Radius = GasRadius(P.Mass, P.Above); const float Heavier = P.Mass + 0.5f * AirDensity * Volume(P.Radius);
	// The air it takes in, and the air it has to push aside, share its momentum. Lighter than air, it is lifted.
	P.Vel = World.Wind + Rel * std::min(1.f, Heavy / Heavier); P.Vel.Y += Gravity * (AirDensity - Density) / (Density + 0.5f * AirDensity) * Dt; P.At = P.At + P.Vel * Dt;
	P.bTouching = false; float Enter; FVec Normal;
	if (World.Solid && World.Solid(Was, P.At, Enter, Normal)) { P.At = Was + (P.At - Was) * std::max(0.f, Enter - 0.01f) + Normal * 0.05f; P.Off = Normal; P.bTouching = true; }
	const float Ground = World.Ground(P.At.X, P.At.Z); if (P.At.Y < Ground + 0.25f * P.Radius) { if (P.At.Y < Ground + 0.1f) P.At.Y = Ground + 0.1f; P.Off = Facing(World, P.At); P.bTouching = true; }
	if (P.bTouching) if (const float Into = P.Vel.Dot(P.Off); Into < 0.f) P.Vel = P.Vel - P.Off * Into;
	const float Glow = std::clamp((P.Above - Tuning.SmokeHeat) / (Tuning.FlameHeat * 0.85f - Tuning.SmokeHeat), 0.f, 1.f);
	const float Used = 1.f - P.Vapour / std::max(1e-6f, P.Rich); P.Spent = std::clamp(std::max(P.Spent, 0.12f + 0.40f * Used + 0.48f * (1.f - Glow)), 0.f, 1.f);      // yellow while it is fed, then red, then dark
	if (P.Above <= Tuning.SmokeHeat) { P.bOn = false; Smoke.push_back(P); }
}

void FFlame::Step(const FFlameWorld& World, const FVec& Mouth, const FVec& MouthVel, const FVec& Target, const FVec& TargetVel, const FVec& Swing, bool bBreathing, float Dt)
{
	Touches.clear(); Smoke.clear(); if (Dt <= 0.f) return; Dt = std::min(Dt, 0.1f);
	const int Parts = std::max(1, int(std::ceil(Dt / LongestStep - 0.01f))); const float H = Dt / float(Parts); if (!bWasOpen && Valve <= 0.f) { WasMouth = Mouth; WasVel = MouthVel; Owed = 0; }
	const FVec Way = bBreathing || Valve > 0.f ? Throw(Mouth, MouthVel, Target, TargetVel + Swing * ((Target - Mouth).Length() * (1.f - Tuning.Hold))) : FVec{0, 0, 1}, From = WasMouth;
	if (Valve > 0.f) for (size_t I = 0; I < Fuel; ++I) if (FPuff& P = Puffs[I]; P.bOn)
	{
		P.At = P.At + Swing * ((P.At - WasMouth).Length() * Tuning.Hold * Dt); P.Vel = P.Vel + (Swing * ((P.Vel - WasVel).Length() * Dt) + MouthVel - WasVel) * Tuning.Hold;
	}
	for (int Part = 0; Part < Parts; ++Part)
	{
		Clock += H; SinceTouch += H; Lungs(bBreathing, H);
		for (size_t I = 0; I < Count; ++I) if (Puffs[I].bOn && (I < Fuel || Puffs[I].Age >= 0.f)) { if (I < Fuel) MoveFuel(Puffs[I], World, H); else MoveGas(Puffs[I], World, H); }
		if (Force > 0.f)      // thrown evenly in time, from where the jaws were at that moment, whatever the frame rate
		{
			// at full force as many as there are places for while they cross to the target
			const float Cross = Tuning.Carry / Tuning.Speed * (std::exp((Target - Mouth).Length() / Tuning.Carry) - 1.f), Rate = std::min(0.92f * float(Fuel) / std::clamp(1.25f * Cross, 0.12f, Tuning.BurnTime), 170.f) * std::min(1.f, 0.65f + 0.35f * Force); Owed += Rate * H;
			for (; Owed >= 1.f; Owed -= 1.f) { const float Late = std::min(H, (Owed - 1.f) / Rate), Q = (float(Part + 1) * H - Late) / Dt; Spit(From + (Mouth - From) * Q, MouthVel, Way, Late, World); }
		}
		for (OwedGas += Tuning.Shed * H; OwedGas >= 1.f; OwedGas -= 1.f)
		{
			int Live = 0; for (size_t I = 0; I < Fuel; ++I) Live += Puffs[I].bOn;
			if (Live) { int Pick = int(Rand.Next() * float(Live)); for (size_t I = 0; I < Fuel; ++I) if (Puffs[I].bOn && Pick-- <= 0) { const FPuff P = Puffs[I]; FVec At = P.At + Ball() * P.Radius * 0.6f; At.Y = std::max(At.Y, World.Ground(At.X, At.Z) + 0.1f); float Enter; FVec Normal; if (World.Solid && World.Solid(P.At, At, Enter, Normal)) At = P.At; if (Rand.Next() < P.Age * 5.f) if (FPuff* G = Cloud(At, P.Vel * Between(0.6f, 0.92f) + Ball() * 5.f, P.Radius * Between(0.6f, 0.9f), Between(3.f, 9.f))) G->Spent = std::max(G->Spent, 0.6f * P.Spent); break; } }
		}
	}
	WasMouth = Mouth; WasVel = MouthVel; bWasOpen = bBreathing; bLanding = SinceTouch < 0.12f; bAlive = false; for (const FPuff& P : Puffs) bAlive |= P.bOn;
}

void FFlame::Merge(std::vector<FHotSpot>& Spots, const FHotSpot& One, float Near)
{
	for (FHotSpot& S : Spots)
	{
		const float Far = (S.At - One.At).Length(); if (Far > Near) continue;
		const float A = S.Flux * S.Radius * S.Radius, B = One.Flux * One.Radius * One.Radius, Q = B / std::max(1e-6f, A + B); S.Radius = std::max({S.Radius, One.Radius, 0.5f * (S.Radius + One.Radius + Far)}); S.At = S.At + (One.At - S.At) * Q; S.Flux = std::max(S.Flux, One.Flux); return;
	}
	Spots.push_back(One);
}
void FFlame::Heat(std::vector<FHotSpot>& Out) const
{
	std::vector<FHotSpot> Mine;
	for (size_t I = Fuel; I < Count; ++I)
	{
		const FPuff& P = Puffs[I]; if (!P.bOn || !P.bTouching) continue; const float T = P.Above + AirHeat, Thick = 0.5f * (1.f - std::exp(-0.55f * P.Radius));      // half of what a black body of that heat would give: the flame is ragged
		const float Shine = Thick * 5.67e-11f * T * T * T * T, Wash = 0.0011f * P.Above * std::min(40.f, 8.f + (P.Vel).Length());      // kW: what it radiates, and what the moving gas hands over by touch
		const float Down = std::max(0.f, (P.At - P.Off * (P.Radius * 0.25f)).Y); Merge(Mine, {{P.At.X - P.Off.X * P.Radius * 0.25f, Down, P.At.Z - P.Off.Z * P.Radius * 0.25f}, P.Radius, Shine + Wash}, 3.f);
	}
	Out.insert(Out.end(), Mine.begin(), Mine.end());
}
}
