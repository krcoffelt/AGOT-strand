// Brings horses down without Unreal, on the real clips:
//   c++ -std=c++17 -O2 -I../Source/Strand/Core horse_fall_test.cpp ../Source/Strand/Core/*.cpp -o horse_fall_test && ./horse_fall_test ../Content/StrandData/
// To see them fall, build tools/horse/fall_film.cpp.
#include "StrandHorseFall.h"
#include "StrandSeat.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace Strand;
using C=FContact;
static int Failures=0;
#define CHECK(X) do { if (!(X)) { std::printf("FAILED line %d: %s\n",__LINE__,#X); ++Failures; } } while (0)

static FHorseRows Clips;
static std::vector<float> Poses;
static bool Load(const std::string& File)
{
	std::FILE* S=std::fopen(File.c_str(),"rb"); uint32_t Head[4];
	if (!S || std::fread(Head,4,4,S)!=4 || Head[1]!=FHorseFall::Bones) return false;
	for (uint32_t I=0; I<Head[2]; ++I)
	{
		char Name[16]; uint32_t R[2]; float T;
		if (std::fread(Name,1,16,S)!=16 || std::fread(R,4,2,S)!=2 || std::fread(&T,4,1,S)!=1) return false;
		Clips.First[I]=float(R[0]); Clips.Last[I]=float(R[1]);
	}
	Poses.resize(size_t(Head[1])*Head[3]*12);
	const bool bAll=std::fread(Poses.data(),4,Poses.size(),S)==Poses.size();
	std::fclose(S); Clips.Poses=Poses.data(); return bAll;
}

struct FCase { const char* Name; EHorseMove Move; float Speed, At; FVec Blow; };
struct FReport { float Down=-1, Settled=-1, Lowest=9, Gap=0, Jump=0, Fastest=0, Slide=0, Side=0, Head=0, Top=0, Back=0; FVec Place{}; float Mat[42*12]{}; float X=0,Z=0; };

