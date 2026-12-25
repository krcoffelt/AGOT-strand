// From unreal/Strand: g++ -std=c++17 -O2 -ISource/Strand/Core Tests/skill_test.cpp Source/Strand/Core/*.cpp -o /tmp/skill && /tmp/skill
// The rules in StrandDuel.h, one at a time, at 20 to 144 frames a second.
#include "StrandDuel.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace Strand;
#define CHECK(C) do { if (!(C)) { std::printf("FAILED %d at %d Hz: %s\n", __LINE__, Rate, #C); std::exit(1); } } while (0)

static int Rate = 60;
constexpr float X0 = -95.f, Z0 = 55.f;

// An empty stretch of field with the fighter on it, looking along +z, and whoever is put in front of him. The battle itself stands still
// unless a check steps it, so that only the rule in question decides.
struct FRing
{
	FBattle B; FFighter F; FDragon D; std::unique_ptr<FDuel> Duel; FHeroInput In; FDuelInput Ask; float Time = 0;
	explicit FRing(int Hero = 0, float X = X0, float Z = Z0) : B(5, .01f), F(B, Heroes[size_t(Hero)]), D(1 - Heroes[size_t(Hero)].Side)
	{
		for (int I = 0; I < B.Count; ++I) B.Out[size_t(I)] = 1;
		F.Pos = {X, HeightAt(X, Z), Z}; F.LookYaw = F.Yaw = 0; D.Pos = {500, 200, 500}; B.PlacePlayer(X, Z, F.Hero.Side);
		Duel = std::make_unique<FDuel>(B, F);
	}
	int Man(int N, bool bFoe, float X, float Z, float Yaw = 3.14159265f)
	{
		const int Side = bFoe ? 1 - F.Hero.Side : F.Hero.Side, I = (Side ? B.Initial[0] : 0) + N;
		B.Out[size_t(I)] = 0; B.X[size_t(I)] = F.Pos.X + X; B.Z[size_t(I)] = F.Pos.Z + Z; B.Y[size_t(I)] = HeightAt(B.X[size_t(I)], B.Z[size_t(I)]); B.Yaw[size_t(I)] = Yaw; B.Arm[size_t(I)] = Blade; B.Act[size_t(I)] = EAct::Stagger;
		return I;
	}
	void Ready() { std::vector<float> X = B.X, Z = B.Z, Yaw = B.Yaw; std::vector<EAct> Act = B.Act; std::vector<float> T = B.ActT; std::fill(B.Act.begin(), B.Act.end(), EAct::Stagger); std::fill(B.ActT.begin(), B.ActT.end(), 0.f); B.Step(.0005f); B.X = X; B.Z = Z; B.Yaw = Yaw; B.Act = Act; B.ActT = T; B.Events.clear(); }      // so that the grid knows where they are
	void Frame() { const float Dt = 1.f / Rate; F.Update(Dt, Duel->Before(Dt, In, Ask, true), D); Duel->After(Dt, D); Ask.Press = EStroke::None; Time += Dt; }
	void Run(float Seconds) { for (float T = 0; T < Seconds - 1e-4f; T += 1.f / Rate) Frame(); }
	// Taps or holds, and goes on until the hands are free. Returns when the blow landed, or -1.
	float Blow(EStroke What, bool bHold = false)
	{
		Ask.Press = What; Ask.bHeld = bHold; float Landed = -1, T = 0;
		do { Frame(); T += 1.f / Rate; if (F.bLanded && Landed < 0) Landed = T; } while (Duel->Phase != EDuelPhase::Idle && T < 3.f);
		Ask.bHeld = false; return Landed;
	}
};

