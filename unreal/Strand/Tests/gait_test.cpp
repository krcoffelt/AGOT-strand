// How soldiers stand and walk once FGait has given them a body.
// Compile with every StrandXxx.cpp of Source/Strand/Core, that folder on the include path, C++17 -O2.
// Arguments: path to StrandData/ and, optionally, a file for the poses and the kind of soldier to put in it. tools/battle/gait_film.py draws them.
#include "StrandCarriage.h"
#include "StrandFootwork.h"
#include "StrandGait.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace Strand;
using F=FContact;
#define CHECK(C) do { if (!(C)) { std::printf("FAILED %d: %s\n",__LINE__,#C); std::exit(1); } } while (0)

struct FClip { char Name[16]; unsigned A,B; float Duration; };
struct FBank
{
	unsigned Bones=0;
	EArm Arm=Blade;
	std::vector<FClip> Clips;
	std::vector<float> Values;
	explicit FBank(const std::string& File)
	{
		std::ifstream S(File,std::ios::binary);
		unsigned H[4]{};
		S.read(reinterpret_cast<char*>(H),16);
		CHECK(S && H[1]<=19);
		Bones=H[1]; Clips.resize(H[2]); Values.resize(size_t(H[3])*Bones*12);
		S.read(reinterpret_cast<char*>(Clips.data()),std::streamsize(Clips.size()*sizeof(FClip)));
		S.read(reinterpret_cast<char*>(Values.data()),std::streamsize(Values.size()*4));
		CHECK(S);
		Arm=File.find("archer")!=std::string::npos ? Bow : File.find("spear")!=std::string::npos ? Spear : Blade;
	}
	const FClip& Clip(const char* Name) const
	{
		for (const auto& C:Clips) if (!std::strncmp(Name,C.Name,16)) return C;
		std::printf("no clip %s\n",Name); std::exit(1);
	}
	void Pose(const FClip& C,float T,float* Out) const
	{
		const float R=C.A+(C.B-C.A)*std::clamp(T,0.f,1.f);
		const unsigned Row=unsigned(R), Next=std::min(Row+1,C.B);
		for (unsigned I=0; I<Bones*12; ++I) Out[I]=Values[Row*Bones*12+I]*(1.f-R+Row)+Values[Next*Bones*12+I]*(R-Row);
	}
};

// Turn a blended matrix back into a rotation about the same joint.
static const FVec Rest[17]={{0,1,0},{0,1.12f,0},{0,1.28f,0},{0,1.5f,0},{0,1.59f,.01f},{.195f,1.445f,-.005f},{.35929313f,1.2184327f,-.02f},
	{.49083725f,1.0131373f,.015f},{.1f,.95f,0},{.115f,.52f,.015f},{.12f,.095f,-.02f},{-.195f,1.445f,-.005f},{-.35929313f,1.2184327f,-.02f},
	{-.49083725f,1.0131373f,.015f},{-.1f,.95f,0},{-.115f,.52f,.015f},{-.12f,.095f,-.02f}};
static const int Parent[17]={-1,0,1,2,3,2,5,6,0,8,9,2,11,12,0,14,15};
static void Rigid(float* M)
{
	for (int J=0; J<17; ++J)
	{
		float* R=M+12*J;
		// Hang it from its parent again, as FStrandMotion does.
		const FVec At=J ? F::Joint(M,Parent[J],Rest[J]) : F::Joint(M,J,Rest[J]);
		const FVec X=FVec{R[0],R[4],R[8]}.Unit();
		FVec Y{R[1],R[5],R[9]};
		Y=(Y-X*X.Dot(Y)).Unit();
		const FVec Z=F::Cross(X,Y);
		R[0]=X.X; R[4]=X.Y; R[8]=X.Z; R[1]=Y.X; R[5]=Y.Y; R[9]=Y.Z; R[2]=Z.X; R[6]=Z.Y; R[10]=Z.Z;
		const FVec D=At-F::Joint(M,J,Rest[J]);
		R[3]+=D.X; R[7]+=D.Y; R[11]+=D.Z;
	}
}

