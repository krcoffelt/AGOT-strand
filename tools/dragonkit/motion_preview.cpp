// Films a dragon's movement without Unreal: the game's own rules, body and model, drawn by a small rasteriser. It shows how the dragon moves, not how it looks.
// From the repository root (the frames go to stdout as raw 24-bit RGB; the shot's name, size and rate go to stderr):
//   g++ -std=c++17 -O2 -Iunreal/Strand/Source/Strand/Core tools/dragonkit/motion_preview.cpp unreal/Strand/Source/Strand/Core/*.cpp -o /tmp/motion
//   /tmp/motion unreal/Strand/Content/StrandData walk 0 | ffmpeg -f rawvideo -pix_fmt rgb24 -s 960x540 -r 30 -i - -pix_fmt yuv420p walk.mp4
// Shots: cruise turn climb walk stand land fire. The last number picks the dragon: 0 the pale one, 1 the rust one; a frame rate can follow it.
#include "StrandClaws.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
using namespace Strand;

#ifndef FINE
#define FINE 2      // samples a pixel each way
#endif
static constexpr int Wide = 960, High = 540, Fine = FINE, W2 = Wide * Fine, H2 = High * Fine;
static std::vector<char> ReadAll(const std::string& Name) { std::ifstream F(Name, std::ios::binary); if (!F) { std::fprintf(stderr, "cannot read %s\n", Name.c_str()); std::exit(1); } return {std::istreambuf_iterator<char>(F), {}}; }

struct FVert { float P[3], N[3], UV[2], Joint[4], Weight[4], Shade; };
static_assert(sizeof(FVert) == 68);
struct FSkin { std::vector<FVert> Verts; std::vector<uint32_t> Index; std::array<float, 3> Tint; std::vector<FVec> At, Normal; };
static FSkin LoadSkin(const std::string& Name, std::array<float, 3> Tint)
{
	const std::vector<char> Raw = ReadAll(Name); uint32_t N[2]; std::memcpy(N, &Raw[4], 8); FSkin S; S.Tint = Tint; S.Verts.resize(N[0]); S.Index.resize(N[1]);
	std::memcpy(S.Verts.data(), &Raw[12], N[0] * sizeof(FVert)); std::memcpy(S.Index.data(), &Raw[12 + N[0] * sizeof(FVert)], N[1] * 4); S.At.resize(N[0]); S.Normal.resize(N[0]); return S;
}
static void LoadRig(const std::string& Base, FBeastRig& Rig)
{
	const std::vector<char> Bones = ReadAll(Base + ".sbone"), Raw = ReadAll(Base + ".sanim"); int Head[3]; std::memcpy(Head, &Raw[4], 12); std::vector<FBeastClip> Clips;
	for (int I = 0; I < Head[1]; ++I) { const char* P = &Raw[16 + 28 * size_t(I)]; FBeastClip C; for (int K = 0; K < 16 && P[K]; ++K) C.Name += P[K]; std::memcpy(&C.First, P + 16, 4); std::memcpy(&C.Last, P + 20, 4); std::memcpy(&C.Seconds, P + 24, 4); Clips.push_back(C); }
	std::vector<float> Rows(size_t(Head[0]) * size_t(Head[2]) * 12); std::memcpy(Rows.data(), &Raw[16 + 28 * size_t(Head[1])], Rows.size() * 4);
	if (!Rig.Load(std::string(Bones.begin(), Bones.end()), Clips, Rows.data(), Head[2], Head[0])) { std::fprintf(stderr, "the skeleton does not fit\n"); std::exit(1); }
}

