// From unreal/Strand: g++ -std=c++17 -O2 -ISource/Strand/Core Tests/skill_playtest.cpp Source/Strand/Core/*.cpp -o /tmp/play && /tmp/play [hero 0,1,4,5] [runs] [seconds]
// Does skill pay? Drops simulated players into the press at Stone Bridge, 95 seconds into the battle, under the old rules (FFighter by
// itself) and under StrandDuel.h, and counts. Linux or macOS only: every run is a fork of the same moment. About a minute with 12 runs of 30.
//   masher   faces the nearest enemy and strikes as fast as the rules allow
//   turtle   never lowers his guard, and strikes now and then
//   heavy    only ever holds for heavy overheads
//   skilled  sees a wind-up, parries or counters it with a timing error of about 45 ms, mixes and feints his attacks, kicks at a raised
//            guard, saves heavy blows for men who are not looking, and steps back when he is out of breath
#include "StrandDuel.h"
#include "StrandMelee.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <sys/wait.h>
#include <unistd.h>
using namespace Strand;

enum EPlayer { Masher, Turtle, Heavy, Skilled, Players };
static const char* const Names[] = {"masher", "turtle", "heavy", "skilled"};
constexpr float Dt = 1.f / 60.f;
struct FScore { float Kills = 0, Falls = 0, Lost = 0, Counters = 0; };

struct FPlayer
{
	EPlayer Kind; FBattle& B; FFighter& F; FDuel* Duel; std::mt19937 Dice;
	float Next = 0, HoldTill = 0, GuardTill = -1, Early = .1f; int Seen = -1, Answered = -1, Last = 0; bool bWillCounter = false, bWillChange = false;
	float Luck() { return std::uniform_real_distribution<float>(0, 1)(Dice); }
	float Error(float Size) { return std::normal_distribution<float>(0, Size)(Dice); }
	float Off(int K) const { return std::remainder(std::atan2(B.X[size_t(K)] - F.Pos.X, B.Z[size_t(K)] - F.Pos.Z) - F.LookYaw, 6.2831853f); }
	// seconds until this man's blow lands, as FBattle::Step runs it against the player
	float Until(int K) const { const float T = B.ActT[size_t(K)]; return (T < .36f ? (.36f - T) / .62f + .14f : .5f - T) / B.ActRate[size_t(K)]; }
	bool Threat(int K) const { return B.Side[size_t(K)] != F.Hero.Side && B.Act[size_t(K)] == EAct::Swing && B.Target[size_t(K)] == B.Player && B.ActT[size_t(K)] < .5f; }

