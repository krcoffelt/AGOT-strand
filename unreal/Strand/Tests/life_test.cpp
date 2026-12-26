// Checks that the dragons do not move like machines, without Unreal: that wingbeats, legs, steps and glances differ, that nothing jerks, that the wings
// keep to the room the flight rules allow them, and that the body follows the fire's breaths. From the repository root:
//   g++ -std=c++17 -O2 -Iunreal/Strand/Source/Strand/Core unreal/Strand/Tests/life_test.cpp unreal/Strand/Source/Strand/Core/*.cpp -o /tmp/life && /tmp/life [folder with the .sbone and .sanim files]
#include "StrandClaws.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
using namespace Strand;

static int Failed = 0;
static void Check(bool bGood, const char* What) { if (!bGood) { ++Failed; std::printf("  WRONG: %s\n", What); } }
static bool Read(const std::string& Base, FBeastRig& Rig)
{
	std::ifstream Bones(Base + ".sbone"), Poses(Base + ".sanim", std::ios::binary); if (!Bones || !Poses) return false; const std::string Text((std::istreambuf_iterator<char>(Bones)), {});
	const std::vector<char> Raw((std::istreambuf_iterator<char>(Poses)), {}); int Head[3]; std::memcpy(Head, &Raw[4], 12); std::vector<FBeastClip> Clips;
	for (int I = 0; I < Head[1]; ++I) { const char* P = &Raw[16 + 28 * size_t(I)]; FBeastClip C; for (int K = 0; K < 16 && P[K]; ++K) C.Name += P[K]; std::memcpy(&C.First, P + 16, 4); std::memcpy(&C.Last, P + 20, 4); std::memcpy(&C.Seconds, P + 24, 4); Clips.push_back(C); }
	std::vector<float> Rows(size_t(Head[0]) * size_t(Head[2]) * 12); std::memcpy(Rows.data(), &Raw[16 + 28 * size_t(Head[1])], Rows.size() * 4); return Rig.Load(Text, Clips, Rows.data(), Head[2], Head[0]);
}
struct FSpread { double Sum = 0, Square = 0; int N = 0; float Low = 1e9f, High = -1e9f; void Add(float V) { Sum += V; Square += double(V) * V; ++N; Low = std::min(Low, V); High = std::max(High, V); } float Mean() const { return N ? float(Sum / N) : 0.f; } float Dev() const { return N ? float(std::sqrt(std::max(0., Square / N - Sum / N * Sum / N))) : 0.f; } };

struct FScene
{
	std::unique_ptr<FBattle> Battle = std::make_unique<FBattle>(7u, 0.25f); FDragon D; FClaws C; std::vector<FClaws*> All{&C}; FBeastWorld World; const FBeastRig& Rig; float Dt, Sharp = 0, Fast = 0, Under = -1e9f; std::vector<FVec> Was, Before; int Frame = 0;
	FScene(const FBeastRig& InRig, int Side, float Hz, float Ground, float High) : D(Side), Rig(InRig), Dt(1.f / Hz) { C.Bind(&D, &Rig, Rig.Long); World.Ground = [Ground](float, float) { return Ground; }; D.Pos = {0, Ground + High, -430}; D.Yaw = 0; }
	FVec Seen(int Joint) const { return C.Body.Frame.In(C.Body.Joint(Joint) - D.Pos); }      // from the dragon's own middle
	void Step(FClawInput In)
	{
		In.bOwn = true; C.Step(Dt, In, World, All, [&](const FClawInput& How) { D.Fly(*Battle, Dt, How.WantYaw, How.WantPitch, How.Throttle, How.bFire, false); }, [&](bool bFire) { D.Breathe(*Battle, Dt, bFire, false); }); C.Show(Dt, World);
		std::vector<FVec> Now(Rig.Joints.size()); float Low = 0; for (size_t I = 0; I < Now.size(); ++I) { Now[I] = Seen(int(I)); if (Rig.Part[I] == 2) Low = std::min(Low, Now[I].Y); }
		// the room FDragon::Fly keeps under the wings
		if (C.Flies()) Under = std::max(Under, -Low - (D.Side ? 14.7f : 12.5f) * std::clamp((D.FlapAmount - 0.28f) * 2.5f, 0.72f, 1.f));
		if (++Frame > int(2.f / Dt)) for (size_t I = 0; I < Now.size(); ++I) { Fast = std::max(Fast, (Now[I] - Was[I]).Length() / Dt); Sharp = std::max(Sharp, (Now[I] - Was[I] * 2.f + Before[I]).Length() / (Dt * Dt)); } Before = Was; Was = Now;
	}
};

