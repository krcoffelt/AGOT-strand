// The player's temporary wounds. From unreal/Strand:
//   g++ -std=c++17 -O2 -ISource/Strand/Core Tests/injury_test.cpp Source/Strand/Core/*.cpp -o /tmp/injury && /tmp/injury
// Where StrandDuel.h is in the project, the wounds are checked with it too.
#include "StrandInjury.h"
#include "StrandContact.h"
#if __has_include("StrandDuel.h")
#include "StrandDuel.h"
#define WITH_DUEL 1
#endif
#include <chrono>
#include <cstdio>
#include <memory>
using namespace Strand;

static int Bad = 0;
static void Check(bool bGood, const char* What, double Value) { if (!bGood || Value != -1) std::printf("%s  %-80s %.3f\n", bGood ? "ok  " : "FAIL", What, Value); Bad += !bGood; }

#if !WITH_DUEL
struct FDuel {};
#endif
struct FScene
{
	FBattle B; FFighter F; FDragon D; std::unique_ptr<FDuel> U; FInjury I; FHeroInput In; bool bBind = false, bFoot = true; float Dt; int Exhales = 0, Grips = 0, Hurts = 0, Bounds = 0, Passes = 0; 
	FScene(int Hero, float Hz, bool bDuel = false) : B(1, .01f), F(B, Heroes[size_t(Hero)]), D(1 - Heroes[size_t(Hero)].Side), U(Fence(bDuel)), I(B, F), Dt(1.f / Hz)
	{
		for (int K = 0; K < B.Count; ++K) if (K != B.Player) B.Out[size_t(K)] = 1;
		F.Pos = {-95.f, HeightAt(-95.f, 55.f), 55.f}; F.LookYaw = F.Yaw = 0; F.Update(Dt, {}, D);
	}
#if WITH_DUEL
	FDuelInput Ask;
	std::unique_ptr<FDuel> Fence(bool bDuel) { return bDuel ? std::make_unique<FDuel>(B, F, 3u) : nullptr; }
	void Fight()
	{
		FHeroInput Now = U->Before(Dt, In, Ask, bFoot); Now = I.Before(Dt, Now, bBind, bFoot, &U->HeavyRecovery);
		F.Update(Dt, Now, D); U->After(Dt, D); I.After(Dt); Ask.Press = EStroke::None;
	}
#else
	std::unique_ptr<FDuel> Fence(bool) { return nullptr; }
#endif
	void Tick() { const FHeroInput Now = I.Before(Dt, In, bBind, bFoot); F.Update(Dt, Now, D); I.After(Dt); Exhales += I.bExhale; Grips += I.bRegrip; Hurts += I.bHurt; Bounds += I.bBound; Passes += I.bPassed; }
	void Run(float Seconds) { for (int N = 0; N < int(std::lround(Seconds / Dt)); ++N) Tick(); }
	// a soldier in front strikes with this attack, exactly as FBattle::Strike reports it
	EBlow Struck(int Move, float Damage)
	{
		int K = 0; while (K == B.Player || B.Side[size_t(K)] == F.Hero.Side) ++K;
		B.PlacePlayer(F.Pos.X, F.Pos.Z, F.Hero.Side); B.Out[size_t(K)] = 0; B.X[size_t(K)] = F.Pos.X; B.Z[size_t(K)] = F.Pos.Z + 1.5f; B.Act[size_t(K)] = EAct::Ready; B.Move[size_t(K)] = uint8_t(Move);      // only so that Near finds him
		B.Step(1e-5f); B.X[size_t(K)] = F.Pos.X; B.Z[size_t(K)] = F.Pos.Z + 1.5f; B.Act[size_t(K)] = EAct::Swing; B.ActT[size_t(K)] = .52f; B.Target[size_t(K)] = B.Player;
		const EBlow R = B.OnPlayerHit(Damage, 0, -1); B.Out[size_t(K)] = 1; B.Act[size_t(K)] = EAct::Ready; B.Step(1e-5f); return R;
	}
};