// One man under orders: how fast and which way. The rules move him as the battle does.
struct FWalker
{
	FBattle& B;
	const FBank& Bank;
	int I;
	bool Alive, Near;
	FGait Gait;
	FCarriage Carriage;
	FFootwork Feet;
	float M[19*12]{};
	FWalker(FBattle& InB,const FBank& InBank,int InI,bool bAlive,bool bNear):B(InB),Bank(InBank),I(InI),Alive(bAlive),Near(bNear)
	{
		// A man of his own number, with the weapon of these clips.
		B.Arm[I]=InBank.Arm;
	}
	void Place(float X,float Z,float Yaw)
	{
		B.X[I]=X; B.Z[I]=Z; B.Y[I]=HeightAt(X,Z); B.Yaw[I]=Yaw; B.VX[I]=B.VZ[I]=0.f; B.Amp[I]=0.f; B.Act[I]=EAct::Ready; B.Ready[I]=0.f; B.Target[I]=-1;
		B.Breath[I]=1.f; B.Health[I]=1.f;
	}
	void Move(float Speed,float Turn,float Dt)
	{
		B.Yaw[I]+=Turn*Dt;
		const float K=1.f-std::exp(-7.f*Dt);
		B.VX[I]+=(std::sin(B.Yaw[I])*Speed-B.VX[I])*K; B.VZ[I]+=(std::cos(B.Yaw[I])*Speed-B.VZ[I])*K;
		B.X[I]+=B.VX[I]*Dt; B.Z[I]+=B.VZ[I]*Dt; B.Y[I]=HeightAt(B.X[I],B.Z[I]);
		const float V=std::hypot(B.VX[I],B.VZ[I]);
		AdvanceGait(B.Phase[I],B.Amp[I],V>.05f ? V*Dt : 0.f,Dt,1.f-std::exp(-12.f*Dt),0.f,B.Legs[I]);
	}
	void Clip(float Time)
	{
		// AStrandBattle's Legs, for a man with nobody to fight.
		const float T=B.Phase[I]*.159154943f, Amp=B.Amp[I];
		float A[19*12], C[19*12], Mix=0.f;
		const FClip &Ease=Bank.Clip("Rest1"), &Easy=Bank.Clip(HabitClip(Time,Ease.Duration)), &Stroll=Bank.Clip("Stroll");
		if (Amp>.6f) { Bank.Pose(Stroll,T,A); Bank.Pose(Bank.Clip("Charge"),T,C); Mix=(std::min(.95f,Amp)-.6f)/.35f; }
		else { Bank.Pose(Easy,Through,A); Bank.Pose(Stroll,T,C); if (Amp>.02f) Mix=std::min(1.f,Amp/.35f); }
		for (unsigned K=0; K<Bank.Bones*12; ++K) M[K]=A[K]+(C[K]-A[K])*Mix;
		Rigid(M);
	}
	const char* HabitClip(float Time,float Seconds)
	{
		static const char* Names[]={"Rest1","Rest2","Rest3"};
		return Names[HabitOf(I,Time,Seconds,Through)];
	}
	void Pose(float Time,float Dt)
	{
		Clip(Time);
		if (Near || Alive) Carriage.Step(B,I,M,Dt);
		if (Alive) Gait.Step(B,I,M,Time);
		if (Near)
		{
			FCombatant A{I,int(B.Arm[I]),int(B.Side[I]),{B.X[I],B.Y[I],B.Z[I]},B.Yaw[I],1.f,M};
			Feet.Step(A,Dt,true,{B.VX[I],0,B.VZ[I]},B.Amp[I],B.Phase[I]);
		}
	}
	FVec World(int J,FVec P) const
	{
		const FVec V=F::Joint(M,J,P);
		const float S=std::sin(B.Yaw[I]), C=std::cos(B.Yaw[I]);
		return {B.X[I]+V.X*C+V.Z*S,B.Y[I]+V.Y,B.Z[I]-V.X*S+V.Z*C};
	}
	float Size() const { return DrawnTall(I,.5f); }
	float Gap() const
	{
		float Most=0.f;
		for (int J=1; J<17; ++J) Most=std::max(Most,(F::Joint(M,J,Rest[J])-F::Joint(M,Parent[J],Rest[J])).Length());
		return Most;
	}
private:
	float Through=0.f;
};

static float SpeedAt(float T) { return T<2.f ? 0.f : T<9.f ? 1.38f : T<12.f ? 3.5f : 0.f; }
static float Pace(float T) { return T<3.f ? 0.f : T<10.f ? 1.38f : 0.f; }
static float TurnAt(float T) { return T>5.f && T<6.2f ? .7f : 0.f; }