struct FCanvas
{
	std::vector<float> Depth = std::vector<float>(size_t(W2) * H2); std::vector<uint8_t> Pixel = std::vector<uint8_t>(size_t(W2) * H2 * 3), Small = std::vector<uint8_t>(size_t(Wide) * High * 3);
	FVec Eye, X, Y, Z; float Lens = 1.6f;
	void Look(const FVec& From, const FVec& To) { Eye = From; Z = (To - From).Unit(); X = FVec{Z.Z, 0, -Z.X}.Unit(); Y = {Z.Y * X.Z - Z.Z * X.Y, Z.Z * X.X - Z.X * X.Z, Z.X * X.Y - Z.Y * X.X}; }
	void Clear() { std::fill(Depth.begin(), Depth.end(), 0.f); for (int R = 0; R < H2; ++R) { const float T = float(R) / H2; for (int C = 0; C < W2; ++C) { uint8_t* P = &Pixel[(size_t(R) * W2 + C) * 3]; P[0] = uint8_t(150 + 50 * T); P[1] = uint8_t(168 + 38 * T); P[2] = uint8_t(188 + 22 * T); } } }
	bool See(const FVec& P, float* S) const { const FVec V = P - Eye; const float D = V.Dot(Z); if (D < 0.5f) return false; S[0] = W2 * 0.5f + V.Dot(X) / D * Lens * H2 * 0.5f; S[1] = H2 * 0.5f - V.Dot(Y) / D * Lens * H2 * 0.5f; S[2] = 1.f / D; return true; }
	void Fill(const FVec& A, const FVec& B, const FVec& C, const std::array<float, 3>& Tint, float La, float Lb, float Lc, float Haze, float Bias = 1.f)
	{
		float P[3][3]; if (!See(A, P[0]) || !See(B, P[1]) || !See(C, P[2])) return; const float Area = (P[1][0] - P[0][0]) * (P[2][1] - P[0][1]) - (P[2][0] - P[0][0]) * (P[1][1] - P[0][1]); if (std::fabs(Area) < 1e-4f) return;
		const int X0 = std::max(0, int(std::min({P[0][0], P[1][0], P[2][0]}))), X1 = std::min(W2 - 1, int(std::max({P[0][0], P[1][0], P[2][0]})) + 1), Y0 = std::max(0, int(std::min({P[0][1], P[1][1], P[2][1]}))), Y1 = std::min(H2 - 1, int(std::max({P[0][1], P[1][1], P[2][1]})) + 1);
		for (int V = Y0; V <= Y1; ++V) for (int U = X0; U <= X1; ++U)
		{
			const float Px = U + 0.5f, Py = V + 0.5f, Wb = ((Px - P[0][0]) * (P[2][1] - P[0][1]) - (P[2][0] - P[0][0]) * (Py - P[0][1])) / Area, Wc = ((P[1][0] - P[0][0]) * (Py - P[0][1]) - (Px - P[0][0]) * (P[1][1] - P[0][1])) / Area, Wa = 1.f - Wb - Wc; if (Wa < 0 || Wb < 0 || Wc < 0) continue;
			const float D = (Wa * P[0][2] + Wb * P[1][2] + Wc * P[2][2]) * Bias; const size_t I = size_t(V) * W2 + U; if (D <= Depth[I]) continue; Depth[I] = D; const float L = Wa * La + Wb * Lb + Wc * Lc, H = 1.f - std::exp(-Haze / D); const float Sky[3] = {188, 196, 204};
			for (int K = 0; K < 3; ++K) Pixel[I * 3 + K] = uint8_t(std::clamp(Tint[K] * L * (1.f - H) + Sky[K] * H, 0.f, 255.f));
		}
	}
	void Out() { for (int R = 0; R < High; ++R) for (int C = 0; C < Wide; ++C) for (int K = 0; K < 3; ++K) { int Sum = 0; for (int A = 0; A < Fine; ++A) for (int B = 0; B < Fine; ++B) Sum += Pixel[(size_t(R * Fine + A) * W2 + C * Fine + B) * 3 + K]; Small[(size_t(R) * Wide + C) * 3 + K] = uint8_t(Sum / (Fine * Fine)); } std::fwrite(Small.data(), 1, Small.size(), stdout); }
};

