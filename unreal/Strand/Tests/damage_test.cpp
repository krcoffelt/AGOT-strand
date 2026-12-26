// From unreal/Strand: g++ -std=c++20 -O2 -ISource/Strand/Core Tests/damage_test.cpp Source/Strand/Core/*.cpp -o /tmp/damage && /tmp/damage
#include "StrandDamage.h"
#include "StrandFx.h"
#include <chrono>
#include <cstdio>
#include <string>
using namespace Strand;
static int Bad = 0;
static void Check(bool b, const std::string& What, double V) { std::printf("%s  %-74s %.3f\n", b ? "ok  " : "FAIL", What.c_str(), V); Bad += !b; }
static constexpr float Dt = 1 / 60.f;
static FVec Ground(float X, float Z) { return {X, HeightAt(X, Z), Z}; }

// seconds until a thing by itself catches in this heat, or -1 within a minute
static float Catches(const char* Name, float Flux)
{
	FDamage D; const FVec P = Ground(100, -200); D.Add(Name, P, 30); for (int I = 0; I < 3600; ++I) { D.Heat(P, 4, Flux, Dt); D.Step(Dt); if (D.Things[0].Flame > 0) return float(I) * Dt; } return -1;
}
int main()
{
	{	// heat
		Check(Catches("wagon", 8) < 0, "a wagon never catches in 8 kW/m2, a fire some way off", Catches("wagon", 8));
		const float Weak = Catches("wagon", 20), Mid = Catches("wagon", 50), Jet = Catches("wagon", 180);
		Check(Weak > 0 && Weak > Mid && Mid > Jet, "it catches in 20 kW/m2, and sooner in 50 and 180. Seconds in 20", Weak); Check(Jet < 5, "seconds in the core of dragonfire", Jet);
		Check(Catches("tent_a", 180) < Catches("barn", 180) && Catches("barn", 180) < Jet, "canvas before thatch, thatch before timber. Canvas, seconds", Catches("tent_a", 180));
		FDamage D; const FVec P = Ground(100, -200); D.Add("wagon", P, 0); for (int I = 0; I < 60; ++I) { D.Heat(P + FVec{40, 0, 0}, 5, 250, Dt); D.Step(Dt); } Check(D.Things[0].Warm < 16, "fire 40 m away does not warm it, degrees", D.Things[0].Warm);
		D.Reset(); for (int I = 0; I < 180; ++I) { D.Heat(P, 4, 60, Dt); D.Step(Dt); } const float Hot = D.Things[0].Warm; for (int I = 0; I < 60 * 300; ++I) D.Step(Dt); Check(Hot > 100 && D.Things[0].Warm < 20 && D.Things[0].Fuel >= 1, "a short touch only warms it, and it cools again", Hot);
		float Warm[2]; for (int K = 0; K < 2; ++K) { FDamage E; E.Add("home0a", P, 0); const float H = K ? 1 / 24.f : 1 / 144.f; for (int I = 0; I < int(3 / H + .5f); ++I) { E.Heat(P, 4, 60, H); E.Step(H); } Warm[K] = E.Things[0].Warm; } Check(std::fabs(Warm[0] - Warm[1]) < .06f * Warm[0], "the same at 24 and 144 frames a second, degrees apart", Warm[0] - Warm[1]);
	}
	{	// every kind of thing, burnt, struck, and both
		for (const FMake& M : Makes())
		{
			FDamage D; const FVec P = Ground(60, -240); D.Add(M.Name, P, 70); D.Kindle(0); float Fell = -1, Out = -1; bool bRises = true; float Was = 1; for (int I = 0; I < 60 * 400; ++I) { D.Step(Dt); const FThing& T = D.Things[0]; bRises &= T.Fuel <= Was; Was = T.Fuel; if (Fell < 0 && T.Look == EWreck::Burnt) Fell = float(I) * Dt; if (Out < 0 && T.Flame <= 0) Out = float(I) * Dt; }
			const bool bFire = Fell > 3 && Out > Fell && bRises && D.Burning() == 0 && D.Things[0].Look == (D.StuffOf(D.Things[0]).Ends > 0 ? EWreck::Razed : EWreck::Burnt) && D.Things[0].Give >= 1 && D.Things[0].Char >= 1;
			D.Reset(); D.Strike(P, {1, 0, 0}, 5000, 6); const bool bBlow = D.Things[0].Look == EWreck::Wrecked; D.Kindle(0); for (int I = 0; I < 60 * 300; ++I) D.Step(Dt); const bool bBoth = D.Things[0].Look == EWreck::Razed;
			D.Reset(); D.Kindle(0); for (int I = 0; I < 60 * 300; ++I) D.Step(Dt); D.Strike(P, {1, 0, 0}, 5000, 6);
			Check(bFire && bBlow && bBoth && D.Things[0].Look == EWreck::Razed, std::string(M.Name) + ": burns, breaks, and both in either order. Falls in after", Fell);
		}
	}
	{	// blows
		FDamage D; const FVec P = Ground(60, -240); D.Add("home2a", P, 0); for (int I = 0; I < 400; ++I) D.Strike(P, {1, 0, 0}, 20, 4); Check(D.Things[0].Hurt == 0 && D.Bits.empty(), "a house shrugs off small knocks, however many", D.Things[0].Hurt);
		D.Strike(P, {1, 0, 0}, 500, 6); Check(D.Things[0].Look == EWreck::Whole && D.Things[0].Hurt > .3f, "one heavy landing damages it", D.Things[0].Hurt); D.Strike(P, {1, 0, 0}, 500, 6); Check(D.Things[0].Look == EWreck::Wrecked, "a second brings it down", D.Things[0].Hurt);
		D.Reset(); D.Things[0].Fuel = .1f; D.Strike(P, {1, 0, 0}, 500, 6); Check(D.Things[0].Look != EWreck::Whole, "a house that is nearly burnt out falls to the first", D.Things[0].Hurt);
		Check(D.Add("castle_gate", P, 0) == -1, "stone that has no ruin is left alone", -1);
	}
	{	// what burns gives way where it stands: nothing is thrown up or out, by itself or when it is struck
		for (const bool bStruck : {false, true}) for (const char* Name : {"home3a", "barn", "wagon", "tent_a"})
		{
			FDamage D; const FVec P = Ground(60, -240); D.Add(Name, P, 20); D.Kindle(0); const FMake& M = Makes()[size_t(D.Things[0].Make)]; float Rises = 0, Out = 0, Jump = 0, Sank = 0; int Falls = 0; bool bHit = false;
			for (int I = 0; I < 60 * 300; ++I)
			{
				FThing& T = D.Things[0]; if (bStruck && !bHit && T.Fuel < .7f) { bHit = true; D.Strike(P, {1, 0, 0}, 5000, 6); }
				const float Give = T.Give, Down = Give < 1 ? D.Sinking(0).Down : 0; D.Step(Dt); if (T.Give < 1) { Jump = std::max(Jump, D.Sinking(0).Down - Down); Sank = std::max(Sank, D.Sinking(0).Down); } Falls += Give < 1 && T.Give >= 1;
				for (const FBit& B : D.Bits) { Out = std::max(Out, D.Away(T, {B.At.X, P.Y, B.At.Z})); if (B.Age < .5f) Rises = std::max(Rises, B.Vel.Y); }
			}
			Check(Falls >= 1 && Sank > .9f * M.High && Jump < .15f && D.Things[0].Give >= 1, std::string(Name) + (bStruck ? ", struck while it burns" : ", burning") + ": sinks bit by bit. Most in one frame, metres", Jump);
			Check(Rises < 2.5f && Out < 2.5f, "   and its pieces drop beside it. Farthest outside its walls, metres", Out);
		}
	}
	{	// fire goes from one thing to the next, mostly down the wind
		const auto Row = [](float Gap, float WindX) { FDamage D; for (int I = 0; I < 12; ++I) D.Add("tent_b", Ground(-60 + Gap * I, -240), 0); D.Kindle(6); for (int I = 0; I < 60 * 240; ++I) D.Step(Dt, {WindX, 0, 0}); std::array<int, 2> N{}; for (int I = 0; I < 12; ++I) if (D.Things[size_t(I)].Look != EWreck::Whole) ++N[I > 6]; return N; };
		const auto Close = Row(5.5f, 3), Wide = Row(16, 3); Check(Close[1] == 5, "close tents: the fire runs down the wind to the last", Close[1]); Check(Wide[0] + Wide[1] == 1, "tents 16 m apart: it stays where it began", Wide[0] + Wide[1]);
	}
	{	// the weather
		const auto Burn = [](float Rain, FVec Breeze, bool bGiven) { FDamage D; D.Rain = Rain; D.Breeze = Breeze; for (int I = 0; I < 12; ++I) D.Add("tent_b", Ground(-60 + 5.5f * I, -240), 0); D.Kindle(6); std::array<float, 4> R{0, 0, -1, -1}; for (int I = 0; I < 60 * 400; ++I) { if (bGiven) D.Step(Dt, {2.3f, 0, -1.1f}); else D.Step(Dt); const FThing& T = D.Things[6]; if (R[2] < 0 && T.Flame > .5f) R[2] = float(I) * Dt; if (R[3] < 0 && T.Ember > 0) R[3] = float(I) * Dt; if (R[3] >= 0 && T.Ember > 0) R[1] = float(I) * Dt - R[3]; } for (const FThing& T : D.Things) R[0] += T.Fuel < 1; return R; };
		const FVec Usual{2.3f, 0, -1.1f}; const auto Dry = Burn(0, Usual, false), Given = Burn(0, Usual, true), Wet = Burn(1, Usual, false), West = Burn(0, {-6, 0, 0}, false), East = Burn(0, {6, 0, 0}, false);
		Check(Dry == Given, "left alone, the weather is the wind it always had", Dry[0]); Check(Wet[0] < Dry[0], "close tents: fewer burn in heavy rain", Wet[0]); Check(Wet[2] > 1.8f * Dry[2], "a young fire grows slower in it, seconds", Wet[2]); Check(std::fabs(Wet[1] - .5f * Dry[1]) < 2, "and its embers last half as long, seconds", Wet[1]); Check(West != East, "Breeze turns the way it spreads", East[0] - West[0]);
		float Caught[2]; for (int K = 0; K < 2; ++K) { FDamage D; const FVec P = Ground(100, -200); D.Rain = float(K); D.Add("wagon", P, 30); Caught[K] = -1; for (int I = 0; I < 3600 && Caught[K] < 0; ++I) { D.Heat(P, 4, 180, Dt); D.Step(Dt); if (D.Things[0].Flame > 0) Caught[K] = float(I) * Dt; } } Check(Caught[0] > 0 && Caught[0] == Caught[1], "dragonfire sets a wagon alight as fast in the rain, seconds", Caught[1]);
	}
	{	// loose pieces: none sinks, none gains, all come to rest, on the flat and on a slope
		float Steep = 0; FVec Slope = Ground(0, 0); for (float X = -300; X < 300; X += 7) for (float Z = -300; Z < 500; Z += 7) { const float G = std::hypot(HeightAt(X + 1, Z) - HeightAt(X - 1, Z), HeightAt(X, Z + 1) - HeightAt(X, Z - 1)) / 2; if (G > Steep && G < .35f) { Steep = G; Slope = Ground(X, Z); } }
		for (const FVec& P : {Ground(60, -240), Slope})
		{
			FDamage D; D.Add("home3b", P, 20); D.Strike(P, {1, 0, .3f}, 2200, 6); const size_t N = D.Bits.size(); float Sunk = 0, Gain = 0, Far = 0; std::vector<float> Was(N, 1e9f);
			for (int I = 0; I < 60 * 14; ++I)
			{
				D.Step(Dt); for (size_t K = 0; K < N; ++K)
				{
					const FBit& B = D.Bits[K]; for (int C = 0; C < 8; ++C) { const FVec Q = B.At + B.Out({C & 1 ? B.Half.X : -B.Half.X, C & 2 ? B.Half.Y : -B.Half.Y, C & 4 ? B.Half.Z : -B.Half.Z}); Sunk = std::max(Sunk, HeightAt(Q.X, Q.Z) - Q.Y); }
					const float E = 9.81f * B.At.Y + .5f * B.Vel.Dot(B.Vel); Gain = std::max(Gain, E - Was[K]); Was[K] = std::min(Was[K], E); Far = std::max(Far, std::hypot(B.At.X - P.X, B.At.Z - P.Z));
				}
			}
			size_t Rest = 0; float Lies = 0; for (const FBit& B : D.Bits) { Rest += B.bRest; for (int C = 0; C < 8; ++C) { const FVec Q = B.At + B.Out({C & 1 ? B.Half.X : -B.Half.X, C & 2 ? B.Half.Y : -B.Half.Y, C & 4 ? B.Half.Z : -B.Half.Z}); Lies = std::max(Lies, HeightAt(Q.X, Q.Z) - Q.Y); } } const std::string On = P.X == Slope.X ? "slope: " : "flat: ";
			Check(N >= 25, On + "pieces thrown", double(N)); Check(Rest == N, On + "all come to rest within 14 s", double(Rest)); Check(Sunk < .2f, On + "deepest corner under the ground at the moment it strikes, metres", Sunk); Check(Lies < .06f, On + "and at rest", Lies); Check(Gain < 12, On + "most energy gained by the middle of any piece, J/kg", Gain); Check(Far < 45, On + "farthest, metres", Far);
		}
		std::printf("steepest ground tried: %.2f\n", Steep);
	}
	{	// with the town's own fires
		FFx Fx; FDamage D; std::vector<FHouse> Hs; for (int I = 0; I < 60; ++I) { const FVec P{float(I % 10) * 16.f - 80.f, 11, 648.f + float(I / 10) * 16.f}; Hs.push_back({P, 4.6f, 3.1f, 0, 5.4f, 9.1f}); D.Add("home0a", P, 0); }
		Fx.Town.Build(Hs); FBattle B(3); FDragon Dr[2]{FDragon(0), FDragon(1)}; const FDragon* P[2] = {&Dr[0], &Dr[1]}; Fx.Town.Reach({0, 11, 640}, 12); int Whole = 0, Burnt = 0; bool bSame = true;
		for (int I = 0; I < 30 * 330; ++I) { Fx.Step(B, P, {0, 20, 600}, {0, 0, 1}, 1 / 30.f); for (auto& N : Fx.New) N.clear(); Fx.Marks.clear(); D.Join(Fx.Town); D.Step(1 / 30.f); D.Show(Fx, {0, 20, 600}, 1 / 30.f); }
		for (size_t I = 0; I < Hs.size(); ++I) { const bool bLit = Fx.Town.Fire[I] > 0; bSame &= bLit == (D.Things[I].Fuel < 1); Whole += D.Things[I].Look == EWreck::Whole; Burnt += D.Things[I].Look == EWreck::Razed; }
		Check(bSame && Burnt == 12 && Whole == 48, "exactly the houses that FTownFire lit burn down", Burnt); Check(D.Burning() == 0, "and they burn out", D.Burning());
		Fx.Reset(); D.Reset(); Check(D.Changed.size() >= 12, "a new battle: the ruins are to be drawn whole again", double(D.Changed.size())); D.Join(Fx.Town); bool bBack = true; for (const FHouse& H : Fx.Town.Houses) bBack &= H.Ridge == 9.1f; for (const FThing& T : D.Things) bBack &= T.Look == EWreck::Whole && T.Fuel == 1; Check(bBack, "with their roofs", bBack);
	}
	{	// the worst that a battle could ask of it
		FDamage D; FFx Fx; const auto& All = Makes(); int K = 0; for (int X = -30; X < 30; ++X) for (int Z = 0; Z < 50; ++Z) { const FVec P = Ground(X * 9.f, -300 + Z * 9.f); D.Add(All[size_t(K) % All.size()].Name, P, float(K * 37 % 360)); ++K; }
		double Sum = 0, Worst = 0; int Most = 0; std::array<size_t, size_t(ESheet::Count)> Cards{}; size_t Bits = 0; const int N = 60 * 60;
		for (int I = 0; I < N; ++I)
		{
			const float A = I * .01f; const auto T0 = std::chrono::steady_clock::now(); Fx.Now += Dt; for (int Q = 0; Q < 24; ++Q) D.Heat(Ground(std::cos(A + Q * .02f) * 120, -80 + std::sin(A * 1.3f + Q * .02f) * 150), 4, 150, Dt); if (I % 120 == 0) D.Strike(Ground(std::cos(A) * 90, -80), {1, 0, 0}, 1500, 8); D.Step(Dt); D.Show(Fx, Ground(0, -80), Dt);
			const double Ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count(); Sum += Ms; Worst = std::max(Worst, Ms); Most = std::max(Most, D.Burning()); Bits = std::max(Bits, D.Bits.size()); for (size_t S = 0; S < Fx.New.size(); ++S) { Cards[S] += Fx.New[S].size(); Fx.New[S].clear(); }
		}
		std::printf("3000 things, at most %d alight: %.3f ms a frame on average, %.3f at worst. Cards a second: smoke %.0f, fire %.0f, sparks %.0f\n", Most, Sum / N, Worst, Cards[1] / 60., Cards[2] / 60., Cards[4] / 60.);
		Check(Bits <= size_t(FDamage::MostBits), "never more loose pieces than there is room for", double(Bits)); Check(Cards[2] / 60. < 200, "flames asked for each second, however much burns", Cards[2] / 60.);
	}
	std::printf("%s\n", Bad ? "FAILED" : "all passed"); return Bad;
}
