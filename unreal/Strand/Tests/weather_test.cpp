// The shared wind and rain on their own. From unreal/Strand:
//   g++ -std=c++17 -O2 -ISource/Strand/Core Tests/weather_test.cpp Source/Strand/Core/*.cpp -o /tmp/weather && /tmp/weather
//   /tmp/weather map 1.57   prints the wind through the town for a wind towards that heading
#include "StrandFx.h"
#include "StrandWeather.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <memory>
using namespace Strand;

static int Bad = 0;
static void Check(bool bGood, const char* What, double Value) { std::printf("%s  %-86s %.4f\n", bGood ? "ok  " : "FAIL", What, Value); Bad += !bGood; }
static double Ms(std::chrono::steady_clock::time_point From) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - From).count(); }
static float Flat(const FVec& V) { return std::hypot(V.X, V.Z); }
struct FTakesAir { FVec Air; float Rain = 0; }; struct FTakesBreeze { FVec Breeze; float Rain = 0; }; struct FTakesNone { int A = 3; };

int main(int Argc, char** Argv)
{
	FWeather W; auto T0 = std::chrono::steady_clock::now(); HeightAt(0, 0); T0 = std::chrono::steady_clock::now(); W.Survey(); const double Load = Ms(T0);
	if (Argc > 2 && !std::strcmp(Argv[1], "map"))
	{
		for (float Z = 792; Z > 600; Z -= 5) { for (float X = -168; X < 168; X += 3) { FWeather& Q = W; const FVec P{X, HeightAt(X, Z) + 1.6f, Z}; const float V = Flat(Q.At(P)) / Q.Now.Speed; float K; std::putchar(Town::Blocks(X, HeightAt(X, Z) + 50, Z, 0, -47.5f, 0, 15u, K) ? '#' : " .:-=+*%@"[std::min(8, int(V * 6))]); } std::putchar('\n'); }
		return 0;
	}

	std::puts("-- the sky");
	{
		FWeather A, B; A.Reset(77); B.Reset(77); for (float T = 0; T < 900; T += 1 / 144.f) A.Step(T); for (float T = 0; T < 900; T += 1 / 20.f) B.Step(T); A.Step(900); B.Step(900);
		Check(std::fabs(A.Now.Soak - B.Now.Soak) < 1e-5 && std::fabs(A.Now.Travel - B.Now.Travel) < .01 && A.Now.Toward == B.Now.Toward, "the same seed gives the same weather at 20 and 144 frames a second", A.Now.Travel - B.Now.Travel);
		int Rains = 0, Early = 0; float Strongest = 0, Jump = 0, Least = 9, Shift = 9; double Far = 0;
		for (uint32_t Seed = 1; Seed <= 400; ++Seed)
		{
			FWeather Q; Q.Reset(Seed); float Was = Q.Now.Speed, WasRain = 0; FVec From = Q.Steady(); bool bRain = false;
			Far = std::max(Far, double((From - MadeFor).Length()));
			for (float T = 0; T < 1320; T += .25f)
			{
				Q.Step(T); bRain |= Q.Raining(); Early += T < 200 && Q.Raining(); Strongest = std::max(Strongest, Q.Now.Speed); Least = std::min(Least, Q.Now.Speed);
				Jump = std::max({Jump, std::fabs(Q.Now.Speed - Was) * 4, std::fabs(Q.Now.Rain - WasRain) * 40}); Was = Q.Now.Speed; WasRain = Q.Now.Rain;
			}
			Rains += bRain; Shift = std::min(Shift, std::fabs(Q.Now.Toward - std::atan2(MadeFor.X, MadeFor.Z)));
		}
		Check(Far < 1e-3, "every story battle opens in the breeze that the effects were made for", Far);
		Check(Rains > 140 && Rains < 260, "rain is possible, not certain: battles out of 400 that see it", Rains); Check(Early == 0, "and never in the first 200 seconds", Early);
		Check(Strongest < 14 && Least >= .8f, "the wind stays between a light air and a strong breeze: most, m/s", Strongest); Check(Jump < .7f, "it changes gradually: most in a second, m/s", Jump); Check(Shift > .25f, "and has turned by the end, radians at least", Shift);
		FWeather Dry, Wet; Dry.Reset(5, EWeather::Dry); Wet.Reset(5, EWeather::Wet); for (float T = 0; T < 600; T += .05f) { Dry.Step(T); Wet.Step(T); }
		Check(Dry.Now.Rain == 0 && Dry.Now.Soak == 0 && (Dry.Steady() - MadeFor).Length() < 1e-3, "the dry start stays dry and as it was made", Dry.Now.Soak); Check(Wet.Now.Rain > .3f && Wet.Now.Soak > .8f, "the wet start stays wet", Wet.Now.Soak);
	}
	std::puts("-- the town");
	{
		// a wind along +z meets the river wall from outside
		FWeather Q; Q.Survey(); Q.Reset(1, EWeather::Dry); const auto Speed = [&](float X, float Z, float Up) { return Flat(Q.At({X, HeightAt(X, Z) + Up, Z})) / (Q.Now.Speed * (1 + Q.Now.Gust * 1.6f * Q.Gust(X, Z))); };
		float Street = 0, Above = 0, Most = 0; int N = 0, Still = 0, Fast = 0;
		for (float Z = 640; Z < 780; Z += 1.7f) for (float X = -150; X < 150; X += 1.7f)
		{
			const float G = HeightAt(X, Z); float K; if (Town::Blocks(X, G + 50, Z, 0, -48.5f, 0, 15u, K)) continue; const float S = Speed(X, Z, 1.6f); ++N; Street += S; Still += S < .35f; Fast += S > .85f; Most = std::max(Most, S); Above += Speed(X, Z, 30);
		}
		Street /= N; Above /= N; Check(Street > .25f && Street < .7f && Above > 1.f, "streets are quieter than the roofs: mean share of the open wind", Street);
		Check(Still > N / 12 && Fast > N / 100, "with still corners and streets that channel it: share of places that are still", double(Still) / N); Check(Most < 1.7f, "nowhere absurd: most, as a share of the open wind", Most);
		Check(std::fabs(Speed(-600, 100, 1.6f) - .866f) < .02f, "out on the field nothing is in its way", Speed(-600, 100, 1.6f));
		float Edge = 0; for (float V = -180; V < 180; V += .1f) { const float Y = HeightAt(V, 700) + 1.6f; const FVec A{V, Y, 700}, B{V + .1f, Y, 700}; Edge = std::max(Edge, (Q.At(A) - Q.At(B)).Length()); } Check(Edge < .6f, "no seams: most change over 10 cm, m/s", Edge);
	}
	std::puts("-- a dragon's wings");
	{
		FWeather Q; Q.Reset(1, EWeather::Dry); FDragon D(0); const float X = 60, Z = -90, G = HeightAt(X, Z); D.Pos = {X, G + 8, Z}; D.Vel = {}; D.FlapAmount = 1; const FVec Near{X + 14, G + 1, Z}, Away{X + 160, G + 1, Z}; const FVec Before = Q.At(Away); float Peak = 0, Back = 0; float T = 0; Q.Step(0);
		for (int F = 0; F < 60; ++F) { T += 1 / 60.f; Q.Step(T); D.Flap = F < 10 ? 6.f : .1f; Q.Beat(D, 0, 1 / 60.f); Peak = std::max(Peak, Q.At(Near).X - Before.X); } for (; T < 6; T += 1 / 60.f) Q.Step(T); Back = Flat(Q.At(Near)) - 2.55f;
		Check(Peak > 5, "a downstroke 8 m up throws air outward at 14 m: m/s", Peak); Check(std::fabs(Back) < 1.2f, "and the breeze is back after a few seconds: what is left, m/s", Back);
		FWeather R; R.Reset(1, EWeather::Dry); D.Pos.Y = G + 60; for (int F = 0; F < 60; ++F) { R.Step(F / 60.f); D.Flap = F < 10 ? 6.f : .1f; R.Beat(D, 0, 1 / 60.f); } FWeather Still; Still.Reset(1, EWeather::Dry); Still.Step(59 / 60.f); Check((R.At(Near) - Still.At(Near)).Length() < 1e-4, "from 60 m up nothing reaches the ground", (R.At(Near) - Still.At(Near)).Length());
	}
	std::puts("-- arrows");
	{
		float Side[3]; int I = 0; for (float Rate : {30.f, 60.f, 144.f})
		{
			FBattle B(7, .01f); for (float& X : B.X) X = 1100; FWeather Q; Q.Reset(3, EWeather::Storm); const float G = HeightAt(-600, 0) + 300; B.Shoot(-600, G, 0, 0, 0, 40, 0, 0, true); float T = 0; for (; T < 3.3f; T += 1 / Rate) { Q.Step(0); Q.Carry(B, 1 / Rate); B.Step(1 / Rate); } Side[I++] = B.Arrows.X[0] + 600;
			if (Rate == 144.f) Check(std::fabs(Side[2] - Q.Drift(T).X) < .05f && Side[2] > 1 && Side[2] < 3.5f, "a storm puts a 3.3 s shot this far to the side, m, as Drift says", Side[2]);
		}
		Check(std::fabs(Side[0] - Side[2]) < .2f, "and much the same at 30 frames a second: difference, m", Side[0] - Side[2]);
	}
	std::puts("-- smoke, dust and splashes");
	{
		FBattle B(7, .06f); FDragon D0(0), D1(1); const FDragon* Both[2] = {&D0, &D1}; const FVec Eye{-420, HeightAt(-420, -260) + 20, -260}, Look = FVec{.8f, -.1f, .55f}.Unit();
		const auto Run = [&](EWeather Kind, bool bUse, bool bLow, double& Cost, double& Dust, int& Drops)
		{
			auto Fx = std::make_unique<FFx>(); FWeather Q; Q.Reset(9, Kind); FVec Sum; float N = 0; Cost = 0; Dust = Drops = 0; FVec At = Eye; if (bLow) At = {-420, HeightAt(-420, -260) + 1.7f, -260};
			for (int F = 0; F < 1200; ++F)
			{
				B.Step(F ? 1 / 60.f : 0); Q.Step(F / 60.f); Fx->Step(B, Both, At, Look, 1 / 60.f); const auto T1 = std::chrono::steady_clock::now(); if (bUse) Q.Blow(*Fx, B, At, 1 / 60.f); Cost += Ms(T1);
				for (auto& Sheet : Fx->New) { for (const FCard& C : Sheet) { if (&Sheet == &Fx->New[0] && C.Look == ELook::Smoke) { Sum = Sum + C.Vel; ++N; } if (&Sheet != &Fx->New[4] && C.Look == ELook::Dust) Dust += C.Strength; Drops += &Sheet == &Fx->New[3] && C.Look == ELook::Water && C.Size0 == .03f; } Sheet.clear(); } B.Events.clear();
			}
			Cost /= 1200; return Sum * (1 / std::max(1.f, N));
		};
		double Cost, Dust, Dust0; int Drops; const FVec Plain = Run(EWeather::Dry, false, true, Cost, Dust0, Drops), Dry = Run(EWeather::Dry, true, true, Cost, Dust, Drops); Check((Plain - Dry).Length() < 1.6f, "in the breeze it was made for smoke drifts much as before: difference, m/s", (Plain - Dry).Length()); Check(Dust > Dust0 / 2, "and there is dust", Dust);
		const FVec Storm = Run(EWeather::Storm, true, false, Cost, Dust, Drops); Check(Storm.X > 7, "a storm carries it off, m/s", Storm.X); Check(Drops == 0, "no splashes are made for an eye 20 m up", Drops);
		Run(EWeather::Wet, true, true, Cost, Dust, Drops); Check(Dust < .4 * Dust0, "wet ground gives far less dust: share of what dry ground gives", Dust / Dust0); Check(Drops > 1500 && Drops < 5000, "rain strikes the ground round a man: splashes in 20 s", Drops); Check(Cost < .1, "cost a frame, ms", Cost);
		// the present place of a card that was born a while ago does not move
		auto Fx = std::make_unique<FFx>(); Fx->Now = 100; FWeather Q; Q.Reset(1, EWeather::Storm); FCard C; C.Look = ELook::Smoke; C.Birth = 98; C.Life = 26; C.At = {-600, HeightAt(-600, 0) + 10, 0}; C.Vel = {2, 3, -1}; const FVec Was = C.Where(100); Fx->New[0].push_back(C); Q.Blow(*Fx, B, Eye, 0); Check((Fx->New[0][0].Where(100) - Was).Length() < .01f, "smoke that was already there does not jump, m", (Fx->New[0][0].Where(100) - Was).Length());
	}
	std::puts("-- links and cost");
	{
		FWeather Q; Q.Reset(1, EWeather::Storm); FTakesAir A; FTakesBreeze R; FTakesNone N; Q.Tell(A); Q.Tell(R); Q.Tell(N); Check(A.Air.X == Q.Steady().X && A.Rain > .7f && R.Breeze.Z == Q.Steady().Z && R.Rain > .7f && N.A == 3, "fire and scenery are told, if they have a place for it", A.Rain);
		Check(Q.Grip() < .75f && Q.Grip() > .6f, "a boot on soaked ground holds less", Q.Grip());
		std::printf("      the survey of the town took %.0f ms, once\n", Load); W.Reset(4, EWeather::Storm); T0 = std::chrono::steady_clock::now(); float Sum = 0; for (int I = 0; I < 200000; ++I) Sum += W.At({float(I % 300) - 150, 13, 640 + float(I % 137)}).X; std::printf("      the wind at one place costs %.0f ns (%.0f)\n", Ms(T0) * 5, Sum * 0);
		FBattle B(7, .01f); for (auto& On : B.Arrows.On) On = 1; T0 = std::chrono::steady_clock::now(); for (int I = 0; I < 1000; ++I) W.Carry(B, 0.f); std::printf("      3000 arrows cost %.4f ms a frame\n", Ms(T0) / 1000);
	}
	std::printf("%d failed\n", Bad); return Bad != 0;
}
