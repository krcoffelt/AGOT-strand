#include "StrandDamage.h"
#include "StrandFx.h"
#include <algorithm>
#include <cstring>

namespace Strand
{
namespace
{
constexpr float Air = 15.f;      // degrees C
float Clamp01(float V) { return std::clamp(V, 0.f, 1.f); }
FVec Cross(const FVec& A, const FVec& B) { return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X}; }
float Fallen(const FThing& T) { return T.Give * T.Give * (3.f - 2.f * T.Give) * (.35f + .65f * T.Give); }      // it sags first, then goes
// Fire has had its share of it, so it crumbles where it stands instead of flying apart
bool Weak(const FThing& T) { return T.Flame > .2f || T.Fuel < .8f; }
// The half size of each kind of loose piece, as ruins.py makes them: the long side along X. Then its density, kg a cubic metre
struct FBitMake { FVec Half; float Dense; };
constexpr int BitKinds = int(EBit::Count);
const FBitMake BitMakes[BitKinds] = {{{.9f, .09f, .1f}, 600}, {{.7f, .07f, .08f}, 350}, {{.24f, .16f, .19f}, 2400}, {{.17f, .015f, .13f}, 2300}, {{.6f, .02f, .11f}, 600}};
}

//                                                       skin  catch grow lasts  MW  tough falls ends gives bits
const std::array<FStuff, size_t(EStuff::Count)> Stuffs{{{3.0f, 350, 7.f, 110, 14.f, 900, .45f, .15f, 3.2f, 34},      // House: masonry below, timber floors and roof
	{0.7f, 300, 4.f, 80, 22.f, 500, .55f, .15f, 2.8f, 26},           // Thatch
	{2.0f, 350, 6.f, 60, 2.5f, 160, .40f, 0, 2.f, 12},           // Timber: hoardings, stakes, stacked logs
	{1.4f, 330, 5.f, 45, 2.f, 90, .40f, 0, 2.f, 10},             // Goods: wagons, stalls and what lies on them
	{0.35f, 300, 2.f, 16, 1.6f, 60, .55f, 0, 1.4f, 4},            // Canvas
	{0.4f, 290, 3.f, 50, 6.f, 200, .35f, 0, 3.f, 0},             // Hay
	{0.6f, 330, 3.f, 22, 2.f, 120, .45f, 0, 2.f, 2},             // Bush
	{1.0f, 340, 4.f, 34, 3.f, 260, .40f, 0, 2.6f, 4}}};           // Tree

const std::vector<FMake>& Makes()
{
	using S = EStuff;
	static const std::vector<FMake> All{
		{"home0a", S::House, 3.4f, 4.8f, 9.f}, {"home0b", S::House, 3.4f, 4.8f, 7.6f}, {"home1a", S::House, 4.1f, 4.5f, 7.2f}, {"home1b", S::House, 4.1f, 4.3f, 5.4f},
		{"home2a", S::House, 3.2f, 4.5f, 9.8f}, {"home2b", S::House, 3.2f, 4.5f, 9.8f}, {"home3a", S::House, 4.6f, 4.3f, 8.3f}, {"home3b", S::House, 4.6f, 4.3f, 10.2f},
		{"home4a", S::House, 3.6f, 5.0f, 7.9f}, {"home4b", S::House, 3.6f, 5.0f, 7.7f}, {"home5a", S::House, 3.9f, 4.1f, 7.5f}, {"home5b", S::House, 3.9f, 4.1f, 7.9f},
		{"barn", S::Thatch, 3.8f, 6.9f, 7.3f}, {"rick", S::Hay, 2.6f, 2.6f, 4.1f},
		{"tent_a", S::Canvas, 4.0f, 3.3f, 5.0f}, {"tent_b", S::Canvas, 2.1f, 3.8f, 2.1f}, {"tent_c", S::Canvas, 2.2f, 2.1f, 2.3f},
		{"wagon", S::Goods, 1.3f, 2.4f, 1.9f}, {"cart", S::Goods, 1.0f, 1.6f, 1.6f}, {"stall_a", S::Goods, 2.0f, 1.9f, 2.8f}, {"stall_b", S::Goods, 2.0f, 1.9f, 2.8f},
		{"heap_a", S::Goods, 1.7f, 1.6f, 1.7f}, {"heap_b", S::Goods, 1.8f, 1.6f, 1.8f}, {"logs", S::Timber, 1.5f, .5f, 1.4f}, {"hoarding", S::Timber, 3.1f, 1.3f, 2.6f},
		{"stakes", S::Timber, 1.2f, 8.0f, 2.3f}, {"hedge_a", S::Bush, 1.1f, 9.0f, 1.9f}, {"hedge_b", S::Bush, 1.1f, 9.2f, 2.0f}, {"hawthorn", S::Bush, 1.1f, 6.0f, 2.6f},
		{"olive_a", S::Tree, 2.6f, 2.5f, 4.8f}, {"olive_b", S::Tree, 2.4f, 2.4f, 5.5f}};
	return All;
}
int MakeOf(const char* Name)
{
	const std::vector<FMake>& All = Makes(); for (size_t I = 0; I < All.size(); ++I) if (!std::strcmp(All[I].Name, Name)) return int(I);
	return -1;
}

