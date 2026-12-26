// Can each side win the open-field battle?  From unreal/Strand:
//   g++ -std=c++20 -O2 -ISource/Strand/Core Tests/balance_test.cpp Source/Strand/Core/*.cpp -o /tmp/balance
//   /tmp/balance Content/StrandData/              checks how a battle is scored and decided, a few seconds
//   /tmp/balance Content/StrandData/ 1 2 3 4      then fights whole battles with these seeds, several minutes each. Start one process per core
// sim_test fights with foot and bowmen alone. The game also has two dragons, 120 horsemen and the castle's scorpions, and they change who wins,
// so the whole battles here run them all, in the order of AStrandBattle::Tick. There is no player: he is meant to tip the scale.
#include "StrandClaws.h"
#include "StrandHorse.h"
#include "StrandScorpion.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
using namespace Strand;

static int Failures = 0;
#define CHECK(C) do { if (!(C)) { std::printf("FAILED line %d: %s\n", __LINE__, #C); ++Failures; } } while (0)

static bool Read(const std::string& Base, FBeastRig& Rig)
{
	std::ifstream Bones(Base + ".sbone"), Poses(Base + ".sanim", std::ios::binary); if (!Bones || !Poses) return false;
	const std::string Text((std::istreambuf_iterator<char>(Bones)), {}); const std::vector<char> Raw((std::istreambuf_iterator<char>(Poses)), {});
	int Head[3]; std::memcpy(Head, &Raw[4], 12); std::vector<FBeastClip> Clips;
	for (int I = 0; I < Head[1]; ++I)
	{
		const char* P = &Raw[16 + 28 * size_t(I)]; FBeastClip C; for (int K = 0; K < 16 && P[K]; ++K) C.Name += P[K];
		std::memcpy(&C.First, P + 16, 4); std::memcpy(&C.Last, P + 20, 4); std::memcpy(&C.Seconds, P + 24, 4); Clips.push_back(C);
	}
	std::vector<float> Rows(size_t(Head[0]) * size_t(Head[2]) * 12); std::memcpy(Rows.data(), &Raw[16 + 28 * size_t(Head[1])], Rows.size() * 4);
	return Rig.Load(Text, Clips, Rows.data(), Head[2], Head[0]);
}

// What the defenders lose a second while the attackers hold the first Places of bridge, ford and market
static float Cost(int Places)
{
	FBattle B(1, .1f); const auto Take = [&] { for (int I = 1; I <= Places; ++I) { B.Points[size_t(I)].Hold = -1.f; B.Points[size_t(I)].Owner = Attacker; } };
	float From = 0.f; for (int I = 0; I < 60 * 12; ++I) { Take(); B.Step(1.f / 60); B.Events.clear(); if (I == 60 * 2 - 1) From = B.Drained[Holder]; }
	CHECK(B.Drained[Attacker] == 0.f); return (B.Drained[Holder] - From) / 10.f;
}
static void Scoring()
{
	const float One = Cost(1), Three = Cost(3); std::printf("a place in the attackers' hands costs the defenders %.4f resolve a second\n", One);
	CHECK(Cost(0) == 0.f); CHECK(One > 0.f); CHECK(std::fabs(Three - 3.f * One) < .02f * Three);
	{ FBattle B(1, .1f); B.Time = Nightfall - .1f; for (int I = 0; I < 60 && B.Winner < 0; ++I) B.Step(1.f / 60); CHECK(B.Winner == Holder); }      // the castle still stands at nightfall
	for (int S = 0; S < 2; ++S) { FBattle B(1, .1f); B.Drain(S, 200.f); for (int I = 0; I < 60 && B.Winner < 0; ++I) B.Step(1.f / 60); CHECK(B.Winner == 1 - S); }      // whoever loses heart first loses
}

// Everything in the open field that can change the battle, apart from the player
struct FField
{
	FBattle Sim; FDragon Dragons[2] = {FDragon(0), FDragon(1)}; FClaws Claws[2]; std::vector<FClaws*> All; FBeastWorld World; FCavalry Horses; FScorpions Scorpions;

