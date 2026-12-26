// Battles in which everybody does something at random: buttons, orders, mounting, landing, sudden wounds, jumps to other places, odd frame times, new
// battles begun in the middle of things. Nobody checks who wins, only that nothing breaks: every number stays finite and within reason, and with the
// sanitizers on, no memory is misused. It runs the frame of combined_test.cpp for the open field, and the siege beside it. From unreal/Strand:
//   python Tests/run_tests.py chaos
//   g++ -std=c++20 -O1 -g -fsanitize=address,undefined -ISource/Strand/Core Tests/chaos_test.cpp Source/Strand/Core/*.cpp -o /tmp/chaos
//   /tmp/chaos Content/StrandData/                       a few battles of each kind
//   /tmp/chaos Content/StrandData/ field 100 200         seeds 100 to 199. "siege" for the other kind. A seed always gives the same battle
#define main combined_main
#include "combined_test.cpp"
#undef main
#include "StrandScorpion.h"
#include <cstdlib>
#include <random>

static std::mt19937 Dice;
static float Between(float A, float B) { return A + (B - A) * float(Dice() % 1000003u) / 1000003.f; }
static bool Chance(float P) { return Between(0, 1) < P; }
static int Pick(int Count) { return int(Dice() % unsigned(Count)); }
static float AnyWay() { return Between(-1, 1); }

// ---------------------------------------------------------------- what must always hold
struct FWatch
{
	const char* Kind; unsigned Seed; int Frame = 0; bool bGood = true;
	void Within(const char* What, int Index, float Value, float Most)
	{
		if (!bGood || (std::isfinite(Value) && std::fabs(Value) <= Most)) return;
		bGood = false; std::printf("FAIL  %s, seed %u, frame %d: %s of %d is %g\n", Kind, Seed, Frame, What, Index, double(Value));
	}
	void Battle(const FBattle& B)
	{
		for (int I = 0; I < B.Count; ++I)
		{
			if (B.Out[size_t(I)]) continue;
			const size_t K = size_t(I);
			Within("X", I, B.X[K], 4000); Within("Y", I, B.Y[K], 600); Within("Z", I, B.Z[K], 4000); Within("speed", I, std::hypot(B.VX[K], B.VZ[K]), 200); Within("yaw", I, B.Yaw[K], 1e4f);
			Within("health", I, B.Health[K], 1e4f); Within("act", I, B.ActT[K], 100); Within("balance", I, B.Poise[K], 1e4f); Within("wind", I, B.Breath[K], 1e4f); Within("phase", I, B.Phase[K], 1e4f);
			if (B.Target[K] < -1 || B.Target[K] > B.Count) Within("target", I, float(B.Target[K]), 0);
		}
		for (int S = 0; S < 2; ++S) { Within("resolve", S, B.Resolve[size_t(S)], 1e4f); if (B.Alive[size_t(S)] < 0) Within("number alive", S, float(B.Alive[size_t(S)]), 0); }
		for (size_t U = 0; U < B.Companies.size(); ++U) { Within("company", int(U), B.Companies[U].X, 4000); Within("company", int(U), B.Companies[U].Z, 4000); Within("morale", int(U), B.Companies[U].Morale, 100); }
		for (size_t A = 0; A < size_t(FBattle::MaxArrows); ++A) if (B.Arrows.On[A]) Within("arrow", int(A), B.Arrows.X[A] + B.Arrows.Y[A] + B.Arrows.Z[A], 9000);
	}
	void Player(const FFighter& F)
	{
		Within("the player's place", 0, F.Pos.X + F.Pos.Y + F.Pos.Z, 5000); Within("the player's heading", 0, F.LookYaw, 1e4f); Within("the player's health", 0, F.Health, 1000);
		Within("the player's stamina", 0, F.Stamina, 1.01f); Within("the player's blow", 0, F.Attack, 1.01f); Within("the player's draw", 0, F.Draw, 1.01f); Within("the player's step", 0, F.Phase, 1e4f);
	}
	void Dragon(const FDragon& D)
	{      // its speed only has to be finite: one that is set down inside a pier is put outside it within one frame
		Within("dragon's place", D.Side, D.Pos.X + D.Pos.Y + D.Pos.Z, 9000); Within("dragon's speed", D.Side, D.Vel.Length(), 1e7f); Within("dragon's aim", D.Side, D.Aim.Length(), 1.5f);
		Within("dragon's health", D.Side, D.Health, 1000); Within("dragon's fuel", D.Side, D.Fuel, 1.01f);
	}
};