// Joints hold, nothing snaps, planted boots stay where they are.
static void Sound(const FBank& Bank,const char* Name)
{
	FBattle B(3,.05f);
	float Gap=0.f, PlainGap=0.f, Snap=0.f, Jerk[2]={0,0}, Low=9.f, PlainSnap=0.f, Slide[4]={0,0,0,0}, Leg=0.f;
	for (int Alive=0; Alive<2; ++Alive) for (int Near=0; Near<2; ++Near) for (int I=0; I<60; ++I)
	{
		FWalker W(B,Bank,I,Alive!=0,Near!=0);
		W.Place(-150.f,-150.f,.4f+.1f*I);
		const float Dt=1.f/60.f;
		float Was[19*12];
		FVec Held[2]{}, HeadWas{}, HeadV{};
		bool Down[2]={false,false};
		for (int N=0; N<60*14; ++N)
		{
			const float T=N*Dt+3.f*I;
			W.Move(SpeedAt(N*Dt),TurnAt(N*Dt),Dt);
			W.Pose(T,Dt);
			for (unsigned K=0; K<Bank.Bones*12; ++K) CHECK(std::isfinite(W.M[K]));
			(Alive ? Gap : PlainGap)=std::max(Alive ? Gap : PlainGap,W.Gap());
			if (N>2) for (int J=0; J<17; ++J)
			{
				float Dot=0.f;
				for (int K=0; K<12; ++K) if (K%4!=3) Dot+=W.M[12*J+K]*Was[12*J+K];
				const float Angle=std::acos(std::clamp((Dot-1.f)*.5f,-1.f,1.f));
				// Starts and stops are eased by FStrandMotion in the game, so look at the steady walk and at rest.
				const float At=N*Dt;
				if ((At>.5f && At<2.f) || (At>3.5f && At<8.9f)) (Alive ? Snap : PlainSnap)=std::max(Alive ? Snap : PlainSnap,Angle);
			}
			std::copy_n(W.M,19*12,Was);
			const FVec Head=W.World(4,{0,1.7f,0});
			const FVec V=(Head-HeadWas)*60.f;
			if (N>30) Jerk[Alive]=std::max(Jerk[Alive],(V-HeadV).Length()*60.f);
			HeadWas=Head; HeadV=V;
			if (Alive) Low=std::min(Low,W.World(0,{0,1,0}).Y-B.Y[I]);
			// at a steady walk, the middle of each stance
			if (N*Dt>3.5f && N*Dt<4.9f) for (int S=0; S<2; ++S)
			{
				const float C=B.Phase[I]*.159154943f+.5f*S, U=C-std::floor(C);
				const FVec At=W.World(S ? 16 : 10,Rest[S ? 16 : 10]);
				if (U>.08f && U<.45f)
				{
					if (!Down[S]) { Held[S]=At; Down[S]=true; }
					Slide[Alive*2+Near]=std::max(Slide[Alive*2+Near],std::hypot(At.X-Held[S].X,At.Z-Held[S].Z));
				}
				else Down[S]=false;
			}
			if (Alive) for (int S=0; S<2; ++S) Leg=std::max(Leg,(F::Joint(W.M,S ? 14 : 8,Rest[S ? 14 : 8])-F::Joint(W.M,S ? 16 : 10,Rest[S ? 16 : 10])).Length());
		}
	}
	std::printf("%s: joints apart %.4f m (%.4f without), fastest turn %.1f deg a frame (%.1f without), head at most %.0f m/s2 (%.0f without), hips no lower than %.2f m, boots slide %.3f m near and %.3f far (%.3f and %.3f without)\n",
		Name,Gap,PlainGap,Snap*57.3f,PlainSnap*57.3f,Jerk[1],Jerk[0],Low,Slide[3],Slide[2],Slide[1],Slide[0]);
	CHECK(Gap<PlainGap+.003f);
	CHECK(Snap<PlainSnap+.07f);
	CHECK(Low>.76f);
	CHECK(Slide[3]<Slide[1]+.012f && Slide[2]<Slide[0]+.012f);
	CHECK(Leg<.87f);
}