	void Play(float Time, FHeroInput& In, FDuelInput& Ask)
	{
		const bool bIdle = Duel && Duel->Phase == EDuelPhase::Idle, bSpear = F.Hero.Kind == EHeroKind::Spear;
		int Foe = -1; float Least = 1e9f;
		B.Near(F.Pos.X, F.Pos.Z, 14.f, [&](int K, float D)
		{
			if (B.Side[size_t(K)] == F.Hero.Side) return;
			const float Score = std::sqrt(D) + .8f * std::fabs(Off(K)) + (B.Act[size_t(K)] == EAct::Down ? Kind == Skilled ? 1.f : 2.f : 0.f) - (Kind == Skilled && Threat(K) ? 1.8f : 0.f);
			if (Score < Least) { Least = Score; Foe = K; }
		});
		if (Foe < 0)
		{
			Foe = B.NearestFoe(F.Pos.X, F.Pos.Z, F.Hero.Side, 300.f); if (Foe >= 0) { In.LookYaw = std::clamp(Off(Foe), -6 * Dt, 6 * Dt); In.Forward = 1; } return;
		}
		const float Far = std::hypot(B.X[size_t(Foe)] - F.Pos.X, B.Z[size_t(Foe)] - F.Pos.Z), Way = Off(Foe) + Error(.06f), Want = bSpear ? 2.3f : 1.6f;
		In.LookYaw = std::clamp(Way * 10.f * Dt, -7 * Dt, 7 * Dt); In.Forward = Far > Want ? 1.f : Far < Want - .4f ? -.5f : 0.f;
		bool bReach = std::fabs(Way) < .35f && Far < (bSpear ? 2.8f : 1.9f);
		if (Kind == Masher) { if (!Duel) In.bAttack = bReach; else if (bReach && Time > Next) { Ask.Press = EStroke::Slash; Next = Time + .18f + .08f * Luck(); } return; }
		if (Kind == Turtle) { In.bGuard = true; if (bReach && Time > Next) { Next = Time + 1.6f; if (Duel) Ask.Press = EStroke::Slash; else { In.bAttack = true; In.bGuard = false; } } return; }
		if (Kind == Heavy) { if (bReach && Time > Next) { Ask.Press = EStroke::Overhead; HoldTill = Time + .9f; Next = Time + 1.f; } Ask.bHeld = Time < HoldTill; return; }

		int Coming = -1; float Soon = 9.f; B.Near(F.Pos.X, F.Pos.Z, 3.3f, [&](int K, float) { if (Threat(K) && Until(K) < Soon) { Soon = Until(K); Coming = K; } });
		if (Coming >= 0)
		{
			if (Coming != Seen) { Seen = Coming; bWillCounter = Duel && Luck() < .45f; Early = .10f + Error(.045f); }
			if (!bWillCounter && Soon < Early && GuardTill < Time) GuardTill = Time + Soon + .12f;
			if (Soon < .35f) In.LookYaw = std::clamp(Off(Coming) * 14.f * Dt, -8 * Dt, 8 * Dt);
			if (Soon < .42f && !(Duel && Duel->Phase == EDuelPhase::Release)) bReach = false;
		}
		else Seen = Answered = -1;
		if (bIdle && Duel->Riposte > .05f && !F.bBlocked && Far < 2.05f && std::fabs(Way) < .5f) { Ask.Press = EStroke::Overhead; GuardTill = -1; HoldTill = 0; bWillChange = false; Next = Time + .3f; return; }
		if (bIdle && bWillCounter && Seen >= 0 && Answered != Seen && Soon < .45f)
		{
			In.bGuard = true; const EStroke Same = FDuel::Reads(B.Move[size_t(Seen)]);
			if (Soon < .21f + Error(.03f)) { Answered = Seen; if (Same != EStroke::None) { Ask.Press = Same; GuardTill = -1; HoldTill = 0; bWillChange = false; Next = Time + .3f; } }
			return;
		}
		if (Time < GuardTill && !(Duel && Duel->Phase == EDuelPhase::Windup)) { In.bGuard = true; return; }
		if (!Duel) { In.bAttack = bReach && F.Stamina > .15f; return; }
		if (F.Stamina < .24f) { In.Forward = -1; return; }
		Ask.bHeld = Time < HoldTill;
		if (bWillChange && Duel->Phase == EDuelPhase::Windup && Time > Next - .07f) { bWillChange = false; Ask.Press = Duel->Stroke == EStroke::Thrust ? EStroke::Slash : EStroke::Thrust; return; }
		if (!bReach || !bIdle || Time <= Next) return;
		int What = 1 + int(Luck() * 2.99f); if (What == Last) What = 1 + What % 3;
		Last = What;
		const EAct Act = B.Act[size_t(Foe)];
		if (Act == EAct::Parry) { if (B.ActT[size_t(Foe)] > .45f) return; What = int(EStroke::Kick); }
		Ask.Press = EStroke(What); bWillChange = Luck() < .25f && What != int(EStroke::Kick); HoldTill = 0; Next = Time + .3f;
		if (What != int(EStroke::Kick) && (Act == EAct::Stagger || Act == EAct::Down || (B.Target[size_t(Foe)] != B.Player && Seen < 0))) { HoldTill = Time + .8f; bWillChange = false; }
		Ask.bHeld = Time < HoldTill;
	}
};