// ---------------------------------------------------------------- what they do
static float FrameTime()
{      // the game never gives more than a twentieth of a second
	const float Usual[] = {.05f, 1 / 30.f, 1 / 60.f, 1 / 144.f, .002f, .0005f, 0.f}; const int K = Pick(8); return K < 7 ? Usual[K] : Between(0, .05f);
}
static void Buttons(FHeroInput& In, FDuelInput& Ask)
{
	if (Chance(.05f)) { In.Forward = AnyWay(); In.Right = Chance(.5f) ? AnyWay() : 0.f; }
	if (Chance(.05f)) In.bRun = !In.bRun;
	if (Chance(.10f)) In.bAttack = !In.bAttack;
	if (Chance(.06f)) In.bGuard = !In.bGuard;
	if (Chance(.02f)) In.bSlow = !In.bSlow;
	if (Chance(.05f)) Ask.bHeld = !Ask.bHeld;
	if (Chance(.08f)) Ask.Press = EStroke(Pick(5));
	In.bDodge = Chance(.03f); Ask.bAlt = Chance(.2f);
	In.LookYaw = Chance(.03f) ? Between(-12, 12) : Between(-.1f, .1f); In.LookPitch = Chance(.03f) ? Between(-4, 4) : Between(-.05f, .05f);
}
static void Trouble(FGame& G)
{      // things that happen to the player, and orders he gives
	if (!G.Fighter) return;
	FFighter& F = *G.Fighter; FHorse& Horse = G.Saddle.Horse;
	if (Chance(.004f)) { F.Pos = Ground(Between(-900, 900), Between(-700, 790)); if (Chance(.5f)) Horse.Place(F.Pos.X + Between(-3, 3), F.Pos.Z + Between(-3, 3), Between(-9, 9)); }
	if (Chance(.01f)) Horse.Health = Chance(.5f) ? .01f : 1.f;
	if (Chance(.01f)) F.Health = Chance(.5f) ? 1.f : 100.f;
	if (Chance(.02f) && G.Sim->OnPlayerHit) { const bool bFire = Chance(.1f); G.Sim->OnPlayerHit(Between(0, 3), bFire ? 0.f : AnyWay(), bFire ? 0.f : AnyWay()); }
	if (Chance(.01f)) F.Command(EOrder(1 + Pick(3)));
	if (Chance(.01f)) G.Sim->UsePower(Between(-900, 900), Between(-600, 800));
}
static void Beasts(FGame& G)
{
	for (size_t S = 0; S < 2; ++S)
	{
		FDragon& D = *G.Dragons[S]; FClawInput& Ask = G.Ask[S];
		if (Chance(.05f)) { Ask.WantYaw = Between(-9, 9); Ask.WantPitch = Between(-1.5f, 1.5f); Ask.Throttle = Between(-1, 2); }
		if (Chance(.05f)) Ask.bFire = !Ask.bFire;
		if (Chance(.05f)) D.Aim = Heading(Between(-9, 9), Between(-1.5f, 1.5f));
		if (Chance(.01f)) D.Fuel = 1;
		if (Chance(.003f) && !D.bGrounded) D.Pos = Ground(Between(-900, 900), Between(-600, 790)) + FVec{0, Between(5, 60), 0};
		if (Chance(.004f)) D.Pierce(Between(0, 60), D.Pos, {AnyWay(), AnyWay(), AnyWay()}, Chance(.5f));
		if (Chance(.002f)) D.Harm(200);
		Ask.bLand = Chance(.02f); Ask.bBite = Chance(.02f);
	}
}