	FField(uint32_t Seed, const FBeastRig (&Rigs)[2]) : Sim(Seed), Scorpions(Holder, Seed)
	{
		for (int S = 0; S < 2; ++S) { Claws[S].Bind(&Dragons[S], &Rigs[S], Rigs[S].Long); All.push_back(&Claws[S]); }
		Horses.Muster(60, Seed); Sim.Engines = &Scorpions;
		World.Ground = [](float X, float Z) { return HeightAt(X, Z); }; World.Water = [this](float, float) { return Sim.Tide; }; World.Block = [](float& X, float& Z, float R) { return PierPush(X, Z, R); };
		World.Strike = [this](float X, float Z, float Yaw, float Range, float Half, float Harm, float Push, bool bBy, int Side) { return Sim.Maul(X, Z, Yaw, Range, Half, Harm, Side, Push, bBy); };
		World.Press = [this](float X, float Z, float R, int Side) { int N = 0; Sim.Near(X, Z, R, [&](int K, float) { N += Sim.Side[size_t(K)] != Side; }); return N; };
	}
	FField(const FField&) = delete; FField& operator=(const FField&) = delete;

	// As AStrandBattle::StepBeast: the nearest company worth landing among
	bool Crowd(int S, FVec& Where) const
	{
		float Best = 420.f;
		for (const FCompany& U : Sim.Companies)
		{
			if (U.Side == S || U.State >= EState::Rout || U.Alive <= 30) continue;
			const float Y = HeightAt(U.X, U.Z), L = std::hypot(U.X - Dragons[S].Pos.X, U.Z - Dragons[S].Pos.Z);
			if (L < Best && Scorpions.Danger({U.X, Y + 25.f, U.Z}, S) <= .3f) { Best = L; Where = {U.X, Y, U.Z}; }
		}
		return Best < 420.f;
	}
	void Step(float Dt)
	{
		Sim.Step(Dt);
		for (int S = 0; S < 2; ++S)
		{
			FDragon& D = Dragons[S]; FDragon& Foe = Dragons[1 - S];
			const FClawInput In = Claws[S].Think(Dt, World, All, [&](FVec& Where) { return Crowd(S, Where); }, D.Fighting() || Sim.Time < 60.f);
			Claws[S].Step(Dt, In, World, All, [&](const FClawInput&) { D.Pilot(Sim, Dt, Foe, false); }, [&](bool bFire) { D.Breathe(Sim, Dt, bFire, false); D.Scald(Foe, Dt); });
		}
		Scorpions.Step(Sim, Dragons[0], Dragons[1], Dt); Horses.Step(Sim, Dt);
		for (int S = 0; S < 2; ++S) { const FDragon& D = Dragons[S]; if (D.bBreathing && D.bScorching) Horses.Burn(D.Hit.X, D.Hit.Z, 6.f, 2.2f * Dt, S); }
		for (FClaws& C : Claws) { C.Show(Dt, World); C.Notes.clear(); }
		Sim.Events.clear(); Scorpions.Events.clear(); Horses.Events.clear();
	}
};

int main(int ArgC, char** ArgV)
{
	Scoring(); int Wins[2] = {0, 0}; FBeastRig Rigs[2]; const std::string Data = ArgC > 1 ? ArgV[1] : "Content/StrandData/";
	if (ArgC > 2 && !(Read(Data + "dragon_pale", Rigs[0]) && Read(Data + "dragon_rust", Rigs[1]))) { std::printf("No dragons in %s\n", Data.c_str()); return 1; }
	for (int I = 2; I < ArgC; ++I)
	{
		const uint32_t Seed = uint32_t(std::atoi(ArgV[I])); auto F = std::make_unique<FField>(Seed, Rigs); const FBattle& B = F->Sim; float AtCastle = 0.f;
		while (B.Winner < 0 && B.Time < Nightfall + 5.f) { F->Step(1.f / 60); if (B.Front == InCastle && AtCastle == 0.f) AtCastle = B.Time; }
		CHECK(B.Winner >= 0); if (B.Winner < 0) continue; ++Wins[B.Winner];
		std::printf("seed %u: %s win at %.0f s. The castle fight began at %.0f s. Standing %d and %d, resolve %.0f and %.0f\n", Seed, Armies[size_t(B.Winner)].Name, double(B.Time), double(AtCastle), B.Alive[0], B.Alive[1], double(B.Resolve[0]), double(B.Resolve[1])); std::fflush(stdout);
	}
	// A few battles prove nothing about fairness, so the tally is for reading and only a battle without an end is a failure.
	if (ArgC > 2) std::printf("the Blacks won %d, the Greens %d\n", Wins[0], Wins[1]);
	std::printf("%d failures\n", Failures); return Failures ? 1 : 0;
}
