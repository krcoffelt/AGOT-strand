// Draws the poses written by Tests/gait_test.cpp without Unreal: the same men before (above) and after (below).
//   c++ -std=c++17 -O2 gait_film.cpp -o gait_film
//   ./gait_film StrandData/ poses.bin [side|front] [every] [levy_spearman] | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1600x1200 -r 30 -i - -pix_fmt yuv420p gait.mp4
// Plain shading only. It shows how they move, not how they look.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct V3 { float X=0,Y=0,Z=0; };
static V3 operator-(V3 A,V3 B) { return {A.X-B.X,A.Y-B.Y,A.Z-B.Z}; }
static float Dot(V3 A,V3 B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }
static V3 Cross(V3 A,V3 B) { return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; }
static V3 Unit(V3 A) { const float L=1.f/std::sqrt(std::max(1.e-12f,Dot(A,A))); return {A.X*L,A.Y*L,A.Z*L}; }

struct FMesh { std::vector<float> V; std::vector<uint32_t> F; V3 Tint; };
static FMesh Read(const std::string& Path,V3 Tint)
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

static constexpr int W=1600, H=1200, Half=H/2, Up=2;
static std::vector<uint8_t> Pixels(W*Up*H*Up*3);
static std::vector<float> Depth(W*Up*H*Up);