static bool Field(unsigned Seed, const FBeastRig (&Rigs)[2])
{
	Dice.seed(Seed); Town::SelectSiege(false); FWatch Watch{"field", Seed}; FGame G; G.Kind = EWeather(Pick(int(EWeather::Count))); std::unique_ptr<FScorpions> Engines;
	for (int Battles = 1 + Pick(3); Battles > 0; --Battles)
	{      // the next one begins while he rides, burns, falls or strikes
		const float Share = Chance(.1f) ? 1.f : Chance(.3f) ? Between(0, .02f) : Between(.02f, .3f); const int Hero = Pick(8);
		G.Muster(Rigs, Chance(.1f) ? 0u : Dice(), Share); Engines = std::make_unique<FScorpions>(1, Dice()); G.Sim->Engines = Engines.get();
		if (Heroes[size_t(Hero)].Kind != EHeroKind::Rider) G.Begin(Hero);
		if (Chance(.1f) && Share < .4f) EnterMelee(*G.Sim, G.Fighter.get(), *G.Dragons[0], *G.Dragons[1], Hero);
		for (int I = 0; I < 60; ++I) G.Ruins.Add(Makes()[size_t(Pick(int(Makes().size())))].Name, Ground(Between(-300, 300), Between(-300, 500)), Between(-720, 720), Chance(.1f) ? Between(.01f, 4.f) : 1.f);
		if (G.Fighter && Chance(.6f)) G.Saddle.Horse.Place(G.Fighter->Pos.X + 2, G.Fighter->Pos.Z, Between(-9, 9));
		float Dt = FrameTime(); const int Frames = 200 + Pick(700);
		for (Watch.Frame = 0; Watch.Frame < Frames; ++Watch.Frame)
		{
			if (Chance(.03f)) Dt = FrameTime();
			Buttons(G.In, G.Press); G.bBind = Chance(.3f); G.Mount.bMount = Chance(.04f); G.Mount.bWhistle = Chance(.03f); G.Mount.bBrake = Chance(.1f); G.Mount.bAhead = Chance(.5f);
			Trouble(G); Beasts(G);
			if (Chance(.01f)) G.Ruins.Strike(Ground(Between(-300, 300), Between(-300, 500)), {AnyWay(), 0, AnyWay()}, Between(0, 3000), Between(0, 20));
			if (Chance(.01f)) G.Horses.GiveOrder(EOrder(Pick(4)), Pick(2), Between(-500, 500), Between(-500, 500), 130.f, 20.f);
			if (Chance(.02f)) G.Horses.Burn(Between(-500, 500), Between(-500, 500), Between(1, 60), 5, Pick(2));
			G.Tick(Dt); Engines->Step(*G.Sim, *G.Dragons[0], *G.Dragons[1], Dt); G.Horses.Step(*G.Sim, Dt); G.Horses.Events.clear();

			if (!G.Finite()) Watch.Within("the dragons' bodies, scenery or player", 0, NAN, 0);
			if (Watch.Frame % 5 == 0) Watch.Battle(*G.Sim);
			if (G.Fighter) Watch.Player(*G.Fighter);
			for (const auto& D : G.Dragons) Watch.Dragon(*D);
			for (size_t I = 0; I < G.Horses.Riders.size(); ++I) { const FHorse& H = G.Horses.Riders[I].Horse; Watch.Within("rider", int(I), H.X + H.Y + H.Z + H.Speed, 9000); }
			const FHorse& Own = G.Saddle.Horse; Watch.Within("the player's horse", 0, Own.X + Own.Y + Own.Z + Own.Speed, 9000);
			if (!Watch.bGood) return false;
		}
		if (Chance(.5f)) G.Saddle.Leave(*G.Sim);
	}
	return true;
}