FVec FBit::Out(const FVec& V) const { const FVec U{Turn.X, Turn.Y, Turn.Z}, T = Cross(U, V) * 2.f; return V + T * Turn.W + Cross(U, T); }

// ---------------------------------------------------------------- what stands where
int FDamage::Add(const char* Name, const FVec& At, float Yaw, float Scale)
{
	const int Make = MakeOf(Name); if (Make < 0) return -1;
	FThing T; T.At = At; T.Yaw = Yaw; T.Scale = Scale; T.Make = Make; Things.push_back(T); bSorted = false; return int(Things.size()) - 1;
}
void FDamage::Clear() { *this = FDamage(); }
void FDamage::Reset()
{
	for (size_t I = 0; I < Things.size(); ++I)
	{
		FThing& T = Things[I]; if (T.Look != EWreck::Whole) Changed.push_back(int(I));
		FThing New; New.At = T.At; New.Yaw = T.Yaw; New.Scale = T.Scale; New.Make = T.Make; T = New;
	}
	Bits.clear(); Notes.clear(); Awake.clear(); Alight = 0; NextSpread = OwedTumble = 0; Rand = FRandom{2207};
	Homes.clear();      // Join finds them again and puts the roofs back
}
void FDamage::Sort()
{
	if (bSorted) return;
	bSorted = true; Largest = 0; Cells.clear(); Sorted.resize(Things.size());
	const auto Key = [&](int I) { const FVec& P = Things[size_t(I)].At; return std::pair{int(std::floor(P.X / Cell)), int(std::floor(P.Z / Cell))}; };
	for (size_t I = 0; I < Things.size(); ++I) { Sorted[I] = int(I); const FMake& M = Makes()[size_t(Things[I].Make)]; Largest = std::max(Largest, std::hypot(M.HalfX, M.HalfZ) * Things[I].Scale); }
	std::sort(Sorted.begin(), Sorted.end(), [&](int A, int B) { return Key(A) < Key(B); });
	for (size_t K = 0; K < Sorted.size(); ++K) { const auto [X, Z] = Key(Sorted[K]); if (Cells.empty() || Cells.back().X != X || Cells.back().Z != Z) Cells.push_back({X, Z, int(K), 0}); ++Cells.back().Count; }
}
template <class F> void FDamage::Around(float X, float Z, float Reach, F&& Do)
{
	Sort(); const float R = Reach + Largest; const int X0 = int(std::floor((X - R) / Cell)), X1 = int(std::floor((X + R) / Cell)), Z0 = int(std::floor((Z - R) / Cell)), Z1 = int(std::floor((Z + R) / Cell));
	for (int CX = X0; CX <= X1; ++CX)
		for (auto C = std::lower_bound(Cells.begin(), Cells.end(), std::pair{CX, Z0}, [](const FCell& A, const std::pair<int, int>& B) { return std::pair{A.X, A.Z} < B; }); C != Cells.end() && C->X == CX && C->Z <= Z1; ++C)
			for (int K = 0; K < C->Count; ++K) Do(Sorted[size_t(C->First + K)]);
}
FSinking FDamage::Sinking(int I) const
{
	const FThing& T = Things[size_t(I)]; const float E = Fallen(T);
	// it draws inwards as it starts to go, so that eaves and jettied floors come down inside the walls that stay
	return {E * Makes()[size_t(T.Make)].High * T.Scale, .97f - .2f * std::min(1.f, E * 5.f), (I % 2 ? 3.f : -3.f) * E};
}
float FDamage::Away(const FThing& T, const FVec& P) const
{
	const FMake& M = Makes()[size_t(T.Make)]; const float A = T.Yaw * 3.14159265f / 180.f, S = std::sin(A), C = std::cos(A), DX = P.X - T.At.X, DZ = P.Z - T.At.Z, Y = P.Y - T.At.Y;
	const float X = std::max(0.f, std::fabs(DX * C + DZ * S) - M.HalfX * T.Scale), Z = std::max(0.f, std::fabs(DZ * C - DX * S) - M.HalfZ * T.Scale);
	return std::sqrt(X * X + Z * Z + std::pow(std::max({0.f, Y - M.High * T.Scale, -Y}), 2.f));
}