static void Attacks()
{
	const EStroke All[] = {EStroke::Slash, EStroke::Overhead, EStroke::Thrust};
	for (EStroke What : All) for (bool bHold : {false, true})
	{
		FRing R; const int K = R.Man(0, true, 0, 1.6f); R.Ready();
		const float At = R.Blow(What, bHold);
		CHECK(At > (bHold ? .5f : .2f) && At < (bHold ? .85f : .5f));
		CHECK(R.F.LastHits.Struck == 1 && (bHold ? R.B.Dead[size_t(K)] > 0.f : R.B.Dead[size_t(K)] == 0.f && R.B.Health[size_t(K)] < 1.f));
	}
	{      // one press, one blow: holding the button gives a heavy one and then nothing
		FRing R; R.Man(0, true, 0, 5.f); R.Ready(); R.In.bAttack = true; int Began = 0; for (int I = 0; I < Rate * 4; ++I) { R.Frame(); Began += R.Duel->bBegan; } CHECK(Began == 1);
	}
	for (bool bHold : {false, true})
	{      // a hurt arm is slower back from a heavy blow, and from nothing else
		float Took[2]; for (int W = 0; W < 2; ++W) { FRing R; R.Man(0, true, 0, 1.6f); R.Ready(); R.Duel->HeavyRecovery = W ? 1.5f : 1.f; R.Blow(EStroke::Overhead, bHold); Took[W] = R.Time; CHECK(R.Duel->HeavyRecovery == (W ? 1.5f : 1.f)); }
		CHECK(bHold ? Took[1] > Took[0] + .04f : Took[1] == Took[0]);
	}
	{      // a held slash goes on through three men, a tapped one stops in the first
		for (bool bHold : {false, true}) { FRing R; for (int I = 0; I < 3; ++I) R.Man(I, true, (I - 1) * .85f, 1.45f); R.Ready(); R.Blow(EStroke::Slash, bHold); CHECK(R.F.LastHits.Struck == (bHold ? 3 : 1)); }
	}
	{      // a thrust stops at the first body, and a friend in the way takes no harm
		FRing R; R.Man(0, true, 0, 1.2f); const int Behind = R.Man(1, true, 0, 1.95f); R.Ready(); R.Blow(EStroke::Thrust, true); CHECK(R.F.LastHits.Struck == 1 && R.B.Health[size_t(Behind)] == 1.f);
		FRing S; const int Friend = S.Man(0, false, 0, .9f), Foe = S.Man(1, true, 0, 1.8f); S.Ready(); CHECK(S.Blow(EStroke::Thrust) < 0.f && S.B.Health[size_t(Friend)] == 1.f && S.B.Health[size_t(Foe)] == 1.f);
	}
	{      // turning with a cut brings it there sooner than turning away from it
		float At[2]; for (int W = 0; W < 2; ++W)
		{
			FRing R; R.Man(0, true, .25f, 1.6f); R.Ready(); R.Ask.Press = EStroke::Slash; R.Frame(); const float Way = R.Duel->bFromLeft ? -1.f : 1.f; At[W] = 9;
			for (int I = 0; I < Rate; ++I) { R.In.LookYaw = R.Duel->Phase == EDuelPhase::Release ? (W ? -Way : Way) * 9.f / Rate : 0.f; R.Frame(); if (R.F.bLanded) { At[W] = R.Time; break; } }
		}
		CHECK(At[0] < 9 && At[0] < At[1]);
	}
}
static void Walls()
{
	// Beside a pier of the bridge a cut hits the stone and a thrust along it does not.
	int Pier = 0; while (!PierExists(Pier)) --Pier;
	for (EStroke What : {EStroke::Slash, EStroke::Thrust})
	{
		FRing R(0, -6.0f, Pier * BridgeStep - 1.6f); const int K = R.Man(0, true, -.05f, 1.8f); R.Ready(); bool bClang = false;
		R.Ask.Press = What; for (int I = 0; I < Rate; ++I) { R.Frame(); bClang |= R.Duel->bClanged; if (I == 0 && What == EStroke::Slash) R.Duel->bFromLeft = true; }      // from the side of the stone
		CHECK(bClang == (What == EStroke::Slash)); CHECK((R.B.Health[size_t(K)] < 1.f) == (What == EStroke::Thrust));
	}
}
static void Guards()
{
	const auto Parry = [](FRing& R, int K) { R.B.Act[size_t(K)] = EAct::Parry; R.B.ActT[size_t(K)] = .4f; R.B.Poise[size_t(K)] = 1.f; };
	{      // a raised guard stops a tapped blow. A boot opens it
		FRing R; const int K = R.Man(0, true, 0, 1.3f); Parry(R, K); R.Ready(); R.Blow(EStroke::Slash); CHECK(R.F.LastHits.Caught && R.B.Health[size_t(K)] == 1.f);
		Parry(R, K); R.B.X[size_t(K)] = X0; R.B.Z[size_t(K)] = R.F.Pos.Z + 1.25f; R.Ready(); R.Blow(EStroke::Kick); CHECK(R.Duel->Opened == 1 && (R.B.Act[size_t(K)] == EAct::Stagger || R.B.Act[size_t(K)] == EAct::Down));
	}
	for (int Case = 0; Case < 4; ++Case)
	{      // a man already striking goes through with it after a tapped cut. An early thrust, a heavy blow or a boot stops him
		FRing R; const int K = R.Man(0, true, 0, 1.3f); R.B.Act[size_t(K)] = EAct::Swing; R.B.ActT[size_t(K)] = .2f; R.B.Target[size_t(K)] = R.B.Player; R.Ready();
		R.Blow(Case == 0 ? EStroke::Slash : Case == 1 ? EStroke::Thrust : Case == 2 ? EStroke::Overhead : EStroke::Kick, Case == 2); CHECK((R.B.Act[size_t(K)] == EAct::Swing) == (Case == 0)); CHECK(R.B.Health[size_t(K)] < 1.f);
	}
	{      // a slash changed for a thrust goes past the men who answered the slash
		int Fooled = 0, Caught = 0;
		for (int N = 0; N < 60; ++N)
		{
			FRing R; R.Duel = nullptr; R.Duel = std::make_unique<FDuel>(R.B, R.F, uint32_t(N + 1)); const int K = R.Man(0, true, 0, 1.6f); R.B.Act[size_t(K)] = EAct::Ready; R.B.Seed[size_t(K)] = .5f / 37.7f; R.Ready();
			R.Ask.Press = EStroke::Slash; R.Run(.23f); R.Ask.Press = EStroke::Thrust; bool bLanded = false, bCaught = false;
			for (int I = 0; I < Rate; ++I) { R.Frame(); R.B.ActT[size_t(K)] = std::min(.99f, R.B.ActT[size_t(K)] + R.B.ActRate[size_t(K)] / Rate); if (R.F.bLanded) { bLanded = true; bCaught = R.F.LastHits.Caught; } }
			Fooled += bLanded && !bCaught && R.Duel->Opened; Caught += bCaught;
		}
		CHECK(Fooled > 5 && Caught == 0);
	}
	{      // pulled out of the wind-up: nothing lands, the guard is up, and it has cost a little
		FRing R; const int K = R.Man(0, true, 0, 1.5f); R.Ready(); R.Ask.Press = EStroke::Overhead; R.Run(.12f); R.In.bGuard = true; R.Run(.4f); CHECK(R.Duel->Feints == 1 && R.B.Health[size_t(K)] == 1.f && R.F.Guard > .9f && R.F.Stamina < .95f);
	}
}
static void Defence()
{
	const auto Attacker = [](FRing& R, int Move) { const int K = R.Man(0, true, 0, 1.5f); R.B.Act[size_t(K)] = EAct::Swing; R.B.ActT[size_t(K)] = .52f; R.B.Target[size_t(K)] = R.B.Player; R.B.Move[size_t(K)] = uint8_t(Move); return K; };
	const auto Struck = [](FRing& R) { return R.B.OnPlayerHit(.1f, 0.f, -1.f); };
	for (bool bMatch : {true, false})
	{      // from guard, the same attack just before his lands beats it aside. Another is simply too late
		FRing R; Attacker(R, 2); R.Ready(); R.In.bGuard = true; R.Run(.5f); R.Ask.Press = bMatch ? EStroke::Thrust : EStroke::Overhead; R.Run(.1f);
		const EBlow Got = Struck(R); CHECK((Got == EBlow::Turned) == bMatch); CHECK(R.Duel->Counters == int(bMatch)); CHECK((R.F.Health == R.F.Hero.Health) == bMatch);
	}
	{      // the same press without a guard first is no counter
		FRing R; Attacker(R, 2); R.Ready(); R.Run(.3f); R.Ask.Press = EStroke::Thrust; R.Run(.1f); CHECK(Struck(R) == EBlow::Landed && R.Duel->Phase == EDuelPhase::Recover);
	}
	{      // a parry answers the first man and, for a moment, the second
		FRing R; Attacker(R, 1); R.Ready(); R.In.bGuard = true; R.Run(.1f); CHECK(Struck(R) == EBlow::Turned && R.Duel->Riposte > .4f); R.Run(.2f); CHECK(Struck(R) == EBlow::Turned); R.Run(.1f); CHECK(Struck(R) == EBlow::Blocked);
	}
	{      // nobody stands behind a shield for ever
		FRing R; Attacker(R, 0); R.Ready(); R.In.bGuard = true; R.Run(.6f); int Blocks = 0; while (R.Duel->Breaks == 0 && Blocks < 40) { CHECK(Struck(R) == EBlow::Blocked); ++Blocks; R.Run(.3f); }
		CHECK(Blocks >= 5 && Blocks <= 12 && R.Duel->Broken > 0.f); CHECK(Struck(R) == EBlow::Landed); R.In.bGuard = false; R.Run(2.f); R.In.bGuard = true; R.Run(.5f); CHECK(Struck(R) == EBlow::Blocked);
	}
	{      // arrows and fire are FFighter's own affair
		FRing R; R.Ready(); R.In.bGuard = true; R.Run(.5f); R.Ask.Press = EStroke::Thrust; R.Run(.1f); CHECK(Struck(R) == EBlow::Landed && R.Duel->Counters == 0);
	}
	{      // spent, his blows are slow and weak and he cannot make a heavy one
		FRing R; const int K = R.Man(0, true, 0, 1.6f); R.Ready(); R.F.Stamina = .1f; R.Blow(EStroke::Overhead, true); CHECK(!R.Duel->bHeavy && R.B.Health[size_t(K)] < 1.f && R.B.Dead[size_t(K)] == 0.f && R.B.Health[size_t(K)] > .4f);
	}
}
static void Passing()
{
	{      // an archer and a man in the saddle never notice it
		FRing A(2), C(2); for (int I = 0; I < Rate; ++I) { FHeroInput In; In.Forward = 1; In.bAttack = I < Rate / 2; const float Dt = 1.f / Rate; A.F.Update(Dt, A.Duel->Before(Dt, In, {}, true), A.D); A.Duel->After(Dt, A.D); C.F.Update(Dt, In, C.D); CHECK(A.F.Pos.Z == C.F.Pos.Z && A.F.Draw == C.F.Draw && A.F.Attack == C.F.Attack); }
		FRing M; FHeroInput In; In.bAttack = true; const FHeroInput Out = M.Duel->Before(.02f, In, {}, false); CHECK(Out.bAttack && M.Duel->Phase == EDuelPhase::Idle);
	}
	{      // FFighter never strikes by itself underneath
		FRing R; const int K = R.Man(0, true, 0, 2.05f); R.Ready(); R.In.bAttack = true; R.In.Forward = -.5f; R.Run(1.5f); CHECK(R.B.Health[size_t(K)] == 1.f);
	}
	{      // and gets its own rules back afterwards
		FRing R; R.Duel.reset(); R.In.bGuard = true; R.F.Update(.02f, R.In, R.D); CHECK(R.B.OnPlayerHit(.1f, 0.f, -1.f) == EBlow::Turned);
	}
}
int main()
{
	for (int Hz : {20, 30, 60, 120, 144}) { Rate = Hz; Attacks(); Walls(); Guards(); Defence(); Passing(); }
	std::puts("Attacks, reach, walls, friends, feints, kicks, counters, parries, broken guards and tired arms passed at 20 to 144 Hz.");
}
