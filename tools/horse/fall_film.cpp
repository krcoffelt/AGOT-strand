// Draws falling horses without Unreal: the clips the game plays today (above) and Core/StrandHorseFall.h (below), from the same moment.
//   cd tools/horse && C=../../unreal/Strand/Source/Strand/Core && c++ -std=c++17 -O2 -pthread -I$C fall_film.cpp $C/*.cpp -o fall_film
//   ./fall_film ../../unreal/Strand/Content/StrandData/ | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1280x1080 -r 30 -i - -pix_fmt yuv420p falls.mp4
// More arguments: the scene to draw (all of them if left out or -1) and every how many frames. Plain shading only: it shows how they move, not how they look.
#include "StrandHorseFall.h"
#include "StrandSeat.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
using namespace Strand;

struct FMesh { std::vector<float> V; std::vector<uint32_t> F; FVec Tint; };
static FMesh Read(const std::string& Path,FVec Tint)
{
	FMesh M; M.Tint=Tint;
	std::FILE* S=std::fopen(Path.c_str(),"rb");
	char Tag[4]; uint32_t N[2];
	if (!S || std::fread(Tag,1,4,S)!=4 || std::memcmp(Tag,"SMSH",4) || std::fread(N,4,2,S)!=2) { std::fprintf(stderr,"cannot read %s\n",Path.c_str()); std::exit(1); }
	M.V.resize(size_t(N[0])*17); M.F.resize(N[1]);
	if (std::fread(M.V.data(),4,M.V.size(),S)!=M.V.size() || std::fread(M.F.data(),4,M.F.size(),S)!=M.F.size()) std::exit(1);
	std::fclose(S);
	return M;
}
static constexpr int W=1280, H=1080, Half=H/2, Up=2, Hz=30;

struct FRigidHorse      // one horse and its rider in one of the two halves
{
	FHorse Horse; FSeat Seat;
	float Mat[42*12]{}, Man[19*12]{};
	FTumble Rider; FCombatant Who{};
	bool bUp=true;
	int Look=0;
};
struct FScene { const char* Name; float Seconds, Dies; int Horses; float Speed; EHorseMove Move; FVec Blow; FVec Eye, To; float Seeds[5]; bool bPan; };

