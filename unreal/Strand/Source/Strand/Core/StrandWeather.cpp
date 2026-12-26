#include "StrandWeather.h"
#include "StrandFx.h"
#include <algorithm>
#include <cmath>

namespace Strand
{
namespace
{
constexpr float Pi = 3.14159265f, TwoPi = 2.f * Pi;
float Ramp(float A, float B, float V) { const float T = std::clamp((V - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Mix(float A, float B, float T) { return A + (B - A) * T; }
float Hump(float T, float Width) { return std::exp(-T * T / (Width * Width)); }
}

// ---------------------------------------------------------------- the sky
float FWeather::Next() { Dice ^= Dice << 13; Dice ^= Dice >> 17; Dice ^= Dice << 5; return float(Dice >> 8) * (1.f / 16777216.f); }

void FWeather::Reset(uint32_t InSeed, EWeather InKind)
{
	Is = InKind; Dice = InSeed * 2654435761u ^ 0x9E3779B9u; if (!Dice) Dice = 1; for (int I = 0; I < 8; ++I) Next();
	for (float& P : Phase) P = Between(0.f, TwoPi);
	Turn = Between(260.f, 620.f); Veer = Between(0.8f, 1.5f) * (Next() < 0.5f ? -1.f : 1.f); bBreaks = Next() < 0.5f; Peak = bBreaks ? Between(0.35f, 0.95f) : 0.f; Lasts = Between(170.f, 380.f);
	Clock = 0; Ticks = 0; Was = Sky(0); Was.Soak = Is == EWeather::Wet ? 0.85f : Is == EWeather::Storm ? 1.f : 0.f; Was.Travel = 0; Will = Was; Now = Was;
	Wakes = {}; NextWake = 0; WasFlap = Owed = {}; OwedDrops = 0; Step(0);
}
// Everything but what adds up over time, straight from the clock. Story: light airs first; the wind drops, then shifts and freshens within a minute,
// and behind that shift it either rains or only blows.
FSky FWeather::Sky(float T) const
{
	const auto Slow = [&](int K, float Seconds) { return std::sin(TwoPi * T / Seconds + Phase[size_t(K)]) - std::sin(Phase[size_t(K)]); };      // 0 at the start, so that a battle opens in the air it was made for
	FSky S; const float Home = std::atan2(MadeFor.X, MadeFor.Z);
	switch (Is)
	{
	case EWeather::Dry: S.Toward = Home; S.Speed = 2.55f; S.Gust = 0.2f; S.Cover = 0.2f; return S;
	case EWeather::Wet: S.Toward = Home + 0.12f * Slow(0, 310.f); S.Speed = 4.5f + 0.7f * Slow(1, 170.f); S.Gust = 0.3f; S.Cover = 0.85f; S.Rain = std::clamp(0.6f + 0.12f * Slow(2, 97.f), 0.35f, 0.85f); return S;
	case EWeather::Storm: S.Toward = Home + 0.2f * Slow(0, 240.f); S.Speed = 10.5f + 1.2f * Slow(1, 130.f); S.Gust = 0.42f; S.Cover = 1.f; S.Rain = std::clamp(0.95f + 0.08f * Slow(2, 80.f), 0.75f, 1.f); return S;
	default: break;
	}
	const float Come = Ramp(-20.f, 25.f, T - Turn), Past = std::max(0.f, T - Turn);
	S.Toward = Home + 0.16f * Slow(0, 540.f) + 0.07f * Slow(1, 210.f) + Veer * Come;
	const float Blow = Mix(4.4f, 6.f, Peak), Squall = (4.2f + 2.6f * Peak) * std::exp(-Past / 85.f);
	S.Speed = std::max(0.8f, (2.55f + 0.45f * Slow(2, 390.f)) * (1.f - 0.45f * Hump(T - Turn + 35.f, 30.f)) * (1.f - Come) + (Blow + Squall + 0.5f * Slow(3, 260.f)) * Come);
	S.Gust = Mix(0.2f, 0.34f, Come); const float Gone = Ramp(Turn + Lasts, Turn + Lasts + 150.f, T);
	S.Cover = std::clamp(0.25f + 0.08f * Slow(4, 610.f) + (bBreaks ? 0.7f : 0.35f) * Ramp(-150.f, 15.f, T - Turn) * (1.f - 0.65f * Gone), 0.f, 1.f);
	S.Rain = Peak * Ramp(12.f, 75.f, T - Turn) * (1.f - Ramp(Turn + Lasts - 60.f, Turn + Lasts + 40.f, T)) * (1.f + 0.18f * std::sin(TwoPi * T / 47.f + Phase[5])); S.Rain = std::clamp(S.Rain, 0.f, 1.f); return S;
}
void FWeather::Step(float Time)
{
	Clock = std::max(Clock, Time);
	while (float(Ticks) * Tick <= Clock)
	{
		Was = Will; ++Ticks; Will = Sky(float(Ticks) * Tick);
		Will.Soak = std::clamp(Was.Soak + Tick * (Was.Rain * (1.f - Was.Soak) / 45.f - (1.f - std::min(1.f, 4.f * Was.Rain)) * Was.Soak / 420.f * (1.f + Was.Speed / 8.f)), 0.f, 1.f);
		Will.Travel = Was.Travel + double(Tick * 0.5f * (Was.Speed + Will.Speed));
	}
	const float Q = std::clamp(Clock / Tick - float(Ticks - 1), 0.f, 1.f);
	Now.Speed = Mix(Was.Speed, Will.Speed, Q); Now.Gust = Mix(Was.Gust, Will.Gust, Q); Now.Toward = Mix(Was.Toward, Will.Toward, Q); Now.Cover = Mix(Was.Cover, Will.Cover, Q); Now.Rain = Mix(Was.Rain, Will.Rain, Q); Now.Soak = Mix(Was.Soak, Will.Soak, Q); Now.Travel = Was.Travel + (Will.Travel - Was.Travel) * double(Q);
	Ahead = {std::sin(Now.Toward), 0, std::cos(Now.Toward)}; Across = {Ahead.Z, 0, -Ahead.X}; Mean = Ahead * Now.Speed;
}
// Long swells and shorter puffs that ride down the wind at its own speed, broader across it than along it. Word for word GUST in strand_weather.py.
float FWeather::Gust(float X, float Z) const
{
	const float A = X * Ahead.X + Z * Ahead.Z, C = X * Across.X + Z * Across.Z, B = float(std::fmod(Now.Travel, 6283.18530718));      // each wave below repeats after 2000 pi metres
	return 0.5f * std::sin(0.031f * (A - B) + 1.3f * std::sin(0.011f * C)) + 0.3f * std::sin(0.083f * (A - B) + 0.029f * C + 2.f) + 0.2f * std::sin(0.197f * (A - B) - 0.071f * C + 4.f);
}

// ---------------------------------------------------------------- the town
// The wind has to go round what is solid. For a wind along x and one along z this finds the smallest change that lets no air through a wall and loses
// none anywhere, which is what makes it run down a street and pile up in front of a gate. Any other wind is a mixture of the two. Close behind a
// wall the air is still; that is not in the sum, so it is traced separately: a wall of height H shelters about 5 H of ground.
void FWeather::Survey()
{
	const size_t N = size_t(NX * NZ); Solid.assign(N, 0); std::vector<float> Top(N), Floor(N);
	const auto Id = [](int I, int J) { return size_t(J * NX + I); };
	for (int J = 0; J < NZ; ++J) for (int I = 0; I < NX; ++I)
	{
		const float X = (float(I) + 0.5f) * Cell - Town::ReachX, Z = (float(J) + 0.5f) * Cell + Town::NearZ, G = HeightAt(X, Z), High = G + 60.f; float K;
		Floor[Id(I, J)] = G; Top[Id(I, J)] = Town::Blocks(X, High, Z, 0, -60.f, 0, 15u, K) && K <= 1.f ? High - 60.f * std::max(0.f, K) : G;      // 15: with every gate open
		Solid[Id(I, J)] = Top[Id(I, J)] > G + 2.2f;
	}
	Flow.assign(N, {}); std::vector<float> P(N);
	for (int Axis = 0; Axis < 2; ++Axis)
	{
		const float WX = Axis == 0 ? 1.f : 0.f, WZ = 1.f - WX; std::fill(P.begin(), P.end(), 0.f);
		// what goes through a side of a cell: nothing next to something solid, else the wind and the push of the pressure
		const auto Open = [&](int I, int J, int DI, int DJ) { const int A = I + DI, B = J + DJ; return A < 0 || B < 0 || A >= NX || B >= NZ || !Solid[Id(A, B)]; };
		const auto Push = [&](int I, int J) { return I < 0 || J < 0 || I >= NX || J >= NZ ? 0.f : P[Id(I, J)]; };
		for (int Round = 0; Round < 260; ++Round) for (int Half = 0; Half < 2; ++Half) for (int J = 0; J < NZ; ++J) for (int I = (J + Half) & 1; I < NX; I += 2)
		{
			if (Solid[Id(I, J)]) continue;
			float Sum = 0, Sides = 0, Net = 0;
			if (Open(I, J, 1, 0)) { Sum += Push(I + 1, J); ++Sides; Net += WX; } if (Open(I, J, -1, 0)) { Sum += Push(I - 1, J); ++Sides; Net -= WX; }
			if (Open(I, J, 0, 1)) { Sum += Push(I, J + 1); ++Sides; Net += WZ; } if (Open(I, J, 0, -1)) { Sum += Push(I, J - 1); ++Sides; Net -= WZ; }
			if (Sides > 0.f) { float& Q = P[Id(I, J)]; Q += 1.9f * ((Sum + Net) / Sides - Q); }
		}
		for (int J = 0; J < NZ; ++J) for (int I = 0; I < NX; ++I)
		{
			float X = 0, Z = 0;
			if (!Solid[Id(I, J)])
			{
				const float Q = P[Id(I, J)]; if (Open(I, J, 1, 0)) X += 0.5f * (WX + Push(I + 1, J) - Q); if (Open(I, J, -1, 0)) X += 0.5f * (WX + Q - Push(I - 1, J));
				if (Open(I, J, 0, 1)) Z += 0.5f * (WZ + Push(I, J + 1) - Q);
				if (Open(I, J, 0, -1)) Z += 0.5f * (WZ + Q - Push(I, J - 1));
				const float L = std::hypot(X, Z); if (L > 1.7f) { X *= 1.7f / L; Z *= 1.7f / L; }
			}
			FFlow& F = Flow[Id(I, J)]; (Axis == 0 ? F.XX : F.ZX) = X; (Axis == 0 ? F.XZ : F.ZZ) = Z;
		}
	}
	Shade.assign(N * Ways, 0);
	for (int W = 0; W < Ways; ++W)
	{
		const float A = TwoPi * float(W) / Ways, DX = std::sin(A), DZ = std::cos(A);
		for (int J = 0; J < NZ; ++J) for (int I = 0; I < NX; ++I)
		{
			float Lid = 0; const float G = Floor[Id(I, J)];
			for (int K = 1; K <= 28; ++K)
			{
				const int U = int(std::lround(float(I) - DX * float(K))), V = int(std::lround(float(J) - DZ * float(K))); if (U < 0 || V < 0 || U >= NX || V >= NZ) break;
				const size_t O = Id(U, V); if (Solid[O]) Lid = std::max(Lid, Top[O] - G - float(K * Cell) / 5.f);
			}
			Shade[size_t(W) * N + Id(I, J)] = uint8_t(std::clamp(Lid * 8.f, 0.f, 255.f));
		}
	}
}
bool FWeather::Inside(float X, float Z, float& I, float& J) const
{
	I = (X + Town::ReachX) / Cell - 0.5f; J = (Z - Town::NearZ) / Cell - 0.5f; return !Flow.empty() && I >= 0.f && J >= 0.f && I < float(NX - 1) && J < float(NZ - 1);
}
float FWeather::Lee(int I, int J, float Way) const
{
	const size_t N = size_t(NX * NZ), O = size_t(J * NX + I); const int A = int(Way) % Ways, B = (A + 1) % Ways; return Mix(float(Shade[size_t(A) * N + O]), float(Shade[size_t(B) * N + O]), Way - std::floor(Way)) * 0.125f;
}
float FWeather::Shelter(const FVec& P) const
{
	float I, J; if (!Inside(P.X, P.Z, I, J)) return 0.f; const int A = int(I), B = int(J); const float U = I - float(A), V = J - float(B);
	float Way = Now.Toward / TwoPi * Ways; Way -= std::floor(Way / Ways) * Ways; const float Lid = Mix(Mix(Lee(A, B, Way), Lee(A + 1, B, Way), U), Mix(Lee(A, B + 1, Way), Lee(A + 1, B + 1, Way), U), V);
	const float Rim = std::min({I, J, float(NX - 1) - I, float(NZ - 1) - J});
	return Lid <= 0.f ? 0.f : (1.f - Ramp(Lid - 1.2f, Lid + 1.2f, P.Y - HeightAt(P.X, P.Z))) * std::min(1.f, Rim * 0.12f) * std::min(1.f, Lid);
}
float FWeather::Wetness(const FVec& P) const { return Now.Soak * (Now.Rain > 0.f || Now.Soak > 0.f ? 1.f - 0.3f * Shelter(P) : 0.f); }

FVec FWeather::At(const FVec& P) const
{
	const float Up = P.Y - HeightAt(P.X, P.Z), Rise = std::clamp(0.78f + 0.22f * std::sqrt(std::max(0.f, Up) * 0.1f), 0.78f, 1.45f), Speed = Now.Speed * Rise * std::max(0.f, 1.f + Now.Gust * 1.6f * Gust(P.X, P.Z));
	FVec W = Ahead * Speed; float I, J;
	if (Up < 26.f && Inside(P.X, P.Z, I, J))
	{
		const int A = int(I), B = int(J); const float U = I - float(A), V = J - float(B); const FFlow* F = &Flow[size_t(B * NX + A)]; const float K[4] = {(1 - U) * (1 - V), U * (1 - V), (1 - U) * V, U * V}; const FFlow* C[4] = {F, F + 1, F + NX, F + NX + 1}; float X = 0, Z = 0;
		for (int Q = 0; Q < 4; ++Q) { X += K[Q] * (W.X * C[Q]->XX + W.Z * C[Q]->ZX); Z += K[Q] * (W.X * C[Q]->XZ + W.Z * C[Q]->ZZ); }
		const float Rim = std::min({I, J, float(NX - 1) - I, float(NZ - 1) - J}), Low = (1.f - Ramp(7.f, 16.f, Up)) * std::min(1.f, Rim * 0.12f);      // and back to the open wind at the rim of the survey
		X = Mix(X, W.X, 0.15f); Z = Mix(Z, W.Z, 0.15f);      // a closed yard still stirs
		W.X += (X - W.X) * Low; W.Z += (Z - W.Z) * Low; W = W * (1.f - 0.6f * Shelter(P));
	}
	return W + Wash(P);
}

// ---------------------------------------------------------------- dragons
// Each downstroke near the ground sends out a ring of air that slows as it widens. A dragon that glides past low drags the air along behind it instead.
void FWeather::Beat(const FDragon& D, int Which, float Dt)
{
	const size_t S = size_t(Which & 1); const float High = std::max(0.f, D.Pos.Y - HeightAt(D.Pos.X, D.Pos.Z)), Near = 1.f - Ramp(6.f, 42.f, High), Beaten = WasFlap[S]; WasFlap[S] = D.Flap; if (Near <= 0.f) return;
	const auto Add = [&](const FVec& Way, float Power) { FWake& W = Wakes[size_t(NextWake)]; NextWake = (NextWake + 1) % MostWakes; W = {{D.Pos.X, HeightAt(D.Pos.X, D.Pos.Z), D.Pos.Z}, Way, Clock, Power}; };
	if (D.Flap < Beaten - 0.5f) Add({}, 15.f * Near * std::clamp(D.FlapAmount * 1.4f, 0.3f, 1.f));
	const float Pace = std::hypot(D.Vel.X, D.Vel.Z); if (Pace < 12.f) return;
	Owed[S] += Dt; if (Owed[S] < 0.5f) return; Owed[S] = 0; Add(FVec{D.Vel.X, 0, D.Vel.Z}.Unit(), 7.f * Near * std::min(1.f, Pace / 35.f));
}
FVec FWeather::Wash(const FVec& P) const
{
	FVec Out;
	for (const FWake& W : Wakes)
	{
		const float Age = Clock - W.Birth; if (Age > 3.f || W.Power <= 0.f) continue; const float X = P.X - W.At.X, Z = P.Z - W.At.Z, D2 = X * X + Z * Z; if (D2 > 48.f * 48.f) continue;
		const float D = std::sqrt(D2), Up = std::max(0.f, P.Y - W.At.Y), Low = std::exp(-Up / 7.f); const bool bGlide = W.Ahead.X != 0.f || W.Ahead.Z != 0.f;
		const float Edge = 5.f + 34.f * (1.f - std::exp(-Age * 0.9f)), Strong = W.Power * Low * std::exp(-Age * 1.1f) * (bGlide ? Hump(D, 14.f) : Hump(D - Edge, 5.f + 0.35f * Edge)); if (Strong < 0.15f) continue;
		// a wall in between stops it
		if (float I, J; Inside(P.X, P.Z, I, J)) { float K; const float Y = std::min(P.Y, W.At.Y + 1.5f); if (Town::Blocks(W.At.X, W.At.Y + 1.5f, W.At.Z, X, Y - W.At.Y - 1.5f, Z, 15u, K) && K < 0.98f) continue; }
		Out = Out + (bGlide ? W.Ahead : D > 0.1f ? FVec{X / D, 0, Z / D} : FVec{}) * Strong;
	}
	return Out;
}

// ---------------------------------------------------------------- what the weather does
// The same for every arrow, player's or not, and without the gusts, so that it can be learnt.
void FWeather::Carry(FBattle& B, float Dt) const
{
	const float X = Mean.X * Drag * Dt, Z = Mean.Z * Drag * Dt; FBattle::FArrows& A = B.Arrows; for (size_t I = 0; I < size_t(FBattle::MaxArrows); ++I) { const float On = float(A.On[I]); A.VX[I] += X * On; A.VZ[I] += Z * On; }
}
void FWeather::Blow(FFx& Fx, const FBattle& B, const FVec& Eye, float Dt)
{
	for (size_t S = 0; S < Fx.New.size(); ++S)
	{
		std::vector<FCard>& Cards = Fx.New[S]; const bool bSpark = S == size_t(ESheet::Spark); size_t Kept = 0;
		for (size_t K = 0; K < Cards.size(); ++K)
		{
			FCard C = Cards[K];
			const bool bDust = !bSpark && C.Look == ELook::Dust, bDrop = !bSpark && C.Look >= ELook::Mud, bStands = !bSpark && C.Look == ELook::Flame;
			if (bDust && Now.Soak > 0.02f) { C.Strength *= 1.f - 0.92f * Wetness(C.At); if (C.Strength < 0.02f) continue; }      // wet ground gives no dust
			// how much of the wind it takes up. Heavy drops and splinters hardly notice, and a flame stays on its fuel and only leans
			const float Light = bDrop ? 0.06f : bStands ? 0.1f : bSpark ? (C.Lift < -5.f ? 0.1f : 0.9f) : C.Look == ELook::Burst ? 0.6f : C.Size1 < 1.f ? 0.4f : 1.f;
			// a column rises out of the shelter it was born in, so it is given the wind where it will spend its life
			const float Age = Fx.Now - C.Birth, Mid = std::min(0.35f * C.Life, 5.f); const FVec Spot{C.At.X, C.At.Y + std::max(0.f, C.Vel.Y * Mid) + (C.Life > 12.f ? 0.15f * C.Size1 : 0.f), C.At.Z};
			// what is held back by the air would lose the wind again, so it starts with a little more
			const float Q = C.Drag * C.Life, Keep = Q > 0.2f ? std::min(1.5f, Q / (1.f - std::exp(-Q))) : 1.f; const FVec More = (At(Spot) - (bStands || bDrop ? FVec{} : MadeFor)) * (Light * Keep);
			if (C.Look == ELook::Smoke && !bSpark && Light == 1.f && Age < 0.1f)
			{      // It fades in over its first moments. In a strong wind it starts a little upwind, so that it is seen to come from its fire, and a puff is wider, to close up a column that is drawn out
				const float Back = std::min(0.1f * C.Life, 0.9f), Out = 1.f + 0.45f * std::clamp(std::sqrt(More.X * More.X + More.Z * More.Z) / 9.f, 0.f, 1.f);
				C.At.X -= More.X * Back; C.At.Z -= More.Z * Back; C.Size0 *= Out; C.Size1 *= Out;
			}
			C.Vel.X += More.X; C.Vel.Z += More.Z; if (Age > 0.f) { C.At.X -= More.X * Age; C.At.Z -= More.Z * Age; }      // born a while ago, it is still where it was meant to be now
			if (Now.Rain > 0.f) { if (bSpark && C.Lift > -5.f) C.Life *= 1.f - 0.45f * Now.Rain; else if (C.Look == ELook::Smoke) C.Strength *= 1.f - 0.2f * Now.Rain; }
			Cards[Kept++] = C;
		}
		Cards.resize(Kept);
	}
	if (!Raining() || Dt <= 0.f) return;
	// drops that strike the ground and the water round the eye
	constexpr float Reach = 13.f; if (Eye.Y - std::max(HeightAt(Eye.X, Eye.Z), B.Tide) > 9.f) { OwedDrops = 0; return; }
	for (OwedDrops = std::min(OwedDrops + Dt * 260.f * Now.Rain, 14.f); OwedDrops >= 1.f; OwedDrops -= 1.f)
	{
		const float A = Between(0.f, TwoPi), R = Reach * std::sqrt(Between(0.01f, 1.f)), X = Eye.X + std::sin(A) * R, Z = Eye.Z + std::cos(A) * R, G = std::max(HeightAt(X, Z), B.Tide); float K;
		if (std::fabs(G - Eye.Y) > 9.f || (Z > Town::NearZ && Town::Blocks(X, G + 30.f, Z, 0, -29.8f, 0, 15u, K) && K <= 1.f)) continue;
		FCard C; C.Look = ELook::Water; C.Birth = Fx.Now; C.At = {X, G + 0.02f, Z}; C.Vel = {Mean.X * 0.05f, Between(0.5f, 1.1f), Mean.Z * 0.05f}; C.Lift = -Gravity; C.Life = Between(0.14f, 0.24f); C.Size0 = 0.03f; C.Size1 = Between(0.07f, 0.15f); C.Floor = G; C.Seed = Next(); C.Strength = 0.3f + 0.25f * Now.Rain; Fx.New[size_t(ESheet::Drop)].push_back(C);
	}
}
}
