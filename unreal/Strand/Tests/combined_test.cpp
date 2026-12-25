// The new parts together, in the order in which AStrandBattle::Tick runs them once COMBINED.patch is in: the player's duel and his wounds, the weather, the saddle, the dragons'
// bodies, dragonfire and damage to the scenery. Each part has its own test; this one looks only at where they meet. From unreal/Strand:
//   g++ -std=c++20 -O2 -ISource/Strand/Core Tests/combined_test.cpp Source/Strand/Core/*.cpp -o /tmp/combined && /tmp/combined Content/StrandData/
#include "StrandClaws.h"
#include "StrandDamage.h"
#include "StrandDuel.h"
#include "StrandFx.h"
#include "StrandInjury.h"
#include "StrandMelee.h"
#include "StrandSaddle.h"
#include "StrandSiege.h"
#include "StrandWeather.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
using namespace Strand;

static int Bad = 0;
static void Check(bool bGood, const char* What, double Value) { std::printf("%s  %-78s %.3f\n", bGood ? "ok  " : "FAIL", What, Value); Bad += !bGood; }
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
static double Ms(std::chrono::steady_clock::time_point From) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - From).count(); }

// The patch gives FBattle its Grip. Without the patch there is nothing to set.
template <class T> static auto Wet(T& B, float Grip, int) -> decltype(void(B.Grip)) { B.Grip = Grip; }
template <class T> static void Wet(T&, float, long) {}

// Everything that a frame of the game runs, apart from drawing. The members stand in the order they have in AStrandBattle, so they also go in that order.
struct FGame
{
	std::unique_ptr<FBattle> Sim; std::unique_ptr<FFighter> Fighter; std::unique_ptr<FDragon> Dragons[2]; std::unique_ptr<FDuel> Duel; std::unique_ptr<FInjury> Injury;
	FWeather Air; EWeather Kind = EWeather::Dry; float Clock = 0; FFx Fx; FDamage Ruins; FClaws Claws[2]; std::vector<FClaws*> All; FBeastWorld World; FClawInput Ask[2];
	FHeroInput In; FDuelInput Press; FCavalry Horses; FSaddle Saddle; FSaddleAsk Mount; bool bBody = true, bBind = false;
	double Body = 0, Fire = 0, Damage = 0, Fight = 0; int Frames = 0; double Sky = 0;
	FGame() { Air.Survey(); }