// It stands or runs for half a second, is brought down, and is followed for eleven.
static FReport Drop(const FCase& Q,FVec At,float Yaw,float Seed,float Hz,float Far=10.f)
{
	FReport R; FHorseFalls Falls; Falls.Reset(1); FHorse H; H.Place(At.X,At.Z,Yaw); H.Move=Q.Move; H.At=Q.At; H.Speed=Q.Speed;
	float Mat[42*12]{}, Last[42*12]{}; const float Dt=1.f/Hz; FHorseAsk Go; if (Q.Speed>0) { Go.WayX=std::sin(Yaw); Go.WayZ=std::cos(Yaw); Go.bUrge=Q.Speed>8; }
	const FVec Blow{Q.Blow.X*std::cos(Yaw)+Q.Blow.Z*std::sin(Yaw),0,-Q.Blow.X*std::sin(Yaw)+Q.Blow.Z*std::cos(Yaw)};
	for (float T=0; T<(Q.Move==EHorseMove::Rear ? .9f : .4f); T+=Dt) { H.Step(Go,Dt,0); if (Q.Speed>0) H.Speed=Q.Speed; PoseHorse(Clips,H,{},Mat); Falls.Frame(0,H,Mat,Dt,Far,1.f,1.f,Seed,0); }
	H.Start(Q.Speed>4.5f ? EHorseMove::Fall : EHorseMove::Death);
	const FVec From{H.X,H.Y,H.Z}; FVec Before[42]; bool bFirst=true;
	auto World=[&](int J,FVec V) { const FVec P=C::Joint(Mat,J,V); return FVec{H.X+P.X*std::cos(H.Yaw)+P.Z*std::sin(H.Yaw),H.Y+P.Y,H.Z-P.X*std::sin(H.Yaw)+P.Z*std::cos(H.Yaw)}; };
	const auto& W=FHorseFall::Built();
	for (int I=0; I<42; ++I) Before[I]=World(I,I<30 ? FVec{0,1.4f,0} : FVec{0,1.f,-.6f});
	for (int N=0; N<int(11.f*Hz); ++N)
	{
		H.Step({},Dt,0); PoseHorse(Clips,H,{},Mat); CHECK(Falls.Frame(0,H,Mat,Dt,Far,1.f,1.f,Seed,0,Blow));
		const FHorseFall& F=Falls.At(0); const float T=(N+1)*Dt;
		for (int I=0; I<42*12; ++I) { if (!std::isfinite(Mat[I]) || std::fabs(Mat[I])>12.f) { CHECK(!"finite"); return R; } }
		// no part is thrown from one frame to the next, the first frame of all included
		for (int I=0; I<FHorseFall::Parts; ++I) { const int J=W.Made[I].Bone; const FVec P=World(J,W.Made[I].At); if (!bFirst) R.Fastest=std::max(R.Fastest,(P-Before[J]).Length()*Hz); else { const FVec D=P-F.Body[I].P; R.Jump=std::max(R.Jump,D.Length()); } Before[J]=P; }
		bFirst=false;
		if (Falls.Landed(0)>0.f) { CHECK(R.Down<0.f); R.Down=T; }
		if (F.Asleep && R.Settled<0.f) R.Settled=T;
		// what is drawn, against the ground
		if (T>1.f) for (int I=0; I<W.Touches; ++I) { const auto& K=W.Touch[I]; const FVec P=World(W.Made[K.Part].Bone,K.At); R.Lowest=std::min(R.Lowest,P.Y-K.Radius-HeightAt(P.X,P.Z)); }
		if (F.Body[FHorseFall::Barrel].Q.Turn({0,1,0}).Y<-.6f) R.Back+=Dt;      // all four legs in the air
		// joints of the bodies before they are drawn shut
		if (T>.6f) for (int I=0; I<FHorseFall::Parts-1; ++I) { const auto& J=W.Hinge[I]; R.Gap=std::max(R.Gap,(F.World(J.A,J.At)-F.World(J.B,J.At)).Length()); }
	}
	const FHorseFall& F=Falls.At(0);
	R.Side=F.Body[FHorseFall::Barrel].Q.Turn({1,0,0}).Y; R.Head=F.Body[FHorseFall::Head].P.Y-HeightAt(F.Body[FHorseFall::Head].P.X,F.Body[FHorseFall::Head].P.Z); R.Top=F.Body[FHorseFall::Barrel].P.Y-HeightAt(F.Body[FHorseFall::Barrel].P.X,F.Body[FHorseFall::Barrel].P.Z);
	R.Slide=std::hypot(H.X-From.X,H.Z-From.Z); R.X=H.X; R.Z=H.Z; std::copy_n(Mat,42*12,R.Mat); (void)Last; return R;
}