// What the eye calls stiff: every man alike, every step alike, and a trunk that turns as one piece.
struct FLife { float Men=0.f, Steps=0.f, Back=0.f, Rest=0.f; };
static FLife Measure(const FBank& Bank,bool Alive)
{
	FBattle B(3,.05f);
	constexpr int Men=60, Steps=12, Parts=9;
	const int Bone[Parts]={0,2,4,5,6,7,11,12,13};
	std::vector<FVec> Mean(Men*Parts);
	FLife L;
	for (int I=0; I<Men; ++I)
	{
		FWalker W(B,Bank,I,Alive,true);
		W.Place(-150,-150,.3f);
		B.Phase[I]=0.f;
		std::vector<FVec> Seen;
		float Was=0.f, Spread=0.f;
		int Frames=0;
		for (int N=0; int(Seen.size())<Steps*Parts && N<60*60; ++N)
		{
			W.Move(1.38f,0.f,1.f/60.f);
			W.Pose(N/60.f,1.f/60.f);
			const float P=B.Phase[I];
			if (N>120)
			{
				// how far the chest is turned against the hips
				const auto Way=[&](int J){ const FVec V=F::Joint(W.M,J,{1,0,0})-F::Joint(W.M,J,{0,0,0}); return std::atan2(V.Z,V.X); };
				const float D=Way(2)-Way(0); Spread+=D*D; ++Frames;
				if (Was<1.5708f && P>=1.5708f) for (int K=0; K<Parts; ++K) Seen.push_back(F::Joint(W.M,Bone[K],Rest[Bone[K]]+FVec{0,K==2 ? .12f : 0.f,0}));
			}
			Was=P;
		}
		CHECK(int(Seen.size())==Steps*Parts);
		float Own=0.f;
		for (int K=0; K<Parts; ++K)
		{
			FVec A{};
			for (int S=0; S<Steps; ++S) A=A+Seen[S*Parts+K]*(1.f/Steps);
			for (int S=0; S<Steps; ++S) Own+=F::Square(Seen[S*Parts+K]-A)/(Steps*Parts);
			Mean[I*Parts+K]=A;
		}
		L.Steps+=std::sqrt(Own)/Men; L.Back+=std::sqrt(Spread/Frames)/Men;
		// and at rest: how far the hips travel in twenty seconds
		FWalker R(B,Bank,I,Alive,true);
		R.Place(-150,-150,.3f);
		float Lo=9.f, Hi=-9.f;
		for (int N=0; N<60*20; ++N) { R.Move(0,0,1.f/60.f); R.Pose(N/60.f,1.f/60.f); const float X=F::Joint(R.M,0,Rest[0]).X; Lo=std::min(Lo,X); Hi=std::max(Hi,X); }
		L.Rest+=(Hi-Lo)/Men;
	}
	for (int K=0; K<Parts; ++K)
	{
		FVec A{};
		for (int I=0; I<Men; ++I) A=A+Mean[I*Parts+K]*(1.f/Men);
		for (int I=0; I<Men; ++I) L.Men+=F::Square(Mean[I*Parts+K]-A)/(Men*Parts);
	}
	L.Men=std::sqrt(L.Men);
	return L;
}

static void Lively(const FBank& Bank)
{
	const FLife Was=Measure(Bank,false), Is=Measure(Bank,true);
	std::printf("              before   after\nman from man  %.1f cm  %.1f cm\nstep to step  %.1f cm  %.1f cm\nback twist    %.1f deg %.1f deg\nhips at rest  %.1f cm  %.1f cm\n",
		Was.Men*100,Is.Men*100,Was.Steps*100,Is.Steps*100,Was.Back*57.3f,Is.Back*57.3f,Was.Rest*100,Is.Rest*100);
	CHECK(Is.Men>1.3f*Was.Men && Is.Steps>4.f*Was.Steps && Is.Steps>.008f && Is.Rest>Was.Rest+.02f);
	CHECK(Is.Men<.09f && Is.Steps<.04f);
}