struct FPicture
{
	std::vector<uint8_t> Pixels=std::vector<uint8_t>(size_t(W)*Up*Half*Up*3);
	std::vector<float> Depth=std::vector<float>(size_t(W)*Up*Half*Up);
	FVec Eye,To,Right,Top;
	void Clear()
	{
		for (int Y=0; Y<Half*Up; ++Y) for (int X=0; X<W*Up; ++X) { const float U=float(Y)/(Half*Up); uint8_t* Q=&Pixels[(size_t(Y)*W*Up+X)*3]; Q[0]=uint8_t(196-22*U); Q[1]=uint8_t(203-22*U); Q[2]=uint8_t(208-26*U); }
		std::fill(Depth.begin(),Depth.end(),1.e9f);
	}
	void Aim(FVec E,FVec At) { Eye=E; To=(At-E).Unit(); Right=FContact::Cross(To,{0,1,0}).Unit(); Top=FContact::Cross(Right,To); }
	FVec View(FVec A) const { const FVec D=A-Eye; return {D.Dot(Right),D.Dot(Top),D.Dot(To)}; }
	void Triangle(const FVec* T,const float* Shade,FVec Tint)
	{
		const float Zoom=.98f*W*Up, Cx=W*Up*.5f, Cy=Half*Up*.5f;
		float Sx[3],Sy[3];
		for (int K=0; K<3; ++K) { if (T[K].Z<.3f) return; Sx[K]=Cx+Zoom*T[K].X/T[K].Z; Sy[K]=Cy-Zoom*T[K].Y/T[K].Z; }
		const float Area=(Sx[1]-Sx[0])*(Sy[2]-Sy[0])-(Sx[2]-Sx[0])*(Sy[1]-Sy[0]);
		if (std::fabs(Area)<1.e-6f) return;
		const int X0=std::max(0,int(std::floor(std::min({Sx[0],Sx[1],Sx[2]})))), X1=std::min(W*Up-1,int(std::ceil(std::max({Sx[0],Sx[1],Sx[2]}))));
		const int Y0=std::max(0,int(std::floor(std::min({Sy[0],Sy[1],Sy[2]})))), Y1=std::min(Half*Up-1,int(std::ceil(std::max({Sy[0],Sy[1],Sy[2]}))));
		for (int Y=Y0; Y<=Y1; ++Y) for (int X=X0; X<=X1; ++X)
		{
			const float B1=((X-Sx[0])*(Sy[2]-Sy[0])-(Sx[2]-Sx[0])*(Y-Sy[0]))/Area, B2=((Sx[1]-Sx[0])*(Y-Sy[0])-(X-Sx[0])*(Sy[1]-Sy[0]))/Area, B0=1.f-B1-B2;
			if (B0<0.f || B1<0.f || B2<0.f) continue;
			const float Z=1.f/(B0/T[0].Z+B1/T[1].Z+B2/T[2].Z);
			const size_t At=size_t(Y)*W*Up+X;
			if (Z>=Depth[At]) continue;
			Depth[At]=Z;
			const float S=255.f*(B0*Shade[0]+B1*Shade[1]+B2*Shade[2]);
			Pixels[At*3]=uint8_t(std::clamp(S*Tint.X,0.f,255.f)); Pixels[At*3+1]=uint8_t(std::clamp(S*Tint.Y,0.f,255.f)); Pixels[At*3+2]=uint8_t(std::clamp(S*Tint.Z,0.f,255.f));
		}
	}
	void Ground()
	{      // a chequer one metre wide, so that a slide shows
		const int Gx=int(std::floor(Eye.X+To.X*8)), Gz=int(std::floor(Eye.Z+To.Z*8));
		for (int Z=Gz-26; Z<Gz+26; ++Z) for (int X=Gx-26; X<Gx+26; ++X)
		{
			auto G=[&](int A,int B) { return View({float(A),HeightAt(float(A),float(B)),float(B)}); };
			const FVec A=G(X,Z), B=G(X+1,Z), C=G(X+1,Z+1), D=G(X,Z+1), T1[]={A,B,C}, T2[]={A,C,D};
			const float Flat[]={1,1,1};
			const FVec Tint=(X+Z)&1 ? FVec{.45f,.49f,.40f} : FVec{.50f,.54f,.45f};
			Triangle(T1,Flat,Tint); Triangle(T2,Flat,Tint);
		}
	}
	void Draw(const FMesh& M,const float* Mat,int Bones,FVec Pos,float Yaw,FVec Tint)
	{
		const float Sin=std::sin(Yaw), Cos=std::cos(Yaw);
		const size_t N=M.V.size()/17;
		std::vector<FVec> P(N); std::vector<float> L(N);
		for (size_t I=0; I<N; ++I)
		{
			const float* V=&M.V[I*17]; FVec Q{}, R{};
			for (int K=0; K<4; ++K)
			{
				const float Weight=V[12+K]; if (Weight<=.004f) continue;
				const int J=int(V[8+K]); const float* B=Mat+12*(J<Bones ? J : 4);
				Q.X+=Weight*(B[0]*V[0]+B[1]*V[1]+B[2]*V[2]+B[3]); Q.Y+=Weight*(B[4]*V[0]+B[5]*V[1]+B[6]*V[2]+B[7]); Q.Z+=Weight*(B[8]*V[0]+B[9]*V[1]+B[10]*V[2]+B[11]);
				R.X+=Weight*(B[0]*V[3]+B[1]*V[4]+B[2]*V[5]); R.Y+=Weight*(B[4]*V[3]+B[5]*V[4]+B[6]*V[5]); R.Z+=Weight*(B[8]*V[3]+B[9]*V[4]+B[10]*V[5]);
			}
			const FVec World{Pos.X+Q.X*Cos+Q.Z*Sin,Pos.Y+Q.Y,Pos.Z-Q.X*Sin+Q.Z*Cos}, Way=FVec{R.X*Cos+R.Z*Sin,R.Y,-R.X*Sin+R.Z*Cos}.Unit();
			P[I]=View(World);
			L[I]=.42f+.75f*std::max(0.f,Way.Dot(FVec{.35f,.80f,-.50f}.Unit()))+.10f*Way.Y;
		}
		for (size_t T=0; T+2<M.F.size(); T+=3) { const FVec Tri[]={P[M.F[T]],P[M.F[T+1]],P[M.F[T+2]]}; const float S[]={L[M.F[T]],L[M.F[T+1]],L[M.F[T+2]]}; Triangle(Tri,S,Tint); }
	}
};