static void Which()
{
	std::puts("-- which blows wound, and where");
	const EWound Want[10] = {EWound::Arm, EWound::Torso, EWound::Torso, EWound::Leg, EWound::Torso, EWound::Arm, EWound::Torso, EWound::None, EWound::Arm, EWound::Leg}; int Right = 0;
	for (int M = 0; M < 10; ++M) { FScene S(0, 60); S.Struck(M, .1f); Right += S.I.Wound == Want[M]; }
	Check(Right == 10, "each of the ten attacks reaches the part that its clip reaches", Right);
	{ FScene S(0, 60); S.Struck(2, .073f); Check(S.I.Wound == EWound::None, "a light thrust leaves no wound", 0); }
	{ FScene S(0, 60); S.In.bGuard = true; S.Run(.5f); const EBlow R = S.Struck(8, .115f); Check(R == EBlow::Blocked && S.I.Wound == EWound::None && S.I.Blood() == 0.f, "a blow on the shield leaves neither wound nor blood", S.I.Blood()); }
	{ FScene S(0, 60); S.In.bGuard = true; S.Run(.1f); const EBlow R = S.Struck(8, .115f); Check(R == EBlow::Turned && S.I.Wound == EWound::None, "nor does a parried one", double(int(R))); }
	{ FScene S(0, 60); S.B.OnPlayerHit(.3f, 0, 0); Check(S.I.Wound == EWound::None, "nor does fire or deep water", 0); }
	{ FScene S(0, 60); S.B.OnPlayerHit(.3f, 1, 0); Check(S.I.Wound == EWound::Leg, "a horse takes his legs from under him", 0); }
	{ FScene S(0, 60); S.Struck(0, .1f); S.Run(1); S.Struck(9, .1f); Check(S.I.Wound == EWound::Arm, "a second wound does not come at once", 0); S.Run(3); S.Struck(9, .1f); Check(S.I.Wound == EWound::Leg && S.I.Stain[1] > 0 && S.I.Stain[2] > 0, "later it takes the place of the first, whose blood stays", S.I.Wounds); Check(S.Hurts == 1, "each is told once", S.Hurts); }
	// real arrows, through the battle
	int Hits[4] = {}, Shots = 0;
	for (int N = 0; N < 400; ++N)
	{
		FScene S(0, 60); const float High = N % 2 ? .6f : 1.15f; S.B.PlacePlayer(S.F.Pos.X, S.F.Pos.Z, 0); S.B.Side[size_t(S.B.Player)] = 0;
		for (int K = 0; K < N % 40; ++K) S.B.Step(1.f / 60);      // only one in fourteen gets through the mail, so let the dice move on
		for (int A = 0; A < 12; ++A) S.B.Shoot(S.F.Pos.X, S.F.Pos.Y + High, S.F.Pos.Z + 6.f, 0, 0, -60.f, 1, .3f, false);
		for (int K = 0; K < 12 && S.I.Wound == EWound::None; ++K) S.B.Step(1.f / 60);
		if (S.I.Wound != EWound::None) { ++Shots; ++Hits[int(S.I.Wound)]; Check(N % 2 ? S.I.Wound == EWound::Leg : S.I.Wound != EWound::Leg, "arrow", -1); }
		if (Shots > 25) break;
	}
	Check(Hits[2] > 3 && Hits[1] + Hits[3] > 3, "arrows wound where they go in. Arrows that did", Shots);
}