// The same at any frame rate, once a frame however often he is drawn, and nothing at all when faded out.
static void Fair(const FBank& Bank)
{
	float Worst=0.f;
	FVec Ref[12];
	for (int Hz : {144,60,30})
	{
		FBattle B(3,.05f);
		for (int I=0; I<12; ++I)
		{
			FWalker W(B,Bank,I,true,false);
			W.Place(-150,-150,.3f); B.Phase[I]=.5f*I;
			const int Sub=720/Hz;
			for (int N=0; N<720*4; ++N)
			{
				W.Move(1.4f,0.f,1.f/720.f);
				if ((N+1)%Sub==0) W.Pose((N+1)/720.f,float(Sub)/720.f);
			}
			const FVec H=F::Joint(W.M,4,{0,1.7f,0});
			if (Hz==144) Ref[I]=H; else Worst=std::max(Worst,(H-Ref[I]).Length());
		}
	}
	std::printf("heads at 30 and 60 against 144 frames a second: %.4f m apart\n",Worst);
	CHECK(Worst<.012f);
	FBattle B(3,.05f);
	FWalker W(B,Bank,5,false,false);
	W.Place(-150,-150,.3f);
	FGait G;
	for (int N=0; N<200; ++N)
	{
		W.Move(1.4f,0,1.f/60.f); W.Pose(N/60.f,1.f/60.f);
		float One[19*12], Two[19*12], Off[19*12];
		std::copy_n(W.M,19*12,One); std::copy_n(W.M,19*12,Two); std::copy_n(W.M,19*12,Off);
		G.Step(B,5,One,N/60.f); G.Step(B,5,Two,N/60.f); G.Step(B,5,Off,N/60.f,0.f);
		float D=0.f, Z=0.f;
		for (unsigned K=0; K<Bank.Bones*12; ++K) { D=std::max(D,std::abs(One[K]-Two[K])); Z=std::max(Z,std::abs(Off[K]-W.M[K])); }
		CHECK(D<1.e-5f); CHECK(Z<.02f);
	}
}

// With an enemy in front of him the weapon must stay about where the clip puts it: the blows are timed on that.
static void Guarded(const std::string& Data)
{
	for (const char* Name : {"levy_swordsman","wardens_spearman","levy_archer"})
	{
		const FBank Bank(Data+Name+"_combat.sanim");
		FBattle B(3,.05f);
		const FClip &Ready=Bank.Clip("Ready"), &March=Bank.Clip("March"), &Attack=Bank.Clip(Bank.Arm==Bow ? "Attack" : "Attack1");
		float Most[3]={};
		for (int Mode=0; Mode<3; ++Mode) for (int I=0; I<40; ++I)
		{
			B.Arm[I]=Bank.Arm; B.Ready[I]=1.f; B.VX[I]=B.VZ[I]=0.f; B.Yaw[I]=0.f; B.Act[I]=Mode==2 ? EAct::Swing : EAct::Ready;
			B.Amp[I]=Mode==1 ? .2f : 0.f;
			FGait G;
			for (int N=0; N<600; ++N)
			{
				float M[19*12], Was[19*12];
				B.Phase[I]=std::fmod(N*.1f,6.2831853f);
				if (Mode==1) B.VZ[I]=.8f;
				Bank.Pose(Mode==0 ? Ready : Mode==1 ? March : Attack,Mode==1 ? B.Phase[I]*.159154943f : std::fmod(N/60.f,1.f),M);
				std::copy_n(M,19*12,Was);
				G.Step(B,I,M,N/60.f);
				for (int J : {7,13}) Most[Mode]=std::max(Most[Mode],(F::Joint(M,J,Rest[J])-F::Joint(Was,J,Rest[J])).Length());
			}
		}
		std::printf("%s in guard: hands moved at most %.3f m standing, %.3f stepping, %.3f in a blow\n",Name,Most[0],Most[1],Most[2]);
		CHECK(Most[0]<.10f && Most[1]<.13f && Most[2]<.03f);
	}
}

// On the march his own weapon keeps off his own legs, as well as the plain clips do or better.
static void Unhurt(const std::string& Data)
{
	for (const char* Name : {"levy_swordsman","wardens_spearman"})
	{
		const FBank Bank(Data+Name+"_combat.sanim");
		int In[2]={0,0}, Frames=0;
		float Flick[2]={0,0};
		for (int Alive=0; Alive<2; ++Alive)
		{
			FBattle B(3,.05f);
			Frames=0;
			for (int I=0; I<80; ++I)
			{
				FWalker W(B,Bank,I,Alive!=0,true);
				W.Place(-150,-150,.3f);
				FVec From, To, Was{}, Speed{};
				FGait::Weapon(Bank.Arm==Spear,B.Side[I],From,To);
				for (int N=0; N<60*6; ++N)
				{
					W.Move(1.38f,0,1.f/60.f); W.Pose(N/60.f,1.f/60.f);
					if (N<90) continue;
					++Frames;
					const FVec A=F::Joint(W.M,13,From), Z=F::Joint(W.M,13,To);
					bool Cut=false;
					for (int J : {8,9,14,15}) for (int K=0; K<=16; ++K)
					{
						const FVec P=A+(Z-A)*(K/16.f), Top=F::Joint(W.M,J,Rest[J]), D=F::Joint(W.M,J,Rest[J+1])-Top;
						const FVec Near=Top+D*std::clamp((P-Top).Dot(D)/F::Square(D),0.f,1.f);
						Cut|=(P-Near).Length()<(J==8 || J==14 ? .085f : .06f);
					}
					In[Alive]+=Cut;
					const FVec V=(Z-Was)*60.f;
					if (N>92) Flick[Alive]=std::max(Flick[Alive],(V-Speed).Length()*60.f);
					Was=Z; Speed=V;
				}
			}
		}
		std::printf("%s: weapon in his own legs in %.1f%% of frames (%.1f%% without), its point at most %.0f m/s2 (%.0f without)\n",Name,100.f*In[1]/Frames,100.f*In[0]/Frames,Flick[1],Flick[0]);
		CHECK(In[1]<=In[0]+Frames/100);
		CHECK(Flick[1]<Flick[0]+120.f);
	}
}