int main(int Count,char** Args)
{
	if (Count<2) { std::fprintf(stderr,"fall_film StrandData/ [scene] [every]\n"); return 1; }
	const std::string Data=Args[1]; const int Only=Count>2 ? std::atoi(Args[2]) : -1, Every=Count>3 ? std::max(1,std::atoi(Args[3])) : 1;
	FHorseRows Clips; std::vector<float> Poses;
	{
		std::FILE* S=std::fopen((Data+"horse.sanim").c_str(),"rb"); uint32_t Head[4]; if (!S || std::fread(Head,4,4,S)!=4) return 1;
		for (uint32_t I=0; I<Head[2]; ++I) { char Name[16]; uint32_t R[2]; float T; if (std::fread(Name,1,16,S)!=16 || std::fread(R,4,2,S)!=2 || std::fread(&T,4,1,S)!=1) return 1; Clips.First[I]=float(R[0]); Clips.Last[I]=float(R[1]); }
		Poses.resize(size_t(Head[1])*Head[3]*12); if (std::fread(Poses.data(),4,Poses.size(),S)!=Poses.size()) return 1; std::fclose(S); Clips.Poses=Poses.data();
	}
	const FMesh Body=Read(Data+"horse_courser_body1.smesh",{}), Mane=Read(Data+"horse_courser_mane1.smesh",{}), Tail=Read(Data+"horse_courser_tail1.smesh",{}), Tack=Read(Data+"horse_courser_harness1.smesh",{});
	const std::string Kind=Data+"levy_swordsman_";
	const FMesh Suit[]={Read(Kind+"coat_mid.smesh",{.30f,.40f,.28f}),Read(Kind+"kit_mid.smesh",{.55f,.48f,.40f}),Read(Kind+"armour1_mid.smesh",{.62f,.64f,.68f}),Read(Kind+"board1_mid.smesh",{.62f,.50f,.24f}),Read(Data+"head_06_mid.smesh",{.80f,.62f,.50f})};
	const FVec Coats[]={{.48f,.30f,.20f},{.62f,.60f,.58f},{.34f,.26f,.22f},{.66f,.42f,.24f},{.72f,.64f,.50f}};

	const FScene Scenes[]={
		{"struck at a stand",5.5f,.5f,3,0,EHorseMove::Idle,{1,0,.2f},{-6.2f,2.0f,-7.2f},{0,.75f,0},{.03f,.41f,.77f},false},
		{"brought down at the gallop",5.5f,.5f,1,11.5f,EHorseMove::Gallop,{0,0,-1},{-8.6f,1.9f,5.2f},{0,.8f,5.2f},{.23f},true},
		{"killed while rearing",5.f,.9f,1,0,EHorseMove::Rear,{.2f,0,-1},{-6.6f,1.7f,3.2f},{0,1.0f,-.4f},{.62f},false},
		{"a charge broken",6.f,.4f,5,11.f,EHorseMove::Gallop,{0,0,-1},{-12.5f,4.2f,15.5f},{0,.2f,7.5f},{.11f,.36f,.58f,.83f,.95f},false}};
	const FVec Field{-125.f,0,-100.f};
	std::vector<uint8_t> Out(size_t(W)*H*3);
	for (int N=0; N<int(sizeof Scenes/sizeof *Scenes); ++N)
	{
		const FScene& S=Scenes[N]; if (Only>=0 && Only!=N) continue;
		FRigidHorse Set[2][5]; FHorseFalls Falls; Falls.Reset(S.Horses); FPicture Half_[2]; float Pan[2]={};
		for (int B=0; B<2; ++B) for (int I=0; I<S.Horses; ++I)
		{
			FRigidHorse& R=Set[B][I]; const float X=S.Horses==1 ? 0.f : (I-(S.Horses-1)*.5f)*2.9f, Z=S.Speed>0 ? -S.Speed*S.Dies+(I%2)*1.6f : (I%2)*.8f;
			R.Horse.Place(Field.X+X,Field.Z+Z,0); R.Horse.Move=S.Move; R.Horse.At=S.Move==EHorseMove::Rear ? 0.f : S.Seeds[I]; R.Horse.Speed=S.Speed; R.Look=(I+N)%5; R.Who={I,Blade,1,{},0,1.f,R.Man}; R.Seat.bShield=true;
		}
		const int Frames=int(S.Seconds*Hz);
		for (int Frame=0; Frame<Frames; ++Frame)
		{
			for (int Sub=0; Sub<2; ++Sub)
			{
				const float Dt=.5f/Hz, T=Frame/float(Hz)+Sub*Dt;
				for (int B=0; B<2; ++B) for (int I=0; I<S.Horses; ++I)
				{
					FRigidHorse& R=Set[B][I]; FHorse& Q=R.Horse; const float Dies=S.Dies+(S.Horses>1 ? .16f*((I*2)%5) : 0.f);
					FHorseAsk Ask; if (S.Speed>0) { Ask.WayZ=1; Ask.bUrge=true; }
					const bool bNow=!Q.IsDown() && T>=Dies;
					const float Was=Q.Speed;
					if (bNow) Q.Start(Q.Speed>4.5f ? EHorseMove::Fall : EHorseMove::Death);
					Q.Step(Ask,Dt,0); if (!Q.IsDown() && S.Speed>0) Q.Speed=S.Speed;
					PoseHorse(Clips,Q,{},R.Mat);
					if (B) Falls.Frame(I,Q,R.Mat,Dt,10.f,1.f,1.f,S.Seeds[I],0,S.Blow);
					if (!Q.IsDown()) { PoseRider(Q,R.Mat,R.Seat,R.Man); R.Who.Pos={Q.X,Q.Y,Q.Z}; R.Who.Yaw=Q.Yaw; R.Rider.Watch(R.Who,Dt); }
					else
					{
						if (R.bUp) { R.bUp=false; const float K=I%2 ? -1.f : 1.f; R.Rider.Start({0,0,Was},{85.f*K,35.f,-40.f},1.35f); }
						FTumble::FLump Lumps[24]; const FVec Mid=R.Rider.Body[0].P; const int L=B ? Falls.Near(Mid.X,Mid.Z,2.2f,Lumps,24) : 0;
						R.Rider.Step(R.Who,Dt,true,Lumps,L);
					}
				}
			}
			if (S.bPan) for (int B=0; B<2; ++B) Pan[B]+=(std::max(-1.5f,Set[B][0].Horse.Z-Field.Z-4.5f)-Pan[B])*.14f;
			if (Frame%Every) continue;
			auto Paint=[&](int B)
			{
				FPicture& P=Half_[B]; P.Clear(); const FVec Go{0,0,Pan[B]}, Base{Field.X,HeightAt(Field.X,Field.Z+S.To.Z+Pan[B]),Field.Z}; P.Aim(Base+S.Eye+Go,Base+S.To+Go); P.Ground();
				for (int I=0; I<S.Horses; ++I)
				{
					const FRigidHorse& R=Set[B][I]; const FHorse& Q=R.Horse; const FVec At{Q.X,Q.Y,Q.Z}; const FVec Coat=Coats[R.Look];
					P.Draw(Body,R.Mat,42,At,Q.Yaw,Coat); P.Draw(Mane,R.Mat,42,At,Q.Yaw,Coat*.45f); P.Draw(Tail,R.Mat,42,At,Q.Yaw,Coat*.45f); P.Draw(Tack,R.Mat,42,At,Q.Yaw,{.36f,.20f,.16f});
					for (const FMesh& M : Suit) P.Draw(M,R.Man,19,R.Who.Pos,R.Who.Yaw,M.Tint);
				}
			};
			std::thread Other(Paint,0); Paint(1); Other.join();
			for (int Y=0; Y<H; ++Y) for (int X=0; X<W; ++X) for (int C=0; C<3; ++C)
			{
				const std::vector<uint8_t>& P=Half_[Y/Half].Pixels; int Sum=0;
				for (int A=0; A<Up; ++A) for (int B=0; B<Up; ++B) Sum+=P[((size_t(Y%Half)*Up+A)*W*Up+X*Up+B)*3+C];
				Out[(size_t(Y)*W+X)*3+C]=uint8_t(std::abs(Y-Half)<2 ? 30 : Sum/(Up*Up));
			}
			std::fwrite(Out.data(),1,Out.size(),stdout);
		}
	}
	return 0;
}