// ---------------------------------------------------------------- fire and blows
void FDamage::Heat(const FVec& At, float Radius, float Flux, float Seconds)
{
	if (Radius <= 0.f || Flux <= 0.f) return;
	Around(At.X, At.Z, Radius * 2.f, [&](int I)
	{
		FThing& T = Things[size_t(I)]; if (T.Fuel <= 0.f) return;
		const float Q = Away(T, At) / Radius; if (Q >= 2.f) return;
		T.Taken += Flux * std::exp(-Q * Q) * Seconds; Wake(I);
	});
}
void FDamage::Kindle(int I)
{
	FThing& T = Things[size_t(I)]; if (T.Flame > 0.f || T.Fuel <= 0.f) return;
	T.Flame = .05f; T.Warm = std::max(T.Warm, StuffOf(T).Catch); ++Alight; Wake(I); Notes.push_back({EDamage::Caught, I, T.At, .3f});
}
void FDamage::Strike(const FVec& At, const FVec& Way, float Energy, float Radius)
{
	const FVec Flat = FVec{Way.X, 0, Way.Z}.Length() > .01f ? FVec{Way.X, 0, Way.Z}.Unit() : FVec{};
	std::vector<int> Down;
	Around(At.X, At.Z, Radius, [&](int I)
	{
		FThing& T = Things[size_t(I)]; const float Off = Away(T, At); if (Off >= Radius || T.Look == EWreck::Wrecked || T.Look == EWreck::Razed || T.Give < 1.f) return;
		// what the fire has eaten carries less
		const FStuff& S = StuffOf(T); const float Near = 1.f - Off / Radius, Blow = Energy * Near / (S.Tough * T.Scale * (.25f + .75f * T.Fuel));
		if (Blow < .04f) return;      // it shrugs off a step or an arrow, however many there are
		T.Hurt = std::min(1.f, T.Hurt + Blow); if (T.Hurt >= 1.f) Down.push_back(I); else Scatter(T, int(float(S.Bits) * Blow * .5f), Flat, Weak(T) ? 0.f : Blow);
	});
	for (int I : Down) Become(I, Things[size_t(I)].Look == EWreck::Burnt ? EWreck::Razed : EWreck::Wrecked, EDamage::Knocked, Flat, std::clamp(Energy / StuffOf(Things[size_t(I)]).Tough, .6f, 1.7f));
}
void FDamage::Become(int I, EWreck Look, EDamage Why, const FVec& Way, float Force)
{
	FThing& T = Things[size_t(I)]; T.Was = T.Look; T.Look = Look; Changed.push_back(I); Wake(I);
	if (Weak(T)) { T.Give = T.Owed[3] = 0; Notes.push_back({Why, I, T.At, 0}); return; }      // Step lets it down
	Notes.push_back({Why, I, T.At, Force}); Scatter(T, StuffOf(T).Bits, Way, Force);
}
// Warms by what falls on it and cools by radiation and draught. Above its catching point it burns, and the fire then feeds itself until the fuel is gone.
void FDamage::Step(float Dt, const FVec& Wind)
{
	if (Dt <= 0.f) return;
	NextSpread -= Dt; if (NextSpread <= 0.f) { NextSpread = .25f; Spread(Wind); }
	std::vector<int> Fell; const float Wet = Clamp01(Rain), Dry = 1.f - .6f * Wet;
	for (size_t K = 0; K < Awake.size();)
	{
		const int I = Awake[K]; FThing& T = Things[size_t(I)]; const FStuff& S = StuffOf(T);
		const float In = T.Taken / Dt + T.Near + T.Flame * 40.f; T.Taken = 0;
		for (float Left = Dt; Left > 0.f; Left -= .02f)
		{
			const float H = std::min(Left, .02f), A = T.Warm + 273.f, B = Air + 273.f;
			T.Warm = std::clamp(T.Warm + H * (.85f * In - 5.67e-11f * .9f * (A * A * A * A - B * B * B * B) - .012f * (T.Warm - Air)) / S.Skin, Air, 1100.f);
		}
		if (T.Flame <= 0.f && !T.bHeld && T.Warm >= S.Catch) Kindle(I);
		if (T.Flame > 0.f)
		{
			const float Most = std::min(1.f, T.Fuel / .25f); T.Flame = std::min(Most, T.Flame + T.Flame * (1.05f - T.Flame) * Dt * Dry / S.Grow); T.Fuel = std::max(0.f, T.Fuel - T.Flame * Dt / S.Lasts);
			if (T.Give >= 1.f && T.Look != EWreck::Razed && T.Fuel < (T.Look == EWreck::Burnt ? S.Ends : S.Falls)) Fell.push_back(I);
			if (T.Fuel <= .02f) { T.Fuel = T.Flame = 0; T.Ember = 1; --Alight; Notes.push_back({EDamage::BurntOut, I, T.At, 0}); }
		}
		else if (T.Ember > 0.f) T.Ember = std::max(0.f, T.Ember - Dt * (1.f + Wet) / 150.f);
		if (T.Give < 1.f)
		{
			T.Give = std::min(1.f, T.Give + Dt / S.Gives); Changed.push_back(I);
			T.Owed[3] += float(S.Bits) * Dt / S.Gives; const int Drop = int(T.Owed[3]); T.Owed[3] -= float(Drop); Scatter(T, Drop, {}, 0);
		}
		T.Char = std::max({T.Char, Clamp01((1.f - T.Fuel) * 1.6f), .6f * Clamp01((T.Warm - 180.f) / (S.Catch - 180.f))});
		if (T.Give >= 1.f && T.Flame <= 0.f && T.Ember <= 0.f && T.Near <= 0.f && T.Warm < Air + 2.f) { T.bAwake = false; Awake[K] = Awake.back(); Awake.pop_back(); } else ++K;
	}
	for (int I : Fell) Become(I, Things[size_t(I)].Look == EWreck::Whole ? EWreck::Burnt : EWreck::Razed, EDamage::FellIn, {}, 0);

	// the loose pieces, in steps short enough that a thin slate cannot pass through the ground
	constexpr float H = 1.f / 120.f; OwedTumble = std::min(OwedTumble + Dt, 8 * H); for (; OwedTumble >= H; OwedTumble -= H) for (FBit& B : Bits) if (!B.bRest) Tumble(B, H);
	for (FBit& B : Bits) B.Age += Dt;
}
// Everything that burns shines on what stands near, most of it down the wind
void FDamage::Spread(const FVec& Wind)
{
	const float Dry = 1.f - .6f * Clamp01(Rain); std::vector<int> Lit; for (int I : Awake) { FThing& T = Things[size_t(I)]; T.Near = 0; if (T.Flame > .1f) Lit.push_back(I); }
	for (int I : Lit)
	{
		const FThing& T = Things[size_t(I)]; const FMake& M = Makes()[size_t(T.Make)]; const FVec Heart = T.At + FVec{0, M.High * T.Scale * .6f, 0}; const float Power = StuffOf(T).Output * 1000.f * T.Flame * T.Scale * T.Scale, Wide = std::min(M.HalfX, M.HalfZ) * T.Scale;
		Around(T.At.X, T.At.Z, 22.f, [&](int K)
		{
			if (K == I) return;
			FThing& O = Things[size_t(K)]; if (O.Fuel <= 0.f) return; const float Off = Away(O, Heart), D = std::max(Off, Wide); if (D > 22.f) return;
			const FVec To = FVec{O.At.X - T.At.X, 0, O.At.Z - T.At.Z}.Unit(); const float Lean = std::exp(std::clamp(To.Dot(Wind) * .22f, -.8f, .8f));
			// its flames lick at what stands within their reach, and the wind bends them over
			const float Lick = .6f * FlameTall(T) * Lean, Gap = std::max(0.f, Off - Wide) / Lick;
			const float Flux = Dry * std::min(60.f, .3f * Power / (4.f * 3.14159265f * D * D) * Lean + 45.f * T.Flame * std::exp(-Gap * Gap)); if (Flux > .5f) { O.Near += Flux; Wake(K); }
		});
	}
}
void FDamage::Join(FTownFire& Town)
{
	const size_t N = Town.Houses.size(); if (!N || Things.empty()) return;
	if (Homes.size() != N)
	{
		// after a new battle the roofs that sank are put back
		if (Heights.size() == N) for (size_t I = 0; I < N; ++I) { Town.Houses[I].Eaves = Heights[I][0]; Town.Houses[I].Ridge = Heights[I][1]; }
		Homes.assign(N, -1); Heights.resize(N);
		for (size_t I = 0; I < N; ++I)
		{
			const FHouse& H = Town.Houses[I]; Heights[I] = {H.Eaves, H.Ridge};
			Around(H.At.X, H.At.Z, 1.f, [&](int K) { FThing& T = Things[size_t(K)]; if (Makes()[size_t(T.Make)].Stuff == EStuff::House && std::hypot(T.At.X - H.At.X, T.At.Z - H.At.Z) < 1.f) { Homes[I] = K; T.bHeld = true; } });
		}
	}
	for (size_t I = 0; I < N; ++I)
	{
		if (Homes[I] < 0 || Town.Fire[I] <= 0.f) continue;
		FThing& T = Things[size_t(Homes[I])]; Kindle(Homes[I]);
		// never quite nothing: FFx::TownFires looks for a house that still burns
		Town.Fire[I] = std::max(.02f, T.Flame);
		if (T.Look != EWreck::Whole) { const float E = T.Was == EWreck::Whole ? Fallen(T) : 1.f; Town.Houses[I].Eaves = Heights[I][0] * (1.f - .7f * E); Town.Houses[I].Ridge = Heights[I][1] * (1.f - .6f * E); }
	}
}