	void Muster(const FBeastRig (&Rigs)[2], uint32_t Seed, float Share = 1.f)
	{      // as AStrandBattle::Muster with the patch
		Injury.reset(); Duel.reset(); Fighter.reset(); Sim = std::make_unique<FBattle>(Seed, Share); for (int S = 0; S < 2; ++S) Dragons[S] = std::make_unique<FDragon>(S);
		Fx.Reset(); Fx.Now += 60.f; Ruins.Reset(); Ruins.Changed.clear(); Air.Reset(Seed, Kind); Clock = 0; Saddle = FSaddle{}; Horses = FCavalry{}; Horses.Muster(60, Seed); All.clear();
		for (int S = 0; S < 2; ++S) { Claws[S].Bind(Dragons[S].get(), &Rigs[S], Rigs[S].Long); All.push_back(&Claws[S]); }
		World.Ground = [](float X, float Z) { return HeightAt(X, Z); }; World.Water = [this](float, float) { return Sim->Tide; }; World.Block = [](float& X, float& Z, float R) { return PierPush(X, Z, R); };
		World.Strike = [this](float X, float Z, float Yaw, float Range, float Half, float Harm, float Push, bool bBy, int Side) { return Sim->Maul(X, Z, Yaw, Range, Half, Harm, Side, Push, bBy); };
	}
	void Begin(int Hero) { Fighter = std::make_unique<FFighter>(*Sim, Heroes[size_t(Hero)]); Duel = std::make_unique<FDuel>(*Sim, *Fighter, 5u); Injury = std::make_unique<FInjury>(*Sim, *Fighter); Saddle.Muster(*Fighter, 5); }
	void Tick(float Dt, bool bBattle = true)
	{
		Clock += Dt; const auto W0 = std::chrono::steady_clock::now(); Air.Step(Clock); Air.Carry(*Sim, Dt); Sky += Ms(W0);
		Wet(*Sim, Air.Grip(), 0);
		if (bBattle) Sim->Step(Dt);
		if (Fighter)
		{
			const auto T0 = std::chrono::steady_clock::now(); FDragon& Foe = *Dragons[1 - Fighter->Hero.Side];
			FHeroInput Now = Duel->Before(Dt, In, Press, !Saddle.Mounted()); Now = Injury->Before(Dt, Now, bBind, !Saddle.Mounted(), &Duel->HeavyRecovery); Saddle.Step(*Sim, *Fighter, Horses, Foe, Now, Mount, Dt); Duel->After(Dt, Foe); Injury->After(Dt);
			Press.Press = EStroke::None; Mount = {}; Fight += Ms(T0);
		}
		const auto T1 = std::chrono::steady_clock::now();
		for (int S = 0; S < 2; ++S)
		{
			FDragon& D = *Dragons[S]; Ask[S].bOwn = true;
			Claws[S].Step(Dt, Ask[S], World, All, [&](const FClawInput& How) { D.Fly(*Sim, Dt, How.WantYaw, How.WantPitch, How.Throttle, How.bFire, false); }, [&](bool bFire) { D.Breathe(*Sim, Dt, bFire, false); });
			Ask[S].bLand = false;
		}
		for (int S = 0; S < 2; ++S)
		{      // ShowBeasts: the fire of the frame before leads the neck, and a foot may come down on a wagon
			const FFlame& Flame = Fx.Jets[size_t(S)].Flame; Claws[S].Blast = Flame.Force; Claws[S].Draw = Flame.Throat; if (bBody) Claws[S].Show(Dt, World);
			for (const FClawNote& N : Claws[S].Notes)
			{
				Fx.Claw(*Sim, N, Claws[S].Length); const FVec Ahead = Heading(Dragons[S]->Yaw, 0.f);
				if (N.What == EClawEvent::Touchdown) Ruins.Strike(N.At, Ahead, 350.f + 900.f * N.Force, Claws[S].Length * .25f); else if (N.What == EClawEvent::Step) Ruins.Strike(N.At, Ahead, 160.f * N.Force, 1.8f);
			}
		}
		Body += Ms(T1); const auto T2 = std::chrono::steady_clock::now();
		const FDragon* const Both[2] = {Dragons[0].get(), Dragons[1].get()}; const FVec Eye = Fighter ? Fighter->Pos + FVec{0, 2, 0} : Dragons[0]->Pos;
		for (const FBattleEvent& E : Sim->Events) Fx.Event(*Sim, E, Eye); Sim->Events.clear();
		const auto W1 = std::chrono::steady_clock::now(); for (int S = 0; S < 2; ++S) Air.Beat(*Dragons[S], S, Dt); Air.Tell(Ruins); Air.Tell(Fx); Sky += Ms(W1);
		Fx.Step(*Sim, Both, Eye, {0, 0, 1}, Dt); Fire += Ms(T2); const auto W2 = std::chrono::steady_clock::now(); Air.Blow(Fx, *Sim, Eye, Dt); Sky += Ms(W2);
		const auto T3 = std::chrono::steady_clock::now(); for (const FHotSpot& H : Fx.Hot) Ruins.Heat(H.At, H.Radius, H.Flux, Dt);
		Ruins.Join(Fx.Town); Ruins.Step(Dt); Ruins.Show(Fx, Eye, Dt); Ruins.Changed.clear(); Ruins.Notes.clear(); Damage += Ms(T3);
		for (auto& New : Fx.New) New.clear(); Fx.Marks.clear(); ++Frames;
	}
	bool Finite() const
	{
		bool b = true; for (const FClaws& C : Claws) for (float V : C.Body.Rows()) b = b && std::isfinite(V);
		for (const FThing& T : Ruins.Things) b = b && std::isfinite(T.Warm + T.Fuel + T.Flame); for (const FHotSpot& H : Fx.Hot) b = b && std::isfinite(H.At.X + H.At.Y + H.At.Z + H.Flux);
		if (Fighter) b = b && std::isfinite(Fighter->Pos.X + Fighter->Pos.Z + Fighter->LookYaw + Fighter->Stamina + Fighter->Attack + Injury->Weight + Injury->Dip()); return b;
	}
};
static FVec Ground(float X, float Z) { return {X, HeightAt(X, Z), Z}; }