int main(int Count, char** Words)
{
	if (Count < 3) { std::fprintf(stderr, "motion_preview <folder of the dragons> <cruise|turn|climb|walk|stand|land|fire> [0|1] [frames a second, 30]\n"); return 1; }
	const std::string Folder = std::string(Words[1]) + "/", Shot = Words[2]; const int S = Count > 3 ? std::atoi(Words[3]) : 0; const int Rate = Count > 4 ? std::clamp(std::atoi(Words[4]), 1, 60) : 30; const std::string Name = S ? "dragon_rust" : "dragon_pale"; FBeastRig Rig; LoadRig(Folder + Name, Rig);
	const std::array<float, 3> Hide = S ? std::array<float, 3>{176, 98, 62} : std::array<float, 3>{214, 208, 196}, Web = S ? std::array<float, 3>{196, 120, 84} : std::array<float, 3>{190, 160, 150}; FSkin Skins[2] = {LoadSkin(Folder + Name + "_lod1_hide.smesh", Hide), LoadSkin(Folder + Name + "_lod1_wingskin.smesh", Web)};
	auto Battle = std::make_unique<FBattle>(7u, 0.25f); FDragon D(S); FClaws Claws; Claws.Bind(&D, &Rig, Rig.Long); const std::vector<FClaws*> All{&Claws}; const float Long = Rig.Long; const auto Land = [](float X, float Z) { return 0.5f * std::sin(X * 0.05f) + 0.6f * std::sin(Z * 0.04f + 1.f); }; const bool bFoot = Shot == "walk" || Shot == "stand" || Shot == "land" || Shot == "fire";
	FBeastWorld World; World.Ground = [&](float X, float Z) { return bFoot ? Land(X, Z) : -60.f; }; D.Pos = {0, bFoot ? World.Ground(0, 0) + 45.f : 160.f, 0}; D.Yaw = 0; D.Speed = 30;
	const float Seconds = Shot == "stand" ? 22.f : Shot == "land" ? 14.f : Shot == "cruise" ? 20.f : 14.f, Lead = Shot == "walk" || Shot == "stand" || Shot == "fire" ? 9.f : Shot == "land" ? 0.f : 3.f, Dt = 1.f / 60.f; FCanvas Canvas; FVec Mid = D.Pos; const FVec Sun = FVec{0.55f, 0.75f, 0.35f}.Unit();
	std::fprintf(stderr, "%s: %dx%d at %d a second for %.0f s\n", Shot.c_str(), Wide, High, Rate, Seconds);
	for (int F = 0; F < int((Seconds + Lead) * 60.f + 0.5f); ++F)
	{
		const float T = F * Dt - Lead; FClawInput In; In.bOwn = true; In.WantYaw = D.Yaw; In.Throttle = 0.5f;
		if (Shot == "turn") In.WantYaw = D.Yaw + (T < 0.5f ? 0.f : T < 5.5f ? 1.2f : T < 7.5f ? 0.f : T < 12.f ? -0.7f : 0.f); if (Shot == "climb") { In.WantPitch = T < 5.f ? 0.45f : T < 9.f ? -0.55f : 0.05f; In.Throttle = T < 5.f ? 1.f : 0.45f; }
		if (bFoot && !(Shot == "land")) In.bLand = F == 6; if (Shot == "land") In.bLand = F == 30 || F == 60 * 9; if (Shot == "walk") { In.Forward = T > 0.5f && T < 11.5f ? 1.f : 0.f; In.WantYaw = T < 3.f ? 0.f : T < 6.f ? 0.7f : 0.2f; In.bRun = T > 7.f && T < 10.5f; } if (Shot == "fire") { In.bFire = T > 1.f && T < 10.f; D.Fuel = 1.f; D.Aim = (Heading(D.Yaw, -0.12f)).Unit(); }
		D.Pos.X = std::clamp(D.Pos.X, -500.f, 500.f); Claws.Step(Dt, In, World, All, [&](const FClawInput& How) { D.Fly(*Battle, Dt, How.WantYaw, How.WantPitch, How.Throttle, How.bFire, false); }, [&](bool bFire) { D.Breathe(*Battle, Dt, bFire, false); });
#ifndef STEADY      // for filming a version from before the body followed the breaths
		if (Shot == "fire") { const float B = std::fmod(std::max(0.f, T - 1.f), 1.95f), U = B / 1.5f; Claws.Blast = !D.bBreathing || U > 1.f ? 0.f : std::min(1.f, B / 0.13f) * (U < 0.4f ? 1.f : 1.f - (U - 0.4f) / 0.6f) * (1.f + 0.2f * std::sin(B * 9.7f)); Claws.Draw = D.bBreathing ? std::clamp((B - 1.6f) / 0.35f, 0.f, 1.f) : 0.f; }      // about what StrandFlame does
#endif
		Claws.Show(Dt, World);
		const FVec To = D.Pos + (bFoot ? FVec{0, -Long * 0.02f, 0} : FVec{}); Mid = F < 3 ? To : Mid + (To - Mid) * (1.f - std::exp(-Dt * (bFoot ? 5.f : 14.f))); if (T < 0.f || F % (60 / Rate)) continue;
		// the picture
		const float Round = Shot == "cruise" ? 1.25f + 0.055f * T : Shot == "turn" ? 2.7f : Shot == "climb" ? 1.75f : Shot == "land" ? 0.95f : Shot == "stand" ? 0.75f : Shot == "fire" ? 1.1f : 0.95f, Up = bFoot ? 0.14f : Shot == "turn" ? 0.55f : 0.16f, Off = Long * (bFoot ? 0.8f : 1.2f);
		FVec From = Mid + FVec{std::sin(Round) * std::cos(Up), std::sin(Up), std::cos(Round) * std::cos(Up)} * Off; Canvas.Lens = 2.05f; Canvas.Look(From, Mid); Canvas.Clear();
		{ const float Cell = 8.f; const int N = 26; const int Bx = int(std::floor(Mid.X / Cell)), Bz = int(std::floor(Mid.Z / Cell)); for (int A = -N; A < N; ++A) for (int B = -N; B < N; ++B) { const float X = (Bx + A) * Cell, Z = (Bz + B) * Cell; const FVec P[4] = {{X, World.Ground(X, Z), Z}, {X + Cell, World.Ground(X + Cell, Z), Z}, {X + Cell, World.Ground(X + Cell, Z + Cell), Z + Cell}, {X, World.Ground(X, Z + Cell), Z + Cell}}; const float L = (Bx + A + Bz + B) & 1 ? 0.92f : 0.82f; const std::array<float, 3> Earth{146, 142, 112}; Canvas.Fill(P[0], P[1], P[2], Earth, L, L, L, 0.004f); Canvas.Fill(P[0], P[2], P[3], Earth, L, L, L, 0.004f); } }
		const std::vector<float>& M = Claws.Body.Rows(); for (FSkin& Skin : Skins)
		{
			for (size_t I = 0; I < Skin.Verts.size(); ++I) { const FVert& V = Skin.Verts[I]; FVec P, N; for (int K = 0; K < 4; ++K) if (V.Weight[K] > 0.f) { const float* R = &M[size_t(V.Joint[K] + 0.5f) * 12]; const auto Row = [&](const float* Q, const float* A, float One) { return Q[0] * A[0] + Q[1] * A[1] + Q[2] * A[2] + Q[3] * One; }; P = P + FVec{Row(R, V.P, 1), Row(R + 4, V.P, 1), Row(R + 8, V.P, 1)} * V.Weight[K]; N = N + FVec{Row(R, V.N, 0), Row(R + 4, V.N, 0), Row(R + 8, V.N, 0)} * V.Weight[K]; } Skin.At[I] = Claws.Body.ToWorld(P); Skin.Normal[I] = Claws.Body.Frame.Out(N).Unit(); }
			const bool bWeb = &Skin == &Skins[1]; auto Lit = [&](uint32_t I) { float A = Skin.Normal[I].Dot(Sun); if (bWeb) A = std::fabs(A) * 0.8f; return 0.34f + 0.12f * Skin.Normal[I].Y + 0.66f * std::max(0.f, A); };
			for (size_t I = 0; I + 2 < Skin.Index.size(); I += 3) { const uint32_t A = Skin.Index[I], B = Skin.Index[I + 1], C = Skin.Index[I + 2]; Canvas.Fill(Skin.At[A], Skin.At[B], Skin.At[C], Skin.Tint, Lit(A), Lit(B), Lit(C), 0.0008f); if (bFoot) { auto Down = [&](const FVec& P) { const float H = P.Y - World.Ground(P.X, P.Z); const FVec Q = P - Sun * (H / Sun.Y); return FVec{Q.X, World.Ground(Q.X, Q.Z) + 0.03f, Q.Z}; }; Canvas.Fill(Down(Skin.At[A]), Down(Skin.At[B]), Down(Skin.At[C]), {92, 90, 74}, 0.9f, 0.9f, 0.9f, 0.004f, 1.0015f); } }
		}
		Canvas.Out();
	}
	return 0;
}