static void Air(const FBeastRig& Rig, int Side, float Hz)
{
	FScene T(Rig, Side, Hz, -60.f, 220.f); FSpread Beat, Deep, Gaze, Foot[2], Apart; float Last = -1, High = 0, Soared = 0, Row = T.C.Body.Life.Row; int Frames = int(28 * Hz), Rests = 0; bool bWas = false; const int A = Rig.Legs[2].Foot, B = Rig.Legs[3].Foot;
	for (int F = 0; F < Frames; ++F)
	{
		T.Step({}); const FBeastLife& L = T.C.Body.Life; const float Now = F * T.Dt; High = std::max(High, L.Depth); if (L.Row < Row && !L.bSoaring) { if (Last >= 0.f && !bWas) Beat.Add(Now - Last); Last = Now; Deep.Add(High); High = 0; bWas = false; } if (L.bSoaring && !bWas) ++Rests; bWas |= L.bSoaring; Soared += L.bSoaring ? T.Dt : 0.f; Row = L.Row;
		Gaze.Add(L.Yaw); const FVec P = T.Seen(A), Q = T.Seen(B); Foot[0].Add(P.Z); Foot[1].Add(Q.Z); Apart.Add(P.Z - Q.Z);
	}
	std::printf("  %3.0f Hz, flying: a beat takes %.2f to %.2f s, soared %d times for %.0f of 28 s, feet move %.1f and %.1f m, up to %.1f m apart, looks %.0f degrees to each side, sharpest %.0f m/s2\n", Hz, Beat.Low, Beat.High, Rests, Soared, Foot[0].High - Foot[0].Low, Foot[1].High - Foot[1].Low, std::max(Apart.High, -Apart.Low), 57.3f * std::max(Gaze.High, -Gaze.Low), T.Sharp);
	Check(Beat.N >= 5 && Beat.Dev() > 0.03f * Beat.Mean(), "every wingbeat is as long as the last"); Check(Deep.Dev() > 0.02f, "every wingbeat is as deep as the last"); Check(Rests >= 2 && Soared > 4.f && Soared < 21.f, "it does not both beat and soar");
	Check(Foot[0].High - Foot[0].Low > 0.6f && Foot[1].High - Foot[1].Low > 0.6f, "the legs hang still"); Check(Apart.High - Apart.Low > 0.4f, "both legs do the same"); Check(Gaze.High > 0.2f || Gaze.Low < -0.2f, "it never looks aside"); Check(T.Under < 0.f, "a wing comes lower than the flight rules allow for"); Check(T.Sharp < 1200.f, "something jerks");
}
static void Climb(const FBeastRig& Rig, int Side)
{
	FScene T(Rig, Side, 60.f, -60.f, 160.f); FClawInput In; In.WantPitch = 0.5f; In.Throttle = 1.f; float Soared = 0; for (int F = 0; F < 60 * 7; ++F) { T.Step(In); if (F > 120 && T.C.Body.Life.bSoaring) Soared += T.Dt; } Check(Soared == 0.f, "it soars when it should climb");
	FScene U(Rig, Side, 60.f, -60.f, 200.f); float Turned = 0; for (int F = 0; F < 60 * 12; ++F) { FClawInput Now; Now.WantYaw = U.D.Yaw + (F / 200 % 2 ? -1.2f : 1.2f); U.Step(Now); Turned = std::max(Turned, std::fabs(U.D.Roll)); }
	std::printf("  turning hard, rolled to %.1f: sharpest %.0f m/s2, fastest %.0f m/s\n", Turned, U.Sharp, U.Fast); Check(U.Under < 0.f, "in a turn a wing comes lower than the flight rules allow for"); Check(U.Sharp < 6000.f && U.Fast < 180.f, "something jerks in a turn");
}
static void Ground(const FBeastRig& Rig, int Side)
{
	FScene T(Rig, Side, 60.f, 0.f, 40.f); FSpread Step, Long; FVec Print[4]; float Lifted = -1; bool bDown = true, bAny[4] = {}; int Habits = 0, Moved = 0; EHabit Was = EHabit::None; FSpread Head, Lean; bool bStuck = true;
	for (int F = 0; F < 60 * 50; ++F)
	{
		const float S = F * T.Dt; FClawInput In; In.bLand = F == 6; In.WantYaw = 0; In.Forward = S > 10 && S < 24 ? 1.f : 0.f; T.Step(In); if (F == 60 * 9) T.Sharp = T.Fast = 0; const FBeastBody& B = T.C.Body;
		if (S > 12 && S < 23) { const bool bNow = B.Planted(2); if (bDown && !bNow) { if (Lifted >= 0) Step.Add(S - Lifted); Lifted = S; } bDown = bNow; for (const FFootfall& P : B.Footfalls) { if (bAny[P.Leg]) Long.Add((P.At - Print[P.Leg]).Length()); Print[P.Leg] = P.At; bAny[P.Leg] = true; } }
		if (S > 27) { Habits += B.Life.Habit != EHabit::None && Was == EHabit::None; Was = B.Life.Habit; Moved += int(B.Footfalls.size()); Head.Add(T.Seen(Rig.Head).Y); Lean.Add(T.Seen(Rig.Chest).X); }
		if (S > 9) for (size_t L = 0; L < Rig.Legs.size(); ++L) if (B.Planted(int(L))) { const FVec P = B.Joint(Rig.Legs[L].Foot), Q = B.Sole(int(L)); bStuck = bStuck && std::hypot(P.X - Q.X, P.Z - Q.Z) < Rig.Long * 0.09f; }
	}
	std::printf("  on foot: steps %.1f to %.1f m long and %.2f to %.2f s apart. Standing 23 s: %d habits, %d feet moved, head %.1f m up and down, chest %.1f m side to side. Sharpest %.0f m/s2\n", Long.Low, Long.High, Step.Low, Step.High, Habits, Moved, Head.High - Head.Low, Lean.High - Lean.Low, T.Sharp);
	Check(Long.N > 8 && Long.Dev() > 0.015f * Long.Mean(), "every step is alike"); Check(Habits >= 2, "it stands like a statue"); Check(Moved >= 1 && Moved < 30, "it never moves a foot, or never stops"); Check(Head.High - Head.Low > 0.8f, "the head keeps still"); Check(Lean.High - Lean.Low > 0.2f, "it never shifts its weight"); Check(bStuck, "a foot left its print"); Check(T.Sharp < 5000.f, "something jerks on the ground");
}
static void Fire(const FBeastRig& Rig, int Side)
{
	FScene T(Rig, Side, 60.f, 0.f, 40.f); float Back = 1e9f, Out = -1e9f, Shut = 1e9f, Wide = -1e9f;
	for (int F = 0; F < 60 * 16; ++F)
	{
		const float S = F * T.Dt, B = std::fmod(S, 2.f); FClawInput In; In.bLand = F == 6; In.bFire = S > 10; T.D.Fuel = 1.f; T.D.Aim = {0, 0, 1}; T.C.Blast = S > 10 && B < 1.5f ? 1.f - B / 1.5f : 0.f; T.C.Draw = S > 10 && B > 1.6f ? (B - 1.6f) / 0.4f : 0.f; T.Step(In); if (S < 12) continue;
		const float Reach = T.Seen(Rig.Head).Z, Open = std::acos(std::clamp(T.C.Body.Up(Rig.Jaw, {0, 0, 1}).Dot(T.C.Body.Up(Rig.Head, {0, 0, 1})), -1.f, 1.f)); if (B > 1.9f) { Back = std::min(Back, Reach); Shut = std::min(Shut, Open); } if (B > 0.2f && B < 0.5f) { Out = std::max(Out, Reach); Wide = std::max(Wide, Open); }
	}
	std::printf("  breathing fire: the head comes %.1f m forward from one breath's gathering to its blast, the jaw opens %.0f degrees wider\n", Out - Back, 57.3f * (Wide - Shut)); Check(Out - Back > 0.5f, "the neck does not follow the fire"); Check(Wide - Shut > 0.2f, "the jaw does not follow the fire");
}
static void Alike(const FBeastRig& Rig)
{
	FScene A(Rig, 0, 60.f, -60.f, 220.f), B(Rig, 0, 60.f, -60.f, 220.f); FBeastBody C; C.Reset(&Rig, Rig.Long, 77); bool bSame = true; float Apart = 0; FBeastWish W; W.Vel = {0, 0, 30}; for (int F = 0; F < 600; ++F) { A.Step({}); B.Step({}); bSame = bSame && A.C.Body.Rows() == B.C.Body.Rows(); W.Pos.Z += 0.5f; C.Step(1 / 60.f, W); Apart = std::max(Apart, std::fabs(C.Life.Row - A.C.Body.Life.Row)); }
	Check(bSame, "the same dragon does not move the same way twice"); Check(Apart > 0.15f, "two dragons beat their wings in step");
	const FBeastManner Kept = BeastManner; BeastManner = {0, 0, 0, 0, 0, 0, 0, 0}; FScene Q(Rig, 0, 60.f, -60.f, 220.f); bool bSoared = false; float Look = 0; for (int F = 0; F < 900; ++F) { Q.Step({}); bSoared |= Q.C.Body.Life.bSoaring; Look = std::max(Look, std::fabs(Q.C.Body.Life.Yaw)); } BeastManner = Kept; Check(!bSoared && Look < 0.001f, "FBeastManner does not turn it off");
}
int main(int Count, char** Words)
{
	const std::string Folder = std::string(Count > 1 ? Words[1] : "unreal/Strand/Content/StrandData") + "/";
	for (int S = 0; S < 2; ++S)
	{
		FBeastRig Rig; if (!Read(Folder + (S ? "dragon_rust" : "dragon_pale"), Rig)) { std::printf("cannot read the dragons in %s\n", Folder.c_str()); return 1; }
		std::printf("%s\n", DragonNames[size_t(S)]); for (const float Hz : {30.f, 60.f, 120.f}) Air(Rig, S, Hz); Climb(Rig, S); Ground(Rig, S); Fire(Rig, S); if (!S) Alike(Rig);
	}
	std::printf(Failed ? "%d checks failed\n" : "all good\n", Failed); return Failed ? 1 : 0;
}