// A dragon flies over a row of tents and breathes: the neck follows the fire that is drawn, and only that fire sets the tents alight.
static void Pass(const FBeastRig (&Rigs)[2], float Hz, EWeather Kind = EWeather::Dry)
{
	const float Dt = 1.f / Hz; FGame G; G.Kind = Kind; G.Muster(Rigs, 7, .06f); for (int I = 0; I < 40; ++I) G.Ruins.Add("tent_b", Ground(60.f + (I % 2 ? 6.f : -6.f), -200.f + 6.f * I), 0);
	FDragon& D = *G.Dragons[1]; D.Pos = {60, HeightAt(60, -300) + 34.f, -300}; D.Yaw = 0; D.Speed = 40; G.Dragons[0]->Pos = {-900, 200, -900};
	int Early = 0, Lit = 0, Hot = 0, Breaths = 0; float Hard = 0, Most = 0, Least = 9, Shut = 9, Wide = 0; bool bBlew = false, bFinite = true;
	for (int I = 0; I < int(9 * Hz); ++I)
	{
		D.Fuel = 1; D.Aim = Heading(0, -.42f); G.Ask[1].WantYaw = 0; G.Ask[1].bFire = I > int(Hz); G.Tick(Dt, false); const FFlame& F = G.Fx.Jets[1].Flame; Hot += !G.Fx.Hot.empty(); bFinite = bFinite && G.Finite();
		if (!Hot) for (const FThing& T : G.Ruins.Things) Early += T.Warm > 16.f || T.Flame > 0.f;
		if (F.Force > .3f && !bBlew) ++Breaths; bBlew = F.Force > .3f; Hard = std::max(Hard, F.Force); if (I > int(2 * Hz)) { Most = std::max(Most, F.Force); Least = std::min(Least, F.Force); }
		const FBeastBody& B = G.Claws[1].Body; const float Open = std::acos(std::clamp(B.Up(Rigs[1].Jaw, {0, 0, 1}).Dot(B.Up(Rigs[1].Head, {0, 0, 1})), -1.f, 1.f)); if (I > int(2 * Hz)) { Shut = std::min(Shut, Open); Wide = std::max(Wide, Open); }
	}
	for (const FThing& T : G.Ruins.Things) Lit += T.Fuel < 1.f; std::printf("-- a pass over tents at %.0f Hz%s\n", Hz, Kind == EWeather::Storm ? ", in a storm" : "");
	Check((G.Ruins.Rain > .5f) == (Kind == EWeather::Storm) && G.Ruins.Rain == G.Fx.Rain && G.Ruins.Breeze.X == G.Fx.Air.X, "fire and scenery feel the same weather. Rain", G.Ruins.Rain);
	Check(bFinite, "every number is finite", bFinite); Check(Breaths >= 3 && Least < .05f && Most > .6f, "the fire comes in breaths. How many", Breaths); Check(Wide - Shut > .2f, "the jaw opens and shuts with them, radians", Wide - Shut);
	Check(Early == 0, "nothing warms before the fire lands", Early); Check(Lit >= 4 && Lit < 40, "tents under the breath catch, the others do not. Tents alight", Lit);
}
// A dragon comes down on a wagon park.
static void Landing(const FBeastRig (&Rigs)[2])
{
	FGame G; G.Muster(Rigs, 7, .06f); FDragon& D = *G.Dragons[1]; const float X = -95, Z = -60; D.Pos = {X, HeightAt(X, Z) + 30.f, Z}; D.Yaw = 0; D.Speed = 18; G.Dragons[0]->Pos = {-900, 200, -900};
	for (int A = -6; A <= 6; ++A) for (int B = -4; B < 26; ++B) G.Ruins.Add("wagon", Ground(X + A * 6.f, Z + B * 6.f), 0);
	bool bDown = false; int Broken = 0, Before = 0; float Rise = 0;
	for (int I = 0; I < 60 * 14; ++I)
	{
		G.Ask[1].bLand = I == 5; G.Ask[1].WantYaw = 0; G.Tick(1 / 60.f, false); bDown |= D.bGrounded; int Now = 0; for (const FThing& T : G.Ruins.Things) Now += T.Look == EWreck::Wrecked; if (!bDown) Before = Now; Broken = Now;
		for (const FBit& B : G.Ruins.Bits) Rise = std::max(Rise, B.At.Y - HeightAt(B.At.X, B.At.Z));
	}
	std::puts("-- landing among wagons"); Check(bDown, "it lands", bDown); Check(Before == 0 && Broken >= 1 && Broken < 40, "it breaks the wagons it comes down on, and no others. Wagons", Broken); Check(G.Finite() && Rise < 15.f, "and nothing flies away. Highest piece, metres", Rise);
}
// The saddle takes the blows meant for a rider and gives them back to whoever had them before: with the patch, that is the duel.
static void Riding(const FBeastRig (&Rigs)[2])
{
	FGame G; G.bBody = false; G.Muster(Rigs, 3, 1.f); G.Begin(0); FFighter& F = *G.Fighter; F.Pos.X = -60; F.Pos.Z = Heroes[0].Side == Attacker ? -150.f : 40.f; G.Saddle.Horse.Place(F.Pos.X + 4, F.Pos.Z, 0); G.Dragons[0]->Pos = {-900, 200, -900}; G.Dragons[1]->Pos = {900, 200, -900};
	const auto Run = [&](float Seconds) { for (int I = 0; I < int(Seconds * 60); ++I) G.Tick(1 / 60.f, false); };
	const auto Parry = [&] { Run(1.f); G.In.bGuard = true; Run(.1f); const EBlow R = G.Sim->OnPlayerHit(.1f, -std::sin(F.LookYaw), -std::cos(F.LookYaw)); const bool bGood = R == EBlow::Turned && G.Duel->Riposte > 0.f; G.In.bGuard = false; Run(.7f); return bGood; };
	std::puts("-- the duel and the saddle"); Check(Parry(), "on foot, a parry opens a riposte", 1);
	G.Mount.bWhistle = true; Run(2.5f); G.Press.Press = EStroke::Overhead; Run(.1f); G.Mount.bMount = true; Run(.05f); Check(G.Duel->Phase == EDuelPhase::Windup && !G.Saddle.Mounted(), "nobody mounts in the middle of a blow, as before", 0);
	Run(1.5f); G.Mount.bMount = true; Run(2.f); Check(G.Saddle.InSaddle() && F.Attack == 0.f, "and once it is over he does", F.Attack);
	G.In.Forward = 1; Run(2.f); G.Press.Press = EStroke::Thrust; Run(.2f); Check(G.Duel->Phase == EDuelPhase::Idle, "in the saddle the new blows are off", 0); G.In.bAttack = true; float Struck = 0; for (int I = 0; I < 40; ++I) { G.Tick(1 / 60.f, false); Struck = std::max(Struck, G.Saddle.Strike); } G.In.bAttack = false; Check(Struck > .5f, "and the rider's own work", Struck);
	G.In.Forward = 0; Run(3.f); G.Mount.bMount = true; Run(2.5f); Check(!G.Saddle.Mounted(), "he gets down", 0); Check(Parry(), "and parries again by the new rules", 1);
	G.Mount.bWhistle = true; Run(3.f); G.Mount.bMount = true; Run(2.f); const bool bUp = G.Saddle.InSaddle(); G.Muster(Rigs, 4, .06f); G.Begin(4); G.Tick(1 / 60.f, true); Check(bUp && G.Finite() && bool(G.Sim->OnPlayerHit), "a new battle begun from the saddle leaves nothing of the old one behind", 1);
}
// A wound goes round the duel, and the saddle goes round both. He carries it onto the horse, gets no new one there, and can be hurt again on foot.
static void Wounded(const FBeastRig (&Rigs)[2])
{
	FGame G; G.bBody = false; G.Muster(Rigs, 3, 1.f); G.Begin(0); FFighter& F = *G.Fighter; F.Pos.X = -60; F.Pos.Z = Heroes[0].Side == Attacker ? -150.f : 40.f; G.Saddle.Horse.Place(F.Pos.X + 4, F.Pos.Z, 0); G.Dragons[0]->Pos = {-900, 200, -900}; G.Dragons[1]->Pos = {900, 200, -900};
	const auto Run = [&](float Seconds) { for (int I = 0; I < int(Seconds * 60); ++I) G.Tick(1 / 60.f, false); };
	const auto Hit = [&] { return G.Sim->OnPlayerHit(.1f, -std::sin(F.LookYaw), -std::cos(F.LookYaw)); };
	std::puts("-- wounds, the duel and the saddle"); Run(1.f); G.In.bGuard = true; Run(.1f); Hit(); Check(G.Injury->Wounds == 0 && G.Duel->Riposte > 0.f, "a parry still opens a riposte and leaves no wound", G.Injury->Wounds);
	G.In.bGuard = false; Run(1.f); Hit(); Run(.1f); Check(G.Injury->Wounds == 1 && G.Injury->Wound == EWound::Leg, "an open hit wounds", G.Injury->Wounds);
	G.Mount.bWhistle = true; Run(2.5f); G.Mount.bMount = true; Run(2.f); const bool bUp = G.Saddle.InSaddle(); int Landed = 0; const float Was = F.Health; Run(6.f); for (int I = 0; I < 6; ++I) { G.Saddle.Horse.Health = 1.f; Hit(); Run(.5f); } Landed = F.Health < Was;
	Check(bUp && Landed && G.Injury->Wounds == 1 && G.Injury->Wound == EWound::None, "in the saddle it passes, and blows there leave no new one", G.Injury->Wounds);
	Run(8.f); G.Mount.bMount = true; Run(2.5f); F.Health = 100.f; Hit(); Run(.1f); Check(!G.Saddle.Mounted() && G.Injury->Wounds == 2, "back on foot he can be hurt again", G.Injury->Wounds);
	G.bBind = true; Run(2.5f); G.bBind = false; Check(G.Injury->Bound == 1 && G.Injury->Wound == EWound::None, "and he binds it", G.Injury->Bound);
	G.Muster(Rigs, 4, .06f); Check(!G.Sim->OnPlayerHit, "a new battle leaves nothing of it behind", 0);
}
// The press at Stone Bridge with all of it running, and what each part costs.
static void Press(const FBeastRig (&Rigs)[2], EWeather Kind)
{
	FGame G; G.Kind = Kind; G.Muster(Rigs, 948); G.Begin(0); EnterMelee(*G.Sim, G.Fighter.get(), *G.Dragons[0], *G.Dragons[1], 0); FFighter& F = *G.Fighter; for (int I = 0; I < 400; ++I) G.Ruins.Add(Makes()[size_t(I) % Makes().size()].Name, Ground(F.Pos.X + float(I % 20 - 10) * 11.f, F.Pos.Z + float(I / 20 - 10) * 11.f), float(I * 37 % 360));
	const int Kills = G.Sim->PlayerKills; bool bFinite = true; int Blows = 0;
	for (int I = 0; I < 30 * 30; ++I)
	{
		const int Foe = G.Sim->NearestFoe(F.Pos.X, F.Pos.Z, F.Hero.Side, 45.f); G.In = {}; if (Foe >= 0) { const float A = G.Sim->X[size_t(Foe)] - F.Pos.X, C = G.Sim->Z[size_t(Foe)] - F.Pos.Z; G.In.LookYaw = std::clamp(std::remainder(std::atan2(A, C) - F.LookYaw, 6.2831853f), -.2f, .2f); G.In.Forward = std::hypot(A, C) > 1.6f; }
		if (I % 24 == 0) G.Press.Press = EStroke(1 + I / 24 % 4); G.Press.bHeld = I / 24 % 3 == 0; G.In.bGuard = I % 24 > 18;
		for (int S = 0; S < 2; ++S) { FDragon& D = *G.Dragons[S]; D.Fuel = 1; const FVec To = F.Pos + FVec{S ? 40.f : -40.f, 0, 40} - D.Pos; D.Aim = To * (1.f / std::max(1.f, To.Length())); G.Ask[S].WantYaw = std::atan2(To.X, To.Z); G.Ask[S].WantPitch = std::clamp((HeightAt(D.Pos.X, D.Pos.Z) + 55.f - D.Pos.Y) * .03f, -.5f, .5f); G.Ask[S].bFire = To.Length() < 130.f; }
		G.Tick(1 / 30.f); Blows += G.Duel->bBegan; bFinite = bFinite && G.Finite();
	}
	int Changed = 0; for (const FThing& T : G.Ruins.Things) Changed += T.Look != EWreck::Whole; const double N = G.Frames; std::puts(Kind == EWeather::Storm ? "-- the press at Stone Bridge, 30 s, in a storm" : "-- the press at Stone Bridge, 30 s"); Check(bFinite, "every number is finite", bFinite); Check(Blows > 10 && G.Sim->PlayerKills > Kills, "the player strikes and kills. Kills", G.Sim->PlayerKills - Kills); Check(Changed > 0, "scenery burns or breaks. Things", Changed);
	std::printf("milliseconds a frame: player %.3f, dragons %.3f, effects %.3f, damage %.3f, weather %.3f\n", G.Fight / N, G.Body / N, G.Fire / N, G.Damage / N, G.Sky / N);
}
// The same duel in the siege, which is what the game starts in.
static void InSiege()
{
	Town::SelectSiege(true); FBattle B(948); FDragon A(0), R(1); FSiege S(B, 0, &A, &R); std::puts("-- the siege"); { FFighter F(B, SiegeHero(0)); FDuel D(B, F, 3); FInjury J(B, F); bool bFinite = true; int Began = 0;
	for (int I = 0; I < 30 * 40; ++I)
	{
		const float Dt = 1 / 30.f; B.Step(Dt); B.Events.clear(); FHeroInput In; In.Forward = I < 300; FDuelInput Ask; if (I % 30 == 0) Ask.Press = EStroke(1 + I / 30 % 4);
		In = D.Before(Dt, In, Ask, !S.Mounted && !S.Engine && !S.Climbing(B.Player)); In = J.Before(Dt, In, false, !S.Mounted && !S.Engine && !S.Climbing(B.Player), &D.HeavyRecovery); F.Update(Dt, In, R); D.After(Dt, R); J.After(Dt); Began += D.bBegan; bFinite = bFinite && std::isfinite(F.Pos.X + F.Pos.Y + F.Pos.Z + F.Attack);
	}
	Check(bFinite && Began > 5, "the player strikes there too. Blows", Began); } Check(!B.OnPlayerHit, "and leaves nothing behind", 0); Town::SelectSiege(false);
}
int main(int Count, char** Words)
{
	const std::string Folder = Count > 1 ? Words[1] : "Content/StrandData/"; FBeastRig Rigs[2];
	if (!Read(Folder + "dragon_pale", Rigs[0]) || !Read(Folder + "dragon_rust", Rigs[1])) { std::printf("cannot read the dragons in %s\n", Folder.c_str()); return 1; }
	for (float Hz : {30.f, 60.f, 120.f}) Pass(Rigs, Hz); Pass(Rigs, 60.f, EWeather::Storm); Landing(Rigs); Riding(Rigs); Wounded(Rigs); Press(Rigs, EWeather::Dry); Press(Rigs, EWeather::Storm); InSiege();
	std::puts(Bad ? "FAILED" : "all good"); return Bad ? 1 : 0;
}