static FScore Run(FBattle& B, FFighter& F, FDragon& Enemy, EPlayer Kind, bool bNew, uint32_t Seed, float Seconds)
{
	std::unique_ptr<FDuel> Duel; if (bNew) Duel = std::make_unique<FDuel>(B, F, Seed);
	FPlayer P{Kind, B, F, Duel.get(), std::mt19937(Seed * 77u + 5u)}; const float Late = P.Luck(); const int Before = B.PlayerKills; FScore S; float Health = F.Health;
	for (float Time = 0; Time < Seconds; Time += Dt)
	{
		// Only this corner of the field is kept, to be quick, so the companies are held to the fight that they were in.
		for (FCompany& U : B.Companies) { U.State = EState::Melee; U.Morale = 1; U.bFalling = false; U.Plan = EPlan::Wait; U.Alive = std::max(U.Alive, 120); }
		B.EarX = F.Pos.X; B.EarZ = F.Pos.Z; B.Step(Dt); B.Events.clear();
		FHeroInput In; FDuelInput Ask; if (!F.IsDown() && Time > Late) P.Play(Time, In, Ask);
		if (Duel) In = Duel->Before(Dt, In, Ask, true);
		F.Update(Dt, In, Enemy);
		if (Duel) Duel->After(Dt, Enemy);
		S.Lost += std::max(0.f, Health - F.Health); Health = F.Health;
	}
	S.Kills = float(B.PlayerKills - Before); S.Falls = float(F.Falls); S.Counters = Duel ? float(Duel->Counters) : 0.f; return S;
}
int main(int Count, char** Words)
{
	const int Hero = Count > 1 ? std::atoi(Words[1]) : 0, Runs = Count > 2 ? std::atoi(Words[2]) : 12; const float Seconds = Count > 3 ? float(std::atof(Words[3])) : 30.f;
	if (Hero < 0 || Hero > 5 || Hero % 4 > 1 || Runs < 1) { std::puts("Heroes 0, 1, 4 and 5 fight hand to hand."); return 1; }
	FBattle B(948); FDragon Pale(0), Rust(1); FFighter F(B, Heroes[size_t(Hero)]); EnterMelee(B, &F, Pale, Rust, Hero);
	for (int I = 0; I < B.Count; ++I) if (std::hypot(B.X[size_t(I)] - F.Pos.X, B.Z[size_t(I)] - F.Pos.Z) > 45.f) B.Out[size_t(I)] = 1;
	std::printf("%s, %d runs of %.0f s\n%-6s%-10s%8s%8s%14s%10s\n", Heroes[size_t(Hero)].Name, Runs, Seconds, "rules", "player", "kills", "falls", "health lost", "counters");
	for (bool bNew : {false, true}) for (int K = 0; K < Players; ++K)
	{
		if (!bNew && K == Heavy) continue;      // the old rules have no such thing
		int Pipe[2]; if (pipe(Pipe)) return 1;
		std::fflush(stdout);
		for (int N = 0, Busy = 0; N < Runs; ++N)
		{
			if (Busy == 4) { wait(nullptr); --Busy; }
			if (fork() == 0) { const FScore S = Run(B, F, Hero < 4 ? Rust : Pale, EPlayer(K), bNew, uint32_t(N + 1), Seconds); _exit(write(Pipe[1], &S, sizeof S) == ssize_t(sizeof S) ? 0 : 1); }
			++Busy;
		}
		close(Pipe[1]); FScore All, S; int Got = 0; while (read(Pipe[0], &S, sizeof S) == ssize_t(sizeof S)) { All.Kills += S.Kills; All.Falls += S.Falls; All.Lost += S.Lost; All.Counters += S.Counters; ++Got; }
		close(Pipe[0]); while (wait(nullptr) > 0) {}
		if (Got != Runs) { std::puts("a run died"); return 1; }
		std::printf("%-6s%-10s%8.1f%8.2f%14.0f%10.1f\n", bNew ? "new" : "old", Names[K], All.Kills / Got, All.Falls / Got, All.Lost / Got, All.Counters / Got);
	}
}