int main(int Count,char** Args)
{
	// a fourth argument draws only every so many frames, for a quick look
	if (Count<3) { std::fprintf(stderr,"gait_film StrandData/ poses.bin [side|front]\n"); return 1; }
	const std::string Data=Args[1], Kind=std::string(Count>5 ? Args[5] : "levy_swordsman")+"_";
	const bool Side=Count>3 && !std::strcmp(Args[3],"side");
	std::FILE* In=std::fopen(Args[2],"rb");
	int Head[4];
	if (!In || std::fread(Head,4,4,In)!=4) return 1;
	const int Bones=Head[0], Men=Head[1], Frames=Head[2], Sets=Head[3], Each=5+Bones*12;
	std::vector<float> All(size_t(Each)*Men*Frames*Sets);
	if (std::fread(All.data(),4,All.size(),In)!=All.size()) return 1;
	std::vector<FMesh> Common, Armour, Board, Face;
	Common.push_back(Read(Data+Kind+"coat_mid.smesh",{.30f,.40f,.28f}));
	Common.push_back(Read(Data+Kind+"kit_mid.smesh",{.55f,.48f,.40f}));
	for (int I=0; I<3; ++I) Armour.push_back(Read(Data+Kind+"armour"+std::to_string(I)+"_mid.smesh",{.62f,.64f,.68f}));
	for (int I=0; I<4; ++I) Board.push_back(Read(Data+Kind+"board"+std::to_string(I)+"_mid.smesh",I&1 ? V3{.62f,.50f,.24f} : V3{.24f,.42f,.32f}));
	for (int I=0; I<24; ++I) { char N[40]; std::snprintf(N,40,"head_%02d_mid.smesh",I); Face.push_back(Read(Data+N,{.80f,.62f,.50f})); }

	std::vector<uint8_t> Out(W*H*3);
	std::vector<V3> P;
	std::vector<float> L;
	for (int Frame=0; Frame<Frames; Frame+=Count>4 ? std::max(1,std::atoi(Args[4])) : 1)
	{
		for (int Y=0; Y<H*Up; ++Y) for (int X=0; X<W*Up; ++X)
		{
			const float U=float(Y%(Half*Up))/(Half*Up); uint8_t* Q=&Pixels[(size_t(Y)*W*Up+X)*3];
			Q[0]=uint8_t(196-22*U); Q[1]=uint8_t(203-22*U); Q[2]=uint8_t(208-26*U);
		}
		std::fill(Depth.begin(),Depth.end(),1.e9f);
		for (int Set=0; Set<Sets; ++Set)
		{
			const float* Middle=&All[size_t(Each)*(size_t(Set*Frames+Frame)*Men+Men/2)];
			// The camera goes along with the man in the middle.
			const V3 Eye=Side ? V3{Middle[0]+8.6f,1.55f,Middle[1]+3.6f} : V3{Middle[0]+2.4f,1.6f,Middle[1]+9.4f};
			const V3 To=Unit(V3{Middle[0],.98f,Middle[1]}-Eye), Right=Unit(Cross(To,{0,1,0})), Top=Cross(Right,To);
			const float Zoom=1.02f*W*Up, Cx=W*Up*.5f, Cy=(Set*Half+Half*.5f)*Up;
			const auto View=[&](V3 A){ const V3 D=A-Eye; return V3{Dot(D,Right),Dot(D,Top),Dot(D,To)}; };
			const auto Triangle=[&](const V3* T,const float* Shade,V3 Tint)
			{
				float Sx[3],Sy[3];
				for (int K=0; K<3; ++K) { if (T[K].Z<.3f) return; Sx[K]=Cx+Zoom*T[K].X/T[K].Z; Sy[K]=Cy-Zoom*T[K].Y/T[K].Z; }
				const float Area=(Sx[1]-Sx[0])*(Sy[2]-Sy[0])-(Sx[2]-Sx[0])*(Sy[1]-Sy[0]);
				if (std::fabs(Area)<1.e-6f) return;
				const int X0=std::max(0,int(std::floor(std::min({Sx[0],Sx[1],Sx[2]})))), X1=std::min(W*Up-1,int(std::ceil(std::max({Sx[0],Sx[1],Sx[2]}))));
				const int Y0=std::max(Set*Half*Up,int(std::floor(std::min({Sy[0],Sy[1],Sy[2]})))), Y1=std::min((Set+1)*Half*Up-1,int(std::ceil(std::max({Sy[0],Sy[1],Sy[2]}))));
				for (int Y=Y0; Y<=Y1; ++Y) for (int X=X0; X<=X1; ++X)
				{
					const float B1=((X-Sx[0])*(Sy[2]-Sy[0])-(Sx[2]-Sx[0])*(Y-Sy[0]))/Area, B2=((Sx[1]-Sx[0])*(Y-Sy[0])-(X-Sx[0])*(Sy[1]-Sy[0]))/Area, B0=1.f-B1-B2;
					if (B0<0.f || B1<0.f || B2<0.f) continue;
					const float Z=B0*T[0].Z+B1*T[1].Z+B2*T[2].Z;
					const size_t At=size_t(Y)*W*Up+X;
					if (Z>=Depth[At]) continue;
					Depth[At]=Z;
					const float S=255.f*(B0*Shade[0]+B1*Shade[1]+B2*Shade[2]);
					Pixels[At*3]=uint8_t(std::min(255.f,S*Tint.X)); Pixels[At*3+1]=uint8_t(std::min(255.f,S*Tint.Y)); Pixels[At*3+2]=uint8_t(std::min(255.f,S*Tint.Z));
				}
			};
			// ground: a chequer one metre wide, so that a sliding boot shows
			const int Gx=int(std::floor(Middle[0])), Gz=int(std::floor(Middle[1]));
			for (int Z=Gz-14; Z<Gz+12; ++Z) for (int X=Gx-14; X<Gx+14; ++X)
			{
				const V3 A=View({float(X),0,float(Z)}), B=View({X+1.f,0,float(Z)}), C=View({X+1.f,0,Z+1.f}), D=View({float(X),0,Z+1.f});
				const V3 T1[]={A,B,C}, T2[]={A,C,D};
				const float Flat[]={1,1,1};
				const V3 Tint=(X+Z)&1 ? V3{.45f,.49f,.40f} : V3{.50f,.54f,.45f};
				Triangle(T1,Flat,Tint); Triangle(T2,Flat,Tint);
			}
			for (int Man=0; Man<Men; ++Man)
			{
				const float* A=&All[size_t(Each)*(size_t(Set*Frames+Frame)*Men+Man)], *Mat=A+5;
				const float Sin=std::sin(A[2]), Cos=std::cos(A[2]);
				const auto Draw=[&](const FMesh& M)
				{
					const size_t N=M.V.size()/17;
					P.resize(N); L.resize(N);
					for (size_t I=0; I<N; ++I)
					{
						const float* V=&M.V[I*17];
						V3 Q{}, R{};
						for (int K=0; K<4; ++K)
						{
							const float Weight=V[12+K];
							if (Weight<=.004f) continue;
							const int J=int(V[8+K]);
							const float* B=Mat+12*(J<Bones ? J : 4);      // joints of the face and hair go with the head
							Q.X+=Weight*(B[0]*V[0]+B[1]*V[1]+B[2]*V[2]+B[3]); Q.Y+=Weight*(B[4]*V[0]+B[5]*V[1]+B[6]*V[2]+B[7]); Q.Z+=Weight*(B[8]*V[0]+B[9]*V[1]+B[10]*V[2]+B[11]);
							R.X+=Weight*(B[0]*V[3]+B[1]*V[4]+B[2]*V[5]); R.Y+=Weight*(B[4]*V[3]+B[5]*V[4]+B[6]*V[5]); R.Z+=Weight*(B[8]*V[3]+B[9]*V[4]+B[10]*V[5]);
						}
						Q.X*=A[3]; Q.Y*=A[3]; Q.Z*=A[3];
						const V3 World{A[0]+Q.X*Cos+Q.Z*Sin,Q.Y,A[1]-Q.X*Sin+Q.Z*Cos}, Way=Unit({R.X*Cos+R.Z*Sin,R.Y,-R.X*Sin+R.Z*Cos});
						P[I]=View(World);
						L[I]=.42f+.75f*std::max(0.f,Dot(Way,Unit({.45f,.75f,.55f})))+.10f*Way.Y;
					}
					for (size_t T=0; T+2<M.F.size(); T+=3)
					{
						const V3 Tri[]={P[M.F[T]],P[M.F[T+1]],P[M.F[T+2]]};
						const float S[]={L[M.F[T]],L[M.F[T+1]],L[M.F[T+2]]};
						Triangle(Tri,S,M.Tint);
					}
				};
				for (const FMesh& M : Common) Draw(M);
				Draw(Armour[Man%3]); Draw(Board[Man%4]); Draw(Face[int(A[4])%24]);
			}
		}
		for (int Y=0; Y<H; ++Y) for (int X=0; X<W; ++X) for (int C=0; C<3; ++C)
		{
			int Sum=0;
			for (int A=0; A<Up; ++A) for (int B=0; B<Up; ++B) Sum+=Pixels[((size_t(Y)*Up+A)*W*Up+X*Up+B)*3+C];
			Out[(size_t(Y)*W+X)*3+C]=uint8_t(abs(Y-Half)<2 ? 30 : Sum/(Up*Up));
		}
		std::fwrite(Out.data(),1,Out.size(),stdout);
	}
	return 0;
}