static bool Siege(unsigned Seed)
{
	Dice.seed(Seed); Town::SelectSiege(true); FWatch Watch{"siege", Seed}; const int Index = Pick(8); const FHero& Hero = SiegeHero(Index);
	FBattle B(Chance(.5f) ? 948u : Dice(), Chance(.4f) ? 1.f : Between(0, 1)); FDragon Pale(0), Rust(1); FSiege S(B, Index, &Pale, &Rust); if (Chance(.7f)) S.Assign(EDuty(Pick(4))); S.RunTo(1 + Pick(9));
	std::unique_ptr<FFighter> F; std::unique_ptr<FDuel> Duel; std::unique_ptr<FInjury> Injury; FDragon& Foe = Hero.Side ? Pale : Rust;
	if (Hero.Kind != EHeroKind::Rider) { F = std::make_unique<FFighter>(B, Hero); Duel = std::make_unique<FDuel>(B, *F, Dice()); Injury = std::make_unique<FInjury>(B, *F); }
	FFx Fx; FHeroInput Held; FDuelInput Ask; FSiegeKey Keys; const FDragon* const Both[2] = {&Pale, &Rust}; float Dt = 1 / 30.f; const int Frames = 300 + Pick(900);
	for (Watch.Frame = 0; Watch.Frame < Frames && Watch.bGood; ++Watch.Frame)
	{
		if (Chance(.03f)) Dt = FrameTime();
		Wet(B, Between(.7f, 1), 0); B.Step(Dt); Buttons(Held, Ask); FHeroInput In = Held;
		if (Chance(.05f)) Keys.Use = !Keys.Use;
		if (Chance(.05f)) Keys.Alt = !Keys.Alt;
		Keys.Cancel = Chance(.02f); Keys.Next = Chance(.02f); Keys.Fire = In.bAttack;
		if (F)
		{
			if (Chance(.006f))
			{      // to the places where there is something to do
				const FVec Work[] = {EngineSite, RamDoor, Market, Refuge, {S.Ladders[0].X, 11, S.Ladders[0].Z - .8f}, {S.Ladders[1].X, 11, S.Ladders[1].Z - .8f}, {-27, 19, 639}, {Between(-300, 300), 11, Between(400, 790)}}; F->Pos = Work[Pick(8)];
			}
			S.Input(*F, In, Keys, Dt); const bool bOnFoot = !S.Mounted && !S.Engine && !S.Climbing(B.Player);
			In = Duel->Before(Dt, In, Ask, bOnFoot); In = Injury->Before(Dt, In, Chance(.3f), bOnFoot, &Duel->HeavyRecovery); F->Update(Dt, In, Foe); Duel->After(Dt, Foe); Injury->After(Dt); Ask.Press = EStroke::None;
			if (Chance(.02f) && B.OnPlayerHit) B.OnPlayerHit(Between(0, 2), AnyWay(), AnyWay());
			if (Chance(.01f)) F->Command(EOrder(1 + Pick(3)));
		}
		else S.AirInput(Pale, In, Dt);
		if (Chance(.002f)) S.RunTo(1 + Pick(9));
		if (Chance(.005f)) S.Assign(EDuty(Pick(4)));
		if (Chance(.010f)) S.Ignite({Between(-300, 300), Between(0, 30), Between(400, 790)}, Pick(2));
		S.Objective(); S.Action(); S.Title(); S.DutyName();
		const FVec Eye = F ? F->Pos : Pale.Pos; for (const FBattleEvent& E : B.Events) Fx.Event(B, E, Eye); B.Events.clear(); Fx.Step(B, Both, Eye, {0, 0, 1}, Dt); for (auto& New : Fx.New) New.clear(); Fx.Marks.clear();

		if (Watch.Frame % 5 == 0) Watch.Battle(B);
		if (F) Watch.Player(*F);
		Watch.Dragon(Pale); Watch.Dragon(Rust);
	}
	return Watch.bGood;
}

int main(int Count, char** Words)
{
	const std::string Folder = Count > 1 ? Words[1] : "Content/StrandData/"; FBeastRig Rigs[2];
	if (!Read(Folder + "dragon_pale", Rigs[0]) || !Read(Folder + "dragon_rust", Rigs[1])) { std::printf("cannot read the dragons in %s\n", Folder.c_str()); return 1; }
	const std::string Kind = Count > 2 ? Words[2] : ""; const unsigned First = Count > 3 ? unsigned(std::atoi(Words[3])) : 1u, Last = Count > 4 ? unsigned(std::atoi(Words[4])) : First + 8; int Broken = 0, Run = 0;
	for (unsigned Seed = First; Seed < Last; ++Seed)
	{
		if (Kind != "siege") { std::printf("field %u\n", Seed); std::fflush(stdout); Broken += !Field(Seed, Rigs); ++Run; }      // said beforehand, so that a crash has a name
		if (Kind != "field") { std::printf("siege %u\n", Seed); std::fflush(stdout); Broken += !Siege(Seed); ++Run; }
	}
	Town::SelectSiege(false); std::printf("%d battles, %d broken\n%s\n", Run, Broken, Broken ? "FAILED" : "all good"); return Broken ? 1 : 0;
}