static float Sprint(int Hero, bool bRun, int Move, float Hz) { FScene S(Hero, Hz); if (Move >= 0) S.Struck(Move, .1f); S.F.Pos.Z = -20; S.F.Stamina = 1; S.In.Forward = 1; S.In.bRun = bRun; S.Run(1.2f); const FVec A = S.F.Pos; S.Run(.6f); return std::hypot(S.F.Pos.X - A.X, S.F.Pos.Z - A.Z) / .6f; }
static float Draw(int Move, float Hz) { FScene S(2, Hz); if (Move >= 0) S.Struck(Move, .1f); S.Run(.3f); S.In.bAttack = true; float T = 0; while (S.F.Draw < 1.f && T < 3) { S.Tick(); T += S.Dt; } return T; }
static float Wind(int Move, float Hz) { FScene S(0, Hz); if (Move >= 0) S.Struck(Move, .1f); S.F.Stamina = .1f; S.Run(2); return S.F.Stamina - .1f; }
// the third blow of the old chain: seconds until the weapon is through, and from then until he is free
static void Chain(int Move, float Hz, float& To, float& From)
{
	FScene S(0, Hz); if (Move >= 0) S.Struck(Move, .1f); S.In.bAttack = true; float T = 0; To = From = 0;
	while (S.F.Combo != 2 && T < 4) { S.Tick(); T += S.Dt; } while (S.F.Attack > 0 && S.F.Attack < .6f) { S.Tick(); To += S.Dt; } S.In.bAttack = false; while (S.F.Attack > 0) { S.Tick(); From += S.Dt; }
}
static void Effects()
{
	std::puts("-- what each wound does, at 20 to 144 frames a second");
	for (float Hz : {20.f, 60.f, 144.f})
	{
		const float Tick = 1.f / Hz; std::printf("   %.0f Hz\n", Hz);
		const float Whole = Sprint(0, true, -1, Hz), Hurt = Sprint(0, true, 9, Hz), Walk = Sprint(0, false, -1, Hz), Lame = Sprint(0, false, 9, Hz);
		Check(std::fabs(Hurt / Whole - .8f) < .03f, "leg: share of the sprint that is left", Hurt / Whole); Check(std::fabs(Lame / Walk - 1) < .01f && Hurt > Walk * 1.2f, "leg: the walk is as before, and slower than the sprint", Lame / Walk);
		Check(std::fabs(Sprint(0, true, 0, Hz) / Whole - 1) < .01f, "arm: no effect on the sprint", -1);
		const float D0 = Draw(-1, Hz), D1 = Draw(0, Hz); Check(std::fabs(D1 / D0 - 1 / .82f) < 1.5f * Tick / D0, "arm: a bow takes this much longer to draw", D1 / D0); Check(std::fabs(Draw(9, Hz) - D0) < .001f, "leg: no effect on the bow", -1);
		float A0, A1, B0, B1; Chain(-1, Hz, A0, A1); Chain(0, Hz, B0, B1); Check(std::fabs(A0 - B0) < .001f, "arm: a heavy blow lands as soon as before, seconds", B0); Check(B1 >= A1 && B1 - A1 < .25f * A1 + 1.1f * Tick && (Hz < 30 || B1 > 1.1f * A1), "arm: and its recovery is this much longer", B1 / A1);
		const float W0 = Wind(-1, Hz), W1 = Wind(4, Hz); Check(std::fabs(W1 / W0 - .6f) < .02f, "trunk: share of the stamina that comes back", W1 / W0); Check(std::fabs(Wind(9, Hz) - W0) < .001f, "leg: no effect on stamina", -1);
	}
}
static void Recovery()
{
	std::puts("-- how it passes");
	{ FScene S(0, 60); S.Struck(4, .1f); S.Run(4.8f); Check(S.I.Wound != EWound::None, "it is there for most of a lull", 4.8); S.Run(.4f); Check(S.I.Wound == EWound::None && S.Passes == 1, "and gone after it", 5.2); S.Run(.6f); Check(S.I.Weight == 0 && S.I.Blood() > .4f, "the effect is over and the blood stays", S.I.Blood()); S.Struck(8, .1f); Check(S.I.Wound == EWound::None, "he is spared another for a while", 0); }
	{ FScene S(0, 60); S.Struck(4, .1f); float T = 0; while (S.I.Wound != EWound::None && T < 60) { S.F.Health = S.F.Hero.Health; S.Run(1); T += 1; S.Struck(2, .05f); } Check(T > 13 && T < 16, "under blows without end it still passes, seconds", T); }
	for (float Hz : {20.f, 60.f, 144.f}) { FScene S(0, Hz); S.Struck(9, .1f); S.Run(1); S.bBind = true; float T = 0; while (S.I.Wound != EWound::None && T < 5) { S.Tick(); T += S.Dt; } Check(std::fabs(T - 2.2f) < 1.5f / Hz && S.Bounds == 1, "bound in one hold, seconds", T); }
	{ FScene S(0, 60); S.Struck(9, .1f); S.bBind = true; S.Run(1.5f); S.Struck(2, .05f); S.Tick(); Check(S.I.Binding == 0, "a blow breaks it off", 0); S.Run(2.5f); Check(S.I.Wound != EWound::None && S.I.Binding == 0, "and it does not begin again under the same hold", 0); S.bBind = false; S.Tick(); S.bBind = true; S.Run(2.3f); Check(S.I.Bound == 1, "a fresh hold does it", S.I.Bound); }
	{ FScene S(0, 60); S.Struck(9, .1f); S.bBind = true; S.Run(1); S.In.bGuard = true; S.Tick(); Check(S.I.Binding == 0 && S.F.Guard > 0, "raising the guard breaks it off, and the guard goes up in that frame", S.F.Guard); }
	{ FScene S(0, 60); S.Struck(9, .1f); S.bBind = true; S.Run(1); S.In.bDodge = true; S.Tick(); Check(S.I.Binding == 0 && S.F.Dodging() > 0, "so does a dodge", S.F.Dodging()); }
	{ FScene S(0, 60); S.bBind = true; S.Run(3); Check(S.I.Bound == 0 && S.I.Binding == 0, "a whole man has nothing to bind", 0); }
	{ FScene S(0, 60); S.Struck(9, .1f); S.bBind = true; S.bFoot = false; S.Run(3); Check(S.I.Bound == 0, "nor can he do it in the saddle", 0); }
	{ FScene S(0, 60); S.Struck(9, .1f); S.B.OnPlayerHit(5.f, 0, -1); S.Tick(); Check(S.F.IsDown() && S.I.Wound == EWound::None && S.I.Weight == 0 && S.I.Blood() == 0, "the next to take up his arms is whole", 0); }
	{ FBattle B(1, .01f); FFighter F(B, Heroes[0]); { FInjury I(B, F); } F.Health = 50; B.OnPlayerHit(.1f, 0, -1); Check(F.Health == 40, "and the blows go back to the fighter when it is let go", F.Health); }
}
static void Look()
{
	std::puts("-- how it looks");
	FScene S(0, 60); S.Struck(0, .1f); S.Run(6); Check(S.Grips >= 2 && S.Grips <= 3, "a hurt arm takes hold again, times in 6 s", S.Grips);
	for (int M : {0, 9, 4}) for (int Hero : {0, 1, 2}) for (bool bView : {false, true})
	{      // bones stay rigid, and nothing jumps from one frame to the next
		FScene P(Hero, 60); std::array<float, 62 * 12> Was{}; float Jump = 0, Skew = 0, Far = 0; P.In.Forward = 1; P.In.bRun = true; P.Run(1); P.Struck(M, .1f); if (M != 9) P.In.Forward = 0; P.In.bRun = M == 9;
		for (int N = 0; N < 60 * 9; ++N)
		{
			P.bBind = M != 9 && N > 180; P.In.bGuard = N > 100 && N < 130;
			P.Tick(); std::array<float, 62 * 12> Mat{}; for (int J = 0; J < 62; ++J) Mat[size_t(J * 12)] = Mat[size_t(J * 12 + 5)] = Mat[size_t(J * 12 + 10)] = 1;
			if (bView) P.I.View(Mat.data()); else P.I.Pose(Mat.data());
			for (int J = 0; J < 62; ++J) for (int R = 0; R < 3; ++R) { const float* V = &Mat[size_t(J * 12 + R * 4)]; Skew = std::max(Skew, std::fabs(V[0] * V[0] + V[1] * V[1] + V[2] * V[2] - 1)); }
			for (int J = 0; J < 19; ++J) { const FVec A = FContact::Joint(Mat.data(), J, {.1f, 1.2f, .1f}), C = FContact::Joint(Was.data(), J, {.1f, 1.2f, .1f}); if (N) Jump = std::max(Jump, (A - C).Length()); Far = std::max(Far, (A - FVec{.1f, 1.2f, .1f}).Length()); }
			Was = Mat;
		}
		Check(Skew < 1e-4f && Jump < .045f && Far < .5f && Far > .005f, "pose", -1);
		if (Hero == 0) std::printf("ok    %s, %s: moves up to %.3f m, at most %.3f m in a frame\n", M == 0 ? "arm" : M == 9 ? "leg" : "trunk", bView ? "first person" : "third person", Far, Jump);
	}
	{      // the footfalls: time from left to right against time from right to left
		float Step[2]{}; int Steps = 0; FScene L(0, 144); L.Struck(9, .1f); L.In.Forward = 1; L.Run(1); float Was = L.F.Phase, T = 0; for (int N = 0; N < 144 * 5; ++N) { L.Tick(); T += L.Dt; const bool a = L.F.Phase < Was, b = Was < 3.14159f && L.F.Phase >= 3.14159f; if (a || b) { if (Steps) Step[a] += T; T = 0; ++Steps; } Was = L.F.Phase; }
		const float Ratio = std::max(Step[0], Step[1]) / std::min(Step[0], Step[1]); Check(Ratio > 1.15f && Ratio < 1.9f, "a limp: the longer footfall against the shorter", Ratio);
	}
}
#if WITH_DUEL
static void Duel()
{
	std::puts("-- with the duel");
	const auto Heavy = [](int Move, float Hz, bool bHold)
	{
		FScene S(0, Hz, true); std::array<float, 2> T{}; if (Move >= 0) S.Struck(Move, .1f);
		S.Ask.Press = EStroke::Overhead; S.Ask.bHeld = bHold; S.Fight();
		while (S.U->Phase != EDuelPhase::Recover && T[0] < 3) { S.Fight(); T[0] += S.Dt; } while (S.U->Phase == EDuelPhase::Recover) { S.Fight(); T[1] += S.Dt; }
		return T;
	};
	for (float Hz : {30.f, 60.f, 144.f})
	{
		const auto A = Heavy(-1, Hz, true), C = Heavy(0, Hz, true), L = Heavy(-1, Hz, false), M = Heavy(0, Hz, false);
		Check(std::fabs(A[0] - C[0]) < .001f && std::fabs(C[1] / A[1] - 1.25f) < 1.2f / Hz / A[1], "a held blow lands as soon and takes this much longer to recover from", C[1] / A[1]); Check(L == M, "a tapped one is as before", -1);
	}
}
#endif
int main()
{
	Which(); Effects(); Recovery(); Look();
#if WITH_DUEL
	Duel();
#endif
	FScene S(0, 60); S.Struck(9, .1f); S.In.Forward = 1; S.Run(.5f); std::array<float, 62 * 12> Mat{};
	const auto T0 = std::chrono::steady_clock::now(); for (int N = 0; N < 100000; ++N) { S.I.Before(1e-6f, S.In, false, true); S.I.After(1e-6f); S.I.Pose(Mat.data()); }
	std::printf("a frame of all this takes %.5f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count() / 100000);
	std::puts(Bad ? "FAILED" : "all good"); return Bad != 0;
}