// ---------------------------------------------------------------- loose pieces
void FDamage::Scatter(const FThing& T, int Count, const FVec& Way, float Force)
{
	const FMake& M = Makes()[size_t(T.Make)]; const float A = T.Yaw * 3.14159265f / 180.f, S = std::sin(A), C = std::cos(A); const bool bHot = T.Flame > .2f;
	for (int K = 0; K < Count; ++K)
	{
		const float Pick = Rand.Next(); EBit Kind = EBit::Beam;
		if (M.Stuff == EStuff::House) Kind = Pick < .42f ? EBit::Slate : Pick < .66f ? EBit::Stone : EBit::Beam;
		else if (M.Stuff == EStuff::Goods) Kind = Pick < .7f ? EBit::Plank : EBit::Beam;
		else if (M.Stuff == EStuff::Thatch) Kind = Pick < .5f ? EBit::Plank : EBit::Beam;
		if (Kind == EBit::Beam && T.Fuel < .8f) Kind = EBit::Char;
		FBit B; B.Kind = Kind; B.Half = BitMakes[int(Kind)].Half; B.bHot = bHot && (Kind == EBit::Char || Kind == EBit::Beam || Kind == EBit::Plank);
		const float X = Roll(-1, 1) * M.HalfX * T.Scale, Z = Roll(-1, 1) * M.HalfZ * T.Scale; B.At = T.At + FVec{X * C - Z * S, M.High * T.Scale * (Force > 0.f ? Roll(.45f, .95f) : Roll(.2f, .8f) * (T.Was == EWreck::Whole ? 1.f : .5f) * (1.f - .7f * Fallen(T))), X * S + Z * C};
		const FVec Off = FVec{B.At.X - T.At.X, 0, B.At.Z - T.At.Z}.Unit();
		B.Vel = Way * (Force * Roll(2.f, 6.f)) + Off * (Force * Roll(.5f, 3.f)) + FVec{0, Force * Roll(-.5f, 3.5f), 0}; B.Spin = {Roll(-5, 5) * Force, Roll(-3, 3) * Force, Roll(-5, 5) * Force};
		if (Force <= 0.f) { B.Vel = Off * Roll(-.4f, .5f) + FVec{0, Roll(-1.f, 0.f), 0}; B.Spin = {Roll(-1, 1), Roll(-.6f, .6f), Roll(-1, 1)}; }
		const float Q0 = Roll(-1, 1), Q1 = Roll(-1, 1), Q2 = Roll(-1, 1), Q3 = Roll(-1, 1), L = 1.f / std::sqrt(std::max(.01f, Q0 * Q0 + Q1 * Q1 + Q2 * Q2 + Q3 * Q3)); B.Turn = {Q0 * L, Q1 * L, Q2 * L, Q3 * L};
		if (int(Bits.size()) < MostBits) { Bits.push_back(B); continue; }
		// the one that has lain still the longest makes room
		size_t Old = 0; for (size_t J = 1; J < Bits.size(); ++J) if (std::pair{Bits[J].bRest, Bits[J].Age} > std::pair{Bits[Old].bRest, Bits[Old].Age}) Old = J;
		Bits[Old] = B;
	}
}
// A box that falls, strikes the ground with its corners and slides, tips or rolls until it lies still. Pieces do not feel one another.
void FDamage::Tumble(FBit& B, float Dt)
{
	const FBitMake& Make = BitMakes[int(B.Kind)]; const FVec& H = B.Half; const float Mass = 8.f * H.X * H.Y * H.Z * Make.Dense; const FVec Inertia{Mass / 3.f * (H.Y * H.Y + H.Z * H.Z), Mass / 3.f * (H.X * H.X + H.Z * H.Z), Mass / 3.f * (H.X * H.X + H.Y * H.Y)};
	const FVec AX = B.Out({1, 0, 0}), AY = B.Out({0, 1, 0}), AZ = B.Out({0, 0, 1});
	const auto Turned = [&](const FVec& L) { return AX * (L.Dot(AX) / Inertia.X) + AY * (L.Dot(AY) / Inertia.Y) + AZ * (L.Dot(AZ) / Inertia.Z); };      // the spin that a push gives
	B.Vel.Y -= 9.81f * Dt; const float Speed = B.Vel.Length(); B.Vel = B.Vel * (1.f / (1.f + Dt * .6f * Speed * 4.f * (H.X * H.Z + H.X * H.Y) / Mass));      // light flat pieces are held back by the air

	bool bTouch = false; float Deep = 0; FVec Up{0, 1, 0};
	const float Reach = H.Length(), G = HeightAt(B.At.X, B.At.Z);
	if (B.At.Y - Reach < G + .6f)
	{
		constexpr float E = .25f; const float SX = (HeightAt(B.At.X + E, B.At.Z) - HeightAt(B.At.X - E, B.At.Z)) / (2 * E), SZ = (HeightAt(B.At.X, B.At.Z + E) - HeightAt(B.At.X, B.At.Z - E)) / (2 * E); Up = FVec{-SX, 1, -SZ}.Unit();
		const float Before = B.Vel.Dot(Up);
		FVec Corner[8]; float Under[8]; for (int K = 0; K < 8; ++K) { Corner[K] = AX * (K & 1 ? H.X : -H.X) + AY * (K & 2 ? H.Y : -H.Y) + AZ * (K & 4 ? H.Z : -H.Z); const FVec P = B.At + Corner[K]; Under[K] = (G + SX * (P.X - B.At.X) + SZ * (P.Z - B.At.Z) - P.Y) * Up.Y; Deep = std::max(Deep, Under[K]); }
		float Pushed[8] = {}; FVec Rubbed[8];
		for (int Pass = 0; Pass < 4; ++Pass) for (int K = 0; K < 8; ++K)
		{
			if (Under[K] < 0.f) continue;
			bTouch = true; const FVec& R = Corner[K]; const float Bounce = Before < -1.5f ? .18f * -Before : 0.f;
			const FVec V = B.Vel + Cross(B.Spin, R); const float VN = V.Dot(Up), KN = 1.f / Mass + Cross(Turned(Cross(R, Up)), R).Dot(Up);
			const float Was = Pushed[K]; Pushed[K] = std::max(0.f, Was + (Bounce - VN) / KN); const FVec J = Up * (Pushed[K] - Was); B.Vel = B.Vel + J * (1.f / Mass); B.Spin = B.Spin + Turned(Cross(R, J));
			// rubbing, never more than six tenths of the push
			const FVec W = B.Vel + Cross(B.Spin, R), Slide = W - Up * W.Dot(Up); const float VT = Slide.Length(); if (VT < 1e-4f) continue; const FVec T = Slide * (1.f / VT); const float KT = 1.f / Mass + Cross(Turned(Cross(R, T)), R).Dot(T);
			FVec Rub = Rubbed[K] - T * (VT / KT); const float Limit = .6f * Pushed[K], Size = Rub.Length(); if (Size > Limit) Rub = Rub * (Limit / std::max(Size, 1e-9f)); const FVec JT = Rub - Rubbed[K]; Rubbed[K] = Rub; B.Vel = B.Vel + JT * (1.f / Mass); B.Spin = B.Spin + Turned(Cross(R, JT));
		}
	}
	B.At = B.At + B.Vel * Dt; if (Deep > .004f) B.At = B.At + Up * ((Deep - .004f) * .4f);
	if (bTouch) B.Spin = B.Spin * (1.f / (1.f + 1.5f * Dt));
	const FVec S = B.Spin * (.5f * Dt); FBit::FTurn& Q = B.Turn; Q = {Q.X + S.X * Q.W + S.Y * Q.Z - S.Z * Q.Y, Q.Y + S.Y * Q.W + S.Z * Q.X - S.X * Q.Z, Q.Z + S.Z * Q.W + S.X * Q.Y - S.Y * Q.X, Q.W - S.X * Q.X - S.Y * Q.Y - S.Z * Q.Z};
	const float L = 1.f / std::sqrt(Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z + Q.W * Q.W); Q = {Q.X * L, Q.Y * L, Q.Z * L, Q.W * L};
	B.Still = bTouch && B.Vel.Dot(B.Vel) < .03f && B.Spin.Dot(B.Spin) < .25f ? B.Still + Dt : 0.f; if (B.Still > .35f) { B.bRest = true; B.Vel = B.Spin = {}; }
}