int main(int Count,char** Args)
{
	if (!Load(std::string(Count>1 ? Args[1] : "Content/StrandData/")+"horse.sanim")) { std::puts("cannot read horse.sanim"); return 1; }
	const FCase Cases[]={{"standing, from its right",EHorseMove::Idle,0,.2f,{1,0,0}},{"standing, from its left",EHorseMove::Idle,0,.6f,{-1,0,.2f}},{"standing, from before",EHorseMove::Idle,0,.4f,{0,0,-1}},{"walking, nothing known",EHorseMove::Walk,1.5f,.3f,{}},{"trotting",EHorseMove::Trot,3.8f,.6f,{.6f,0,-.6f}},{"cantering",EHorseMove::Canter,6.4f,.1f,{0,0,-1}},{"galloping",EHorseMove::Gallop,11.8f,.5f,{0,0,-1}},{"rearing",EHorseMove::Rear,0,0,{.3f,0,-1}}};
	const FVec Flat{-125.f,0,-100.f}; FVec Slope{}; float Steep=0;
	for (float X=-300; X<300; X+=7) for (float Z=-380; Z<500; Z+=9) { const float G=std::hypot(HeightAt(X+.5f,Z)-HeightAt(X-.5f,Z),HeightAt(X,Z+.5f)-HeightAt(X,Z-.5f)); if (G<.45f && G>Steep && HeightAt(X,Z)>5.f) { Steep=G; Slope={X,0,Z}; } }
	int Sides=0, All=0, Kinds=0, Rolled=0; float Upturned=0;
	for (const FCase& Q : Cases) for (int Place=0; Place<2; ++Place)
	{
		FReport W; W.Settled=0; W.Lowest=9; float Least=99, Most=0, Early=9, Late=0;
		for (int S=0; S<8; ++S)
		{
			const FReport R=Drop(Q,Place ? Slope : Flat,Place*1.3f,(S+.37f)/8.f,60.f); ++All;
			W.Settled=R.Settled<0 ? 99 : std::max(W.Settled,R.Settled); W.Lowest=std::min(W.Lowest,R.Lowest); W.Gap=std::max(W.Gap,R.Gap); W.Fastest=std::max(W.Fastest,R.Fastest); W.Jump=std::max(W.Jump,R.Jump); W.Head=std::max(W.Head,R.Head); W.Top=std::max(W.Top,R.Top);
			Least=std::min(Least,R.Slide); Most=std::max(Most,R.Slide); Early=std::min(Early,R.Down); Late=std::max(Late,R.Down); Kinds+=R.Side>0; Sides+=std::fabs(R.Side)>.6f; Rolled+=R.Back>.1f; Upturned=std::max(Upturned,R.Back);
			if (S==0 && Q.Blow.X==1.f && !Place) CHECK(R.Side<0.f);      // pushed to its left, it lies on its left
			if (S==0 && Q.Blow.X==-1.f && !Place) CHECK(R.Side>0.f);
		}
		std::printf("%-26s %s: down after %.2f to %.2f s, still by %.1f s, %4.1f to %4.1f m on; below ground %.3f, joints %.3f, first frame %.3f, fastest %.1f m/s, head %.2f m up, chest %.2f\n",Q.Name,Place ? "slope" : "flat ",Early,Late,W.Settled,Least,Most,std::min(0.f,W.Lowest),W.Gap,W.Jump,W.Fastest,W.Head,W.Top);
		CHECK(Early>.1f && Late<2.3f); CHECK(W.Settled<11.f); CHECK(W.Lowest>-.08f); CHECK(W.Gap<.05f); CHECK(W.Jump<.08f); CHECK(W.Fastest<Q.Speed+15.f); CHECK(W.Head<.6f); CHECK(W.Top<.62f); CHECK(Most<(Place ? 3.6f : 2.5f)+Q.Speed*(Place ? 1.4f : 1.2f));
	}
	std::printf("%d of %d lie on a side, %d of them on the right\n",Sides,All,Kinds); CHECK(Sides>=All*95/100); CHECK(Kinds>All/4 && Kinds<All*3/4);
	std::printf("%d roll over their back on the way, the longest is on it for %.2f s\n",Rolled,Upturned); CHECK(Rolled<All/4 && Upturned<.8f);

	{      // no two the same, and the same one always the same
		const FReport A=Drop(Cases[0],Flat,0,.21f,60.f), B=Drop(Cases[0],Flat,0,.63f,60.f), D=Drop(Cases[0],Flat,0,.21f,60.f); float Apart=0, Same=0;
		for (int J : {8,20,26,31,36}) { Apart=std::max(Apart,(C::Joint(A.Mat,J,{0,.3f,0})-C::Joint(B.Mat,J,{0,.3f,0})).Length()); Same=std::max(Same,(C::Joint(A.Mat,J,{0,.3f,0})-C::Joint(D.Mat,J,{0,.3f,0})).Length()); }
		std::printf("two horses lie up to %.2f m apart, the same one %.4f\n",Apart,Same); CHECK(Apart>.15f); CHECK(Same<1e-4f);
	}
	for (float Hz : {30.f,120.f,144.f}) for (int K : {0,6})
	{      // the frame rate and the distance change little
		const FReport A=Drop(Cases[K],Flat,0,.21f,60.f), B=Drop(Cases[K],Flat,0,.21f,Hz), D=Drop(Cases[K],Flat,0,.21f,Hz,70.f);
		std::printf("%3.0f Hz, %s: %.2f m from where it lies at 60, %.2f in the coarser steps used far off\n",Hz,Cases[K].Name,std::hypot(A.X-B.X,A.Z-B.Z),std::hypot(A.X-D.X,A.Z-D.Z));
		CHECK(std::hypot(A.X-B.X,A.Z-B.Z)<.4f+.35f*Cases[K].Speed); CHECK(D.Settled>0 && D.Lowest>-.08f && D.Gap<.07f);
	}
	{      // far off it keeps the clip; a horse that is replaced by a fresh one gets up in no time
		FHorseFalls F; F.Reset(1); FHorse H; float Mat[42*12]; H.Place(Flat.X,Flat.Z,0); PoseHorse(Clips,H,{},Mat); CHECK(!F.Frame(0,H,Mat,.016f,200.f,1,1,.3f,0)); H.Start(EHorseMove::Death); H.Step({},.016f,0); PoseHorse(Clips,H,{},Mat); CHECK(!F.Frame(0,H,Mat,.016f,200.f,1,1,.3f,0)); CHECK(!F.Frame(0,H,Mat,.016f,20.f,1,1,.3f,0));
		H.Place(Flat.X,Flat.Z,0); for (int I=0; I<3; ++I) { PoseHorse(Clips,H,{},Mat); CHECK(!F.Frame(0,H,Mat,.016f,20.f,1,1,.3f,0)); } H.Start(EHorseMove::Death); PoseHorse(Clips,H,{},Mat); CHECK(F.Frame(0,H,Mat,.016f,20.f,1,1,.3f,0)); CHECK(F.InMotion()==1); H.Place(Flat.X,Flat.Z,0); PoseHorse(Clips,H,{},Mat); CHECK(!F.Frame(0,H,Mat,.016f,20.f,1,1,.3f,0)); CHECK(F.InMotion()==0 && !F.Falling(0));
	}
	{      // a whole charge shot down together, knee to knee; then 120 dead
		constexpr int N=40; FHorseFalls F; F.Most=24; F.Reset(N); std::vector<FHorse> H(N); std::vector<float> Mat(N*42*12); double Watch=0, Fall=0, Rest=0, Worst=0; int Slow=0;
		for (int I=0; I<N; ++I) { H[I].Place(Flat.X+(I%5)*2.6f,Flat.Z+(I/5)*3.4f,.1f*(I%3)); H[I].Move=EHorseMove::Gallop; H[I].At=I*.13f-std::floor(I*.13f); H[I].Speed=11.f; }
		for (int Frame=0; Frame<13*60; ++Frame)
		{
			if (Frame==30) for (FHorse& Q : H) Q.Start(EHorseMove::Fall);
			for (int I=0; I<N; ++I) { H[I].Step({},1/60.f,0); if (Frame<30) H[I].Speed=11.f; PoseHorse(Clips,H[I],{},&Mat[I*42*12]); }
			const auto T=std::chrono::steady_clock::now(); for (int I=0; I<N; ++I) F.Frame(I,H[I],&Mat[I*42*12],1/60.f,20.f,1,1,(I+.5f)/N,0,{0,0,-1}); const double Ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-T).count();
			if (Frame<30) Watch+=Ms/30; else if (Frame<150) { Fall+=Ms/120; Worst=std::max(Worst,Ms); ++Slow; } else if (Frame>=12*60) Rest+=Ms/60;
		}
		float High=0; for (int I=0; I<N; ++I) if (F.Falling(I)) for (const auto& B : F.At(I).Body) High=std::max(High,B.P.Y-HeightAt(B.P.X,B.P.Z));
		std::printf("40 horses: watching %.3f ms a frame, 24 falling at once %.2f ms (worst %.2f), lying still %.3f ms; highest part %.2f m\n",Watch,Fall,Worst,Rest,High); CHECK(F.InMotion()==0); CHECK(High<1.6f);
	}
	std::puts(Failures ? "FAILED" : "Horses fall, land and lie still."); return Failures!=0;
}