static void Cost(const FBank& Bank)
{
	FBattle B(3,.05f);
	constexpr int Men=236;
	std::vector<std::unique_ptr<FWalker>> W;
	for (int I=0; I<Men; ++I) { W.push_back(std::make_unique<FWalker>(B,Bank,I,false,false)); W[I]->Place(-150,-150,.3f); }
	std::vector<FGait> G(Men);
	// The mean of all 200 frames also counts whatever else the machine was doing. The best run of 20 in a row is what the code itself costs.
	double Sum=0,Run=0,Best=1e9;
	for (int N=0; N<200; ++N)
	{
		for (auto& P : W) { P->Move(1.4f,0,1.f/60.f); P->Pose(N/60.f,1.f/60.f); }
		const auto T=std::chrono::steady_clock::now();
		for (int I=0; I<Men; ++I) G[I].Step(B,I,W[I]->M,N/60.f);
		const double Took=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-T).count(); Sum+=Took; Run+=Took;
		if (N%20==19) { Best=std::min(Best,Run/20); Run=0; }
	}
	std::printf("%d men take %.3f ms a frame, %.3f on average\n",Men,Best,Sum/200);
	CHECK(Best<1.);
}

// Seven men in a row set off, turn, run and stop; without FGait and then with it.
static void Film(const FBank& Bank,const char* File)
{
	std::FILE* Out=std::fopen(File,"wb");
	CHECK(Out);
	const int Who[]={4,11,23,38,52,67,71};
	constexpr int Men=7, Fps=30, Frames=Fps*13;
	const int Head[]={int(Bank.Bones),Men,Frames,2};
	std::fwrite(Head,4,4,Out);
	for (int Alive=0; Alive<2; ++Alive)
	{
		FBattle B(3,.05f);
		std::vector<std::unique_ptr<FWalker>> W;
		for (int K=0; K<Men; ++K) { W.push_back(std::make_unique<FWalker>(B,Bank,Who[K],Alive!=0,true)); W[K]->Place(-150.f+1.15f*(K-3),-150.f,0.f); }
		for (int N=0; N<Frames*2; ++N)
		{
			for (auto& P : W) { P->Move(Pace(N/60.f),0.f,1.f/60.f); P->Pose(N/60.f+4.f,1.f/60.f); }
			if (N&1) for (auto& P : W)
			{
				const float At[]={B.X[P->I]+150.f,B.Z[P->I]+150.f,B.Yaw[P->I],P->Size(),float(FaceOf(P->I))};
				std::fwrite(At,4,5,Out); std::fwrite(P->M,4,Bank.Bones*12,Out);
			}
		}
	}
	std::fclose(Out);
}

int main(int Count,char** Args)
{
	CHECK(Count>1);
	const std::string Data=Args[1];
	for (const char* Name : {"levy_swordsman","wardens_spearman","levy_archer"}) Sound(FBank(Data+Name+"_combat.sanim"),Name);
	const FBank Bank(Data+"levy_swordsman_combat.sanim");
	if (Count>2) Film(FBank(Data+(Count>3 ? Args[3] : "levy_swordsman")+"_combat.sanim"),Args[2]);
	Lively(Bank);
	Fair(Bank);
	Guarded(Data);
	Unhurt(Data);
	Cost(Bank);
	std::printf("Soldiers stand and walk like men.\n");
}
