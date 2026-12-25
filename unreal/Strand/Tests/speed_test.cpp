// How long the rules take, and proof that a speedup changed nothing. Run it before and after a change; the fingerprints must be the same.
//   c++ -std=c++17 -O2 -I../Source/Strand/Core speed_test.cpp ../Source/Strand/Core/*.cpp -o speed_test
//   ./speed_test                    a minute of the siege and of the open field, seed 1
//   ./speed_test field 2 1400       the whole open-field battle with seed 2 (several minutes). "siege" for the other one
// Compare fingerprints from one compiler and machine only: another one rounds differently, and the battle then takes its own course.
#include "StrandSiege.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
using namespace Strand;
static int Failures = 0;
#define CHECK(C) do { if (!(C)) { std::printf("FAILED line %d: %s\n", __LINE__, #C); ++Failures; } } while (0)
using FClock = std::chrono::steady_clock;
static double Since(FClock::time_point T) { return std::chrono::duration<double, std::milli>(FClock::now() - T).count(); }

struct FPrint
{
	uint64_t H = 1469598103934665603ull;
	void Add(const void* P, size_t Bytes) { const unsigned char* B = static_cast<const unsigned char*>(P); for (size_t I = 0; I < Bytes; ++I) { H ^= B[I]; H *= 1099511628211ull; } }
	template <typename T> void Add(const std::vector<T>& V) { Add(V.data(), V.size() * sizeof(T)); }
};

// The search through the grid must find the men that a look at every single man finds. Men move up to .3 m after the grid is laid, so the edge is left out.
static void Search(const FBattle& B)
{
	FRandom R(77); std::vector<char> Found(size_t(B.Count) + 1);
	for (int N = 0; N < 60; ++N)
	{
		int Who = int(R.Next() * B.Count); while (B.Out[Who] || B.Dead[Who] > 0.f) Who = (Who + 1) % B.Count;
		const float X = B.X[Who], Z = B.Z[Who], Radius = .5f + 12.f * R.Next(); std::fill(Found.begin(), Found.end(), char(0));
		bool bOnce = true; B.Near(X, Z, Radius, [&](int K, float D) { bOnce &= !Found[K] && D <= Radius * Radius; Found[K] = 1; }); CHECK(bOnce);
		bool bAll = true; int Foe = -1; float Least = 1e9f;
		for (int K = 0; K < B.Count; ++K)
		{
			if (B.Out[K] || B.Dead[K] > 0.f) continue; const float D = std::hypot(B.X[K] - X, B.Z[K] - Z);
			if (D < Radius - .3f) bAll &= Found[K] != 0; if (B.Side[K] != B.Side[Who] && D < Least) { Least = D; Foe = K; }
		}
		CHECK(bAll); if (Least < Radius - .3f) { const int Got = B.NearestFoe(X, Z, B.Side[Who], Radius); CHECK(Got >= 0 && (Got == Foe || std::fabs(std::hypot(B.X[Got] - X, B.Z[Got] - Z) - Least) < 1e-3f)); }
	}
}

static void Fight(bool bSiege, uint32_t Seed, float Until)
{
	Town::SelectSiege(bSiege); auto B = std::make_unique<FBattle>(Seed); std::unique_ptr<FSiege> S; FDragon A(0), D(1); if (bSiege) S = std::make_unique<FSiege>(*B, 0, &A, &D);
	FPrint Print; std::vector<double> Took; double Sum = 0;
	while (B->Winner < 0 && B->Time < Until)
	{
		const auto T = FClock::now(); B->Step(1.f / 60); Took.push_back(Since(T)); Sum += Took.back();
		for (const FBattleEvent& E : B->Events) { Print.Add(&E.Type, sizeof E.Type); Print.Add(&E.X, 6 * sizeof(float)); Print.Add(&E.Index, sizeof E.Index); } B->Events.clear();
		if (Took.size() % 60 == 0) { Print.Add(B->X); Print.Add(B->Z); Print.Add(B->Yaw); Print.Add(B->Health); Print.Add(B->Phase); Print.Add(B->Act); Print.Add(B->Target); }
		if (Took.size() % 1800 == 0) Search(*B);
	}
	std::sort(Took.begin(), Took.end()); CHECK(!Took.empty()); if (Took.empty()) return;
	std::printf("%s, seed %u, %d men, to %.0f s: %.2f ms a step, one in a hundred over %.2f. Winner %d. Fingerprint %016llx\n", bSiege ? "siege" : "field", Seed, B->Count, double(B->Time), Sum / Took.size(), Took[Took.size() * 99 / 100], B->Winner, static_cast<unsigned long long>(Print.H));
}

// The way to a hundred places in the town, from everywhere in it.
static void Streets()
{
	Town::SelectSiege(false); FPrint Print; double Worst = 0, Sum = 0; int Maps = 0; float WarmX = 0, WarmZ = 700; Town::Push(WarmX, WarmZ, .3f, 0);
	for (unsigned Open : {1u, 9u, 11u, 15u})
	{
		Town::FWays Ways; float DX = 0, DZ = 0; Ways.Step(); Ways.Find(-3, 600, 0, 688, Open, DX, DZ);      // the first one also reads the ground
		for (int Z = 568; Z < 800; Z += 24) for (int X = -172; X < 184; X += 24)
		{
			Ways.Step(); const auto T = FClock::now(); Ways.Find(-3, 600, float(X), float(Z), Open, DX, DZ); const double Ms = Since(T); Worst = std::max(Worst, Ms); Sum += Ms; ++Maps;
			for (int J = 562; J < 800; J += 7) for (int I = -183; I < 184; I += 7) { DX = DZ = 0; const auto Answer = Ways.Find(float(I), float(J), float(X), float(Z), Open, DX, DZ); Print.Add(&Answer, sizeof Answer); Print.Add(&DX, sizeof DX); Print.Add(&DZ, sizeof DZ); if (Answer == Town::FWays::EAnswer::Go) CHECK(std::fabs(std::hypot(DX, DZ) - 1.f) < 1e-3f); }
		}
	}
	std::printf("streets: %.2f ms a map, %.2f at worst. Fingerprint %016llx\n", Sum / Maps, Worst, static_cast<unsigned long long>(Print.H));
}

int main(int ArgC, char** ArgV)
{
	if (ArgC > 1) Fight(!std::strcmp(ArgV[1], "siege"), ArgC > 2 ? uint32_t(std::atoi(ArgV[2])) : 1u, ArgC > 3 ? float(std::atof(ArgV[3])) : 60.f);
	else { Streets(); Fight(true, 1, 60.f); Fight(false, 1, 60.f); }
	std::printf("%d failures\n", Failures); return Failures ? 1 : 0;
}