// ---------------------------------------------------------------- what it looks like while it happens
// Asks StrandFx for cards. FFx::TownFires already draws the flames and smoke of the town's houses, so those only get their dust and sparks here.
void FDamage::Show(FFx& Fx, const FVec& Eye, float Dt)
{
	const auto Put = [&](ESheet Sheet, const FCard& C) { Fx.New[size_t(Sheet)].push_back(C); };
	for (const FDamageNote& N : Notes)
	{
		if ((N.What != EDamage::FellIn && N.What != EDamage::Knocked) || N.Force <= 0.f || (N.At - Eye).Length() > 500.f) continue;
		const FThing& T = Things[size_t(N.Thing)]; const FMake& M = Makes()[size_t(T.Make)]; const float Big = std::max(M.HalfX, M.HalfZ) * T.Scale, High = M.High * T.Scale; const bool bStone = M.Stuff == EStuff::House;
		for (int K = 0, Count = bStone ? 16 : 6; K < Count; ++K)
		{
			const float A = Roll(0.f, 6.283f); const FVec Way{std::cos(A), 0, std::sin(A)}; FCard C; C.Look = ELook::Dust; C.Birth = Fx.Now + Roll(0.f, .25f); C.At = N.At + Way * (Big * Roll(.2f, .9f)) + FVec{0, High * Roll(.05f, .5f), 0}; C.Vel = Way * (Roll(2.f, 6.f) * N.Force) + FVec{0, Roll(.5f, 2.5f), 0};
			C.Drag = 1.1f; C.Lift = .15f; C.Life = Roll(3.f, 6.5f); C.Size0 = Big * .5f; C.Size1 = Big * Roll(1.6f, 2.8f); C.Seed = Rand.Next(); C.Strength = bStone ? .5f : .3f; Put(ESheet::Smoke, C);
		}
	}
	// what fire brings down lets out low dust and a few slow sparks for as long as it sinks
	for (int I : Awake)
	{
		const FThing& T = Things[size_t(I)]; if (T.Give >= 1.f || (T.At - Eye).Length() > 500.f) continue;
		const FMake& M = Makes()[size_t(T.Make)]; const float Big = std::max(M.HalfX, M.HalfZ) * T.Scale, Left = M.High * T.Scale * (1.f - .8f * Fallen(T)), Share = Dt / StuffOf(T).Gives; const bool bStone = M.Stuff == EStuff::House;
		const auto Now = [&](float Count) { return int(Count * Share + Rand.Next()); };
		for (int K = Now(bStone ? 16.f : 6.f); K > 0; --K)
		{
			const float A = Roll(0.f, 6.283f); const FVec Way{std::cos(A), 0, std::sin(A)}; FCard C; C.Look = ELook::Dust; C.Birth = Fx.Now; C.At = T.At + Way * (Big * Roll(.2f, .8f)) + FVec{0, Left * Roll(.05f, .4f), 0}; C.Vel = Way * Roll(.3f, 1.2f) + FVec{0, Roll(.1f, .7f), 0};
			C.Drag = .8f; C.Lift = .12f; C.Life = Roll(3.f, 6.f); C.Size0 = Big * .4f; C.Size1 = Big * Roll(1.f, 1.7f); C.Seed = Rand.Next(); C.Strength = bStone ? .4f : .25f; Put(ESheet::Smoke, C);
		}
		if (T.Flame > .1f) for (int K = Now(bStone ? 40.f : 14.f); K > 0; --K)
		{
			FCard C; C.Birth = Fx.Now; C.At = T.At + FVec{Roll(-1, 1) * Big * .6f, Left * Roll(.3f, .9f), Roll(-1, 1) * Big * .6f}; C.Vel = {Roll(0.f, 1.5f), Roll(1.f, 3.5f), Roll(-1.f, .5f)}; C.Drag = .8f; C.Lift = .6f;
			C.Life = Roll(1.2f, 3.f); C.Size0 = Roll(.03f, .07f); C.Size1 = .015f; C.Floor = T.At.Y; C.Seed = Rand.Next(); C.Tint = 1; Put(ESheet::Spark, C);
		}
	}
	// however much burns, about this many flames a second are shared out, so that the cost stays level
	float Want = 0; const auto Weight = [&](const FThing& T, float Far) { return (Far > 420.f || T.bHeld) ? 0.f : (1.f + .35f * std::sqrt(StuffOf(T).Output)) * (Far < 120.f ? 1.f : .4f); };
	for (int I : Awake) { const FThing& T = Things[size_t(I)]; if (T.Flame > 0.f) Want += Weight(T, (T.At - Eye).Length()); }
	const float Few = std::min(1.f, 24.f / std::max(1.f, Want));
	for (int I : Awake)
	{
		FThing& T = Things[size_t(I)]; if ((T.Flame <= 0.f && T.Ember <= 0.f) || T.bHeld) continue;
		const float Far = (T.At - Eye).Length(), W = Weight(T, Far); if (W <= 0.f) continue;
		const FMake& M = Makes()[size_t(T.Make)]; const float A = T.Yaw * 3.14159265f / 180.f, S = std::sin(A), C0 = std::cos(A), High = M.High * T.Scale * (T.Look == EWreck::Whole ? 1.f : T.Was == EWreck::Whole ? 1.f - .65f * Fallen(T) : .35f), Tall = FlameTall(T);
		const auto Spot = [&](float Up) { const float X = Roll(-.85f, .85f) * M.HalfX * T.Scale, Z = Roll(-.85f, .85f) * M.HalfZ * T.Scale; return T.At + FVec{X * C0 - Z * S, Up, X * S + Z * C0}; };
		if (T.Flame > 0.f)
		{
			for (T.Owed[0] += Dt * W * Few * (1.5f + 3.f * T.Flame); T.Owed[0] >= 1.f; T.Owed[0] -= 1.f)
			{
				FCard C; C.Look = ELook::Flame; C.Birth = Fx.Now; C.Life = Roll(.9f, 1.7f); C.Seed = Rand.Next(); C.Tint = 1; C.Strength = .65f + .35f * T.Flame; C.At = Spot(High * Roll(.1f, .8f) * std::min(1.f, .3f + T.Flame)); C.Size0 = Tall * Roll(.6f, 1.1f) * (.35f + .65f * T.Flame); C.Size1 = C.Size0 * Roll(.9f, 1.2f); Put(ESheet::Fire, C);
			}
			for (T.Owed[1] += Dt * W * Few * (.4f + .9f * T.Flame); T.Owed[1] >= 1.f; T.Owed[1] -= 1.f)
			{
				FCard C; C.Look = ELook::Smoke; C.Birth = Fx.Now; C.Life = Roll(6.f, 10.f); C.Seed = Rand.Next(); C.At = Spot(High); C.Vel = {Roll(1.f, 2.6f), Roll(2.2f, 4.5f), Roll(-1.4f, -.2f)}; C.Drag = .1f; C.Lift = .1f; C.Size0 = Tall * .8f; C.Size1 = Tall * Roll(3.f, 5.f); C.Strength = .35f + .35f * T.Flame; Put(ESheet::Smoke, C);
			}
			if (Far < 90.f) for (T.Owed[2] += Dt * 5.f * T.Flame * Few; T.Owed[2] >= 1.f; T.Owed[2] -= 1.f)
			{
				FCard C; C.Birth = Fx.Now; C.Life = Roll(1.f, 2.8f); C.Seed = Rand.Next(); C.Tint = 1; C.At = Spot(High * .7f); C.Vel = {Roll(0.f, 3.f), Roll(2.f, 6.f), Roll(-2.f, 1.f)}; C.Drag = .8f; C.Lift = .6f; C.Size0 = Roll(.03f, .06f); C.Size1 = .015f; C.Floor = T.At.Y; Put(ESheet::Spark, C);
			}
		}
		else if (Far < 160.f) for (T.Owed[1] += Dt * .5f * T.Ember; T.Owed[1] >= 1.f; T.Owed[1] -= 1.f) Fx.Smoulder(Spot(.4f), T.Ember);
	}
	Notes.clear();
}
}
