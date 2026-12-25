#pragma once
#include "StrandHorse.h"
#include "StrandTumble.h"

namespace Strand
{
// A horse that falls. Twenty-two jointed parts take over from the clip with the
// speed they already had. Each leg gives way at its own moment, so one horse
// goes down on its knees, another sits back on its haunches, and one brought
// down at the gallop goes over its shoulder and slides. Some still kick, or
// lift the head once, before they lie still.
//
//   Watch   every frame while it is on its feet: remembers where each part is and how fast it moves
//   Start   on the frame it is brought down
//   Step    afterwards, in place of the clips Death and Fall
//
// FHorseFalls below does all three for a whole squadron with one call a frame for each horse.
struct FHorseFall
{
	using FQ=FTumble::FQ;
	using FPlace=FTumble::FPlace;
	using FLump=FTumble::FLump;
	using C=FContact;
	static constexpr int Bones=42;      // HorseRig::Joints
	enum EPart { Croup, Barrel, Neck1, Neck2, Neck3, Head, Legs, Parts=Legs+16 };      // then four parts for each leg: near fore, off fore, near hind, off hind
	enum EPiece { Upper, Lower, Cannon, Foot };
	static constexpr int Leg(int L,int Piece) { return Legs+L*4+Piece; }

	struct FMade { int Bone; FVec At; float Mass, Spin; };
	struct FHinge { int A,B; FVec At, Low, High; };      // Low and High: how far the joint bends about each axis, in the frame of A
	struct FTouch { int Part; FVec At; float Radius; };
	struct FBody
	{
		FMade Made[Parts];
		FHinge Hinge[Parts-1];
		FTouch Touch[48];
		int Touches=0;
	};
	// Joints from tools/horse/rig.py, thicknesses from the courser's mesh. Built once.
	static const FBody& Built()
	{
		static const FBody Whole=[]
		{
			FBody W{};
			W.Made[Croup]={1,{0,1.30f,-.50f},112.f,7.f};
			W.Made[Barrel]={3,{0,1.24f,.20f},196.f,13.f};
			W.Made[Neck1]={5,{0,1.45f,.63f},27.f,.70f};
			W.Made[Neck2]={6,{0,1.67f,.72f},17.f,.36f};
			W.Made[Neck3]={7,{0,1.85f,.82f},11.f,.20f};
			W.Made[Head]={8,{0,1.71f,1.05f},27.f,.95f};
			W.Hinge[0]={Barrel,Croup,{0,1.40f,-.10f},{-.34f,-.24f,-.20f},{.34f,.24f,.20f}};
			W.Hinge[1]={Barrel,Neck1,{0,1.34f,.56f},{-.45f,-.42f,-.28f},{.55f,.42f,.28f}};
			W.Hinge[2]={Neck1,Neck2,{0,1.56f,.68f},{-.35f,-.40f,-.22f},{.42f,.40f,.22f}};
			W.Hinge[3]={Neck2,Neck3,{0,1.76f,.79f},{-.32f,-.36f,-.22f},{.42f,.36f,.22f}};
			W.Hinge[4]={Neck3,Head,{0,1.90f,.915f},{-.55f,-.30f,-.25f},{.60f,.30f,.25f}};
			for (int L=0; L<4; ++L)
			{
				const float X=L&1 ? -1.f : 1.f;
				const int U=Leg(L,Upper), D=U+1, N=U+2, F=U+3;
				FHinge* H=&W.Hinge[5+L*4];
				// the thigh and the upper arm swing out further than in
				const FVec Out=X>0.f ? FVec{0,-.26f,-.28f} : FVec{0,-.26f,-.48f}, In=X>0.f ? FVec{0,.26f,.48f} : FVec{0,.26f,.28f};
				if (L<2)
				{
					const int B=L ? 23 : 17;
					W.Made[U]={B,{.170f*X,1.05f,.55f},13.f,.40f};
					W.Made[D]={B+1,{.160f*X,.76f,.44f},8.f,.22f};
					W.Made[N]={B+2,{.152f*X,.34f,.455f},3.4f,.07f};
					W.Made[F]={B+3,{.150f*X,.075f,.495f},2.8f,.03f};
					H[0]={Barrel,U,{.165f*X,1.15f,.645f},{-1.12f,Out.Y,Out.Z},{.72f,In.Y,In.Z}};
					H[1]={U,D,{.163f*X,.955f,.418f},{-2.0f,-.05f,-.05f},{.62f,.05f,.05f}};
					H[2]={D,N,{.153f*X,.515f,.462f},{0.f,-.06f,-.06f},{2.05f,.06f,.06f}};
					H[3]={N,F,{.150f*X,.168f,.445f},{-.70f,-.16f,-.18f},{1.35f,.16f,.18f}};
				}
				else
				{
					const int B=L==3 ? 33 : 28;
					W.Made[U]={B,{.150f*X,1.14f,-.46f},24.f,.85f};
					W.Made[D]={B+1,{.155f*X,.84f,-.54f},11.f,.36f};
					W.Made[N]={B+2,{.138f*X,.39f,-.775f},4.4f,.11f};
					W.Made[F]={B+3,{.135f*X,.075f,-.735f},2.8f,.03f};
					H[0]={Croup,U,{.125f*X,1.27f,-.525f},{-1.02f,Out.Y,Out.Z},{.76f,In.Y,In.Z}};
					H[1]={U,D,{.165f*X,1.01f,-.355f},{-.45f,-.05f,-.05f},{1.32f,.05f,.05f}};
					H[2]={D,N,{.140f*X,.61f,-.77f},{-1.38f,-.05f,-.05f},{.47f,.05f,.05f}};
					H[3]={N,F,{.135f*X,.165f,-.78f},{-.75f,-.16f,-.18f},{1.80f,.16f,.18f}};
				}
			}
			auto Add=[&](int Part,FVec At,float R) { W.Touch[W.Touches++]={Part,At,R}; };
			for (float Z : {-.16f,.16f,.46f}) { Add(Barrel,{0,1.17f,Z},.29f); }
			Add(Barrel,{0,1.42f,-.02f},.24f); Add(Barrel,{0,1.46f,.34f},.22f);
			Add(Croup,{.05f,1.32f,-.42f},.225f); Add(Croup,{-.05f,1.32f,-.42f},.225f);
			Add(Croup,{.08f,1.29f,-.66f},.18f); Add(Croup,{-.08f,1.29f,-.66f},.18f);
			Add(Neck1,{0,1.43f,.66f},.155f); Add(Neck2,{0,1.70f,.68f},.13f); Add(Neck3,{0,1.88f,.77f},.10f);
			Add(Head,{0,1.90f,1.00f},.09f); Add(Head,{0,1.73f,1.02f},.10f); Add(Head,{0,1.60f,1.11f},.075f); Add(Head,{0,1.46f,1.20f},.058f);
			for (int L=0; L<4; ++L)
			{
				const float X=L&1 ? -1.f : 1.f;
				if (L<2)
				{
					Add(Leg(L,Upper),{.165f*X,1.12f,.66f},.085f); Add(Leg(L,Upper),{.165f*X,.96f,.38f},.075f);
					Add(Leg(L,Lower),{.153f*X,.52f,.465f},.058f); Add(Leg(L,Cannon),{.150f*X,.175f,.45f},.045f);
					Add(Leg(L,Foot),{.150f*X,.03f,.56f},.03f); Add(Leg(L,Foot),{.150f*X,.03f,.47f},.03f);
				}
				else
				{
					Add(Leg(L,Upper),{.175f*X,1.03f,-.37f},.09f); Add(Leg(L,Lower),{.140f*X,.61f,-.785f},.055f);
					Add(Leg(L,Cannon),{.137f*X,.175f,-.785f},.045f);
					Add(Leg(L,Foot),{.135f*X,.03f,-.66f},.03f); Add(Leg(L,Foot),{.135f*X,.03f,-.75f},.03f);
				}
			}
			return W;
		}();
		return Whole;
	}

	FPlace Body[Parts]{};
	FVec Speed[Parts]{}, Turning[Parts]{};
	bool Known=false, Active=false, Asleep=false;
	bool bLanded=false;      // for one frame: the trunk has met the ground
	float Slam=0.f;          // and how hard, in metres a second
	float Age=0.f, Still=0.f, Scale=1.f, Girth=1.f;
	unsigned Open=0;         // FBattle::Open()

	FVec World(int Part,FVec Bind) const { return Body[Part].P+Body[Part].Q.Turn(Bind-Built().Made[Part].At)*Scale; }
	FVec Middle() const { return (Body[Barrel].P*196.f+Body[Croup].P*112.f)*(1.f/308.f); }

	void Watch(const FHorse& H,const float* Mat,float Dt,float InScale=1.f)
	{
		const FQ Turned=FTumble::Facing(H.Yaw);
		const FVec Pos{H.X,H.Y,H.Z};
		const FBody& W=Built();
		const float K=1.f-std::exp(-30.f*Dt);
		bool Fresh=!Known || Active || Dt<1.e-4f || Dt>.12f;
		for (int I=0; I<Parts; ++I)
		{
			const FMade& L=W.Made[I];
			const FPlace Now{Pos+Turned.Turn(C::Joint(Mat,L.Bone,L.At))*InScale,(Turned*FTumble::Rotation(Mat,L.Bone)).Unit()};
			if (I==0 && C::Square(Now.P-Body[I].P)>2.5f) Fresh=true;      // it was put there and did not run there
			Speed[I]=Fresh ? FVec{H.VX(),0,H.VZ()} : Speed[I]+(C::Limit((Now.P-Body[I].P)*(1.f/std::max(Dt,1.e-4f)),17.f)-Speed[I])*K;
			Turning[I]=Fresh ? FVec{} : Turning[I]+(C::Limit((Now.Q*Body[I].Q.Inverse()).Angle()*(1.f/std::max(Dt,1.e-4f)),16.f)-Turning[I])*K;
			Body[I]=Now;
		}
		Scale=InScale; Known=true; Active=Asleep=bLanded=false; Age=Still=0.f;
	}

	// Seed is the horse's own, 0 to 1. Blow is the way the stroke went that
	// killed it, of any length; nothing when it is not known.
	void Start(const FHorse& H,const float* Mat,float Seed,FVec Blow={})
	{
		if (!Known) return;
		Active=true; Asleep=bLanded=bHit=bFelt=false; Age=Still=0.f; Down=-1.f;
		FRandom Roll(uint32_t(Seed*65521.f)+uint32_t(std::fabs(H.X*31.f+H.Z*17.f))+7u);
		auto Range=[&](float A,float B) { return A+(B-A)*Roll.Next(); };
		const FBody& W=Built();
		const FVec Ahead=Body[Barrel].Q.Turn({0,0,1}), Left=FVec{Ahead.Z,0,-Ahead.X}.Unit();
		const float Fast=std::fabs(H.Speed);

		// Which way it goes over: with the blow, or, struck from before or behind, to either side.
		Blow.Y=0.f;
		const float Hard=Blow.Length();
		if (Hard>1.e-3f) Blow=Blow*(1.f/Hard); else Blow={};
		float Way=Blow.Dot(Left);
		if (std::fabs(Way)<.35f) Way=Roll.Next()<.5f ? -1.f : 1.f;
		Over=Way>0.f ? 1.f : -1.f;
		const float Tip=Range(.30f,.85f), Shove=Hard>1.e-3f ? Range(.2f,.6f) : 0.f;
		for (int I : {int(Croup),int(Barrel)})
		{
			const float Share=I==Barrel ? Range(.8f,1.15f) : Range(.6f,1.05f);
			Speed[I]=Speed[I]+Left*(Over*Tip*Share*.55f)+Blow*Shove;
			Turning[I]=Turning[I]+Ahead*(-Over*Tip*Share*1.0f);
		}

		// When each leg gives way, in seconds.
		const int Near=Over>0.f ? 0 : 1;      // the side it will lie on
		float Fore=.1f, Hind=.1f;
		if (Fast>4.5f)
		{      // the forehand goes first, one leg before the other
			Fore=Range(.02f,.10f); Hind=Range(.22f,.50f);
			Hold[Near]=Fore; Hold[1-Near]=Fore+Range(.03f,.16f); Hold[2]=Hind; Hold[3]=Hind+Range(-.10f,.10f);
			Speed[Barrel].Y-=.4f; Turning[Barrel]=Turning[Barrel]+Left*Range(.2f,.9f);
		}
		else
		{
			const float Kind=Roll.Next();
			if (Kind<.38f) { Fore=Range(.05f,.16f); Hind=Range(.50f,.95f); }           // on its knees
			else if (Kind<.62f) { Fore=Range(.55f,.95f); Hind=Range(.05f,.15f); }      // back on its haunches
			else if (Kind<.82f) { Fore=Range(.05f,.20f); Hind=Range(.05f,.20f); }      // all at once, like a sack
			else { Fore=Hind=Range(.35f,.60f); }                                       // over to one side on stiff legs
			for (int L=0; L<4; ++L) Hold[L]=std::max(.02f,(L<2 ? Fore : Hind)*((L&1)==Near ? Range(.55f,.85f) : Range(.95f,1.25f)));
		}
		for (int L=0; L<4; ++L)
		{
			Rate[L]=Range(6.f,10.5f); Beat[L]=Range(0.f,6.2831853f);
			for (int P=0; P<4; ++P) Lie[L][P]=Range(-1.f,1.f);
		}
		// How long it is in dying. A third are dead before they land.
		const float Life=Roll.Next();
		Last=Life<.34f ? 0.f : Life<.72f ? Range(1.6f,3.2f) : Range(3.4f,6.f);
		Kick=Last>0.f ? Range(.22f,.60f) : 0.f;
		Lift=Life>.60f ? Range(.7f,1.6f) : -1.f;
		Stretch=Range(-1.f,1.f); Droop=Range(-1.f,1.f);

		// What the clip had bent, to be eased from: joints first, then the bones that have no part of their own.
		for (int I=0; I<Parts-1; ++I)
		{
			const FHinge& J=W.Hinge[I];
			Bent[I]=(Body[J.A].Q.Inverse()*Body[J.B].Q).Unit().Angle();
			Give[I]=C::Limit(Body[J.A].Q.Inverse().Turn(World(J.B,J.At)-World(J.A,J.At)),.20f);
		}
		auto Between=[&](int A,int B) { return (FTumble::Rotation(Mat,A).Inverse()*FTumble::Rotation(Mat,B)).Unit().Angle(); };
		Withers=Between(3,4); Blade[0]=Between(4,16); Blade[1]=Between(4,22);
		for (int L=0; L<4; ++L) Hoof[L]=Between(FootBone(L),FootBone(L)+1);
		Jaw=Between(8,9); Ear[0]=Between(8,10); Ear[1]=Between(8,11);
		const FQ Turned=FTumble::Facing(H.Yaw);
		for (int I=0; I<TailNodes; ++I)
		{
			Tail[I]=FVec{H.X,H.Y,H.Z}+Turned.Turn(C::Joint(Mat,12+std::min(I,3),TailRest(I)))*Scale;
			TailWas[I]=Tail[I];
		}
		for (int I=0; I<4; ++I) { const FVec R=Between(ManeOn(I),38+I); Mane[I]=R; ManeSpeed[I]={}; }
	}

	// The parts of it that a man, or another horse, comes to lie on.
	static constexpr int LumpsEach=8;
	int Lumps(FLump* Out) const
	{
		const float Grown=.25f+.75f*Smooth(.15f,.95f,Age);      // its own rider sits across it when it starts to fall: let him slide off, do not fling him
		static const int From[LumpsEach]={0,1,2,5,6,9,10,13};
		for (int I=0; I<LumpsEach; ++I) { const FTouch& T=Built().Touch[From[I]]; Out[I]={World(T.Part,T.At),T.Radius*Scale*(T.Part<=Barrel ? Girth : 1.f)*Grown}; }
		return LumpsEach;
	}

	// Moves the body on and writes its matrices as seen from where H stands now.
	// Rate is the number of small steps a second: 240 near the camera, 120 far off.
	void Step(const FHorse& H,float* Mat,float Dt,const FLump* Around=nullptr,int Count=0,float StepsASecond=240.f)
	{
		if (!Active) return;
		bLanded=false;
		if (!Asleep && Dt>0.f)
		{
			Dt=std::min(Dt,.1f);
			Feel();
			const int Steps=std::clamp(int(std::ceil(Dt*StepsASecond-.01f)),1,24);
			const float Small=Dt/Steps;
			const FVec Before=Speed[Barrel];
			for (int S=0; S<Steps; ++S) { Substep(Small,Around,Count); Age+=Small; }
			if (Down<0.f && bHit)
			{
				Down=Age; bLanded=true; Slam=std::max(0.f,-Before.Y);
			}
			Hair(Dt);
			float Fast=0.f;
			for (int I=0; I<Parts; ++I) Fast=std::max(Fast,Speed[I].Length()+.12f*Turning[I].Length());
			Still=Fast<.17f ? Still+Dt : 0.f;
			const bool Done=Down>=0.f && Age>Down+Last+.5f;
			if ((Done && Still>.4f) || Age>12.f) { Asleep=true; for (int I=0; I<Parts; ++I) Speed[I]=Turning[I]={}; }
		}
		Write(H,Mat);
	}
	// A body that lies still keeps its last pose and costs one copy a frame.
	void Keep(const FHorse& H,const float* Mat) { std::copy_n(Mat,Bones*12,Lying); LieX=H.X; LieY=H.Y; LieZ=H.Z; }
	void Rest(FHorse& H,float* Mat) { bLanded=false; std::copy_n(Lying,Bones*12,Mat); H.X=LieX; H.Y=LieY; H.Z=LieZ; H.Speed=H.Spin=0.f; }
	// Seconds since the trunk met the ground, or less than nothing.
	float SinceDown() const { return Down<0.f ? -1.f : Age-Down; }
	float DiesFor() const { return Last; }

private:
	static constexpr int TailNodes=5;
	FVec Give[Parts-1]{}, Bent[Parts-1]{}, Withers{}, Blade[2]{}, Hoof[4]{}, Jaw{}, Ear[2]{};
	FVec Tail[TailNodes]{}, TailWas[TailNodes]{}, Mane[4]{}, ManeSpeed[4]{};
	float Hold[4]{}, Rate[4]{}, Beat[4]{}, Lie[4][4]{};
	float Over=1.f, Down=-1.f, Last=0.f, Kick=0.f, Lift=-1.f, Stretch=0.f, Droop=0.f;
	float Lifts=.014f, OnSide=0.f;      // OnSide: 0 while it is upright or on its back, 1 once it lies flat
	bool bHit=false, bStone=false;
	float Lying[Bones*12]{}, LieX=0.f, LieY=0.f, LieZ=0.f;
	FVec Normal{0,1,0};
	static constexpr int Spots=5;
	float Level[Spots]{};      // the ground, as planes of one slope through these places
	FVec Under[Spots]{}, Sloped{};
	bool bFelt=false;

	static constexpr int FootBone(int L) { return L==0 ? 20 : L==1 ? 26 : L==2 ? 31 : 36; }
	static constexpr int ManeOn(int I) { return I<3 ? 5+I : 8; }
	static FVec TailRest(int I)
	{
		static const FVec L[TailNodes]={{0,1.48f,-.805f},{0,1.24f,-.945f},{0,.95f,-.985f},{0,.65f,-.995f},{0,.38f,-1.f}};
		return L[I];
	}
	static float Smooth(float A,float B,float V) { V=std::clamp((V-A)/(B-A),0.f,1.f); return V*V*(3.f-2.f*V); }

	// Once a frame, while it moves: the ground under the croup, the chest, the head and each pair of
	// feet, and whether there is any stone near. HeightAt is dear, about a thousandth of a millisecond.
	void Feel()
	{
		const FVec At[Spots]={Body[Croup].P,Body[Barrel].P,Body[Head].P,(Body[Leg(0,Foot)].P+Body[Leg(1,Foot)].P)*.5f,(Body[Leg(2,Foot)].P+Body[Leg(3,Foot)].P)*.5f};
		for (int I=0; I<Spots; ++I)
		{
			const float X=At[I].X-Under[I].X, Z=At[I].Z-Under[I].Z;
			if (bFelt && X*X+Z*Z<.0064f) continue;
			Under[I]=At[I]; Level[I]=HeightAt(At[I].X,At[I].Z);
		}
		const FVec Mid=Middle();
		if (const float X=Mid.X-Sloped.X, Z=Mid.Z-Sloped.Z; !bFelt || X*X+Z*Z>.04f)
		{
			Sloped=Mid;
			const float E=.6f;
			const float GX=(HeightAt(Mid.X+E,Mid.Z)-HeightAt(Mid.X-E,Mid.Z))/(2.f*E), GZ=(HeightAt(Mid.X,Mid.Z+E)-HeightAt(Mid.X,Mid.Z-E))/(2.f*E);
			Normal=FVec{-std::clamp(GX,-.8f,.8f),1.f,-std::clamp(GZ,-.8f,.8f)}.Unit();
			float PX=Mid.X, PZ=Mid.Z;
			bStone=PierPush(PX,PZ,2.4f);
			if (!bStone && Town::Near(Mid.X,Mid.Z)) bStone=Town::Push(PX,PZ,2.4f,Open);
		}
		bFelt=true;
	}
	static int Spot(int Part) { return Part<=Barrel ? Part : Part<=Neck2 ? 1 : Part<=Head ? 2 : Part<Leg(2,0) ? 3 : 4; }
	float Above(int Part,FVec P) const { const int I=Spot(Part); return (P.X-Under[I].X)*Normal.X+(P.Y-Level[I])*Normal.Y+(P.Z-Under[I].Z)*Normal.Z; }

	void Nudge(int I,FVec At,FVec D)
	{
		const FMade& L=Built().Made[I];
		Body[I].Q=Spun(Body[I].Q,C::Cross(At-Body[I].P,D)*(1.f/L.Spin));
		Body[I].P=Body[I].P+D*(1.f/L.Mass);
	}
	// How far B is bent against A, seen from A: an axis times an angle. Up to a quarter turn or so a short series does for the arc tangent.
	FVec Bend(int A,int B) const
	{
		FQ R=Body[A].Q.Inverse()*Body[B].Q;
		if (R.W<0.f) R={-R.X,-R.Y,-R.Z,-R.W};
		const float S=R.X*R.X+R.Y*R.Y+R.Z*R.Z;
		if (S>.25f) return R.Angle();
		const float K=2.f+S*(.33333333f+S*(.15f+S*(.0892857f+S*(.0607639f+S*.0447443f))));      // 2 asin(s)/s
		return {R.X*K,R.Y*K,R.Z*K};
	}
	// Small turns, thousands of them a frame: no sine and no root.
	static FQ Spun(FQ Q,FVec R)
	{
		const float S=.25f*C::Square(R);
		if (S>.01f) return (FQ::Of(R)*Q).Unit();
		const float K=.5f*(1.f-S*(1.f/6.f)), W=1.f-S*.5f;
		const FQ N=FQ{R.X*K,R.Y*K,R.Z*K,W}*Q;
		const float L=1.5f-.5f*(N.X*N.X+N.Y*N.Y+N.Z*N.Z+N.W*N.W);
		return {N.X*L,N.Y*L,N.Z*L,N.W*L};
	}
	float Ease(int I,FVec At,FVec N) const { const FMade& L=Built().Made[I]; return 1.f/L.Mass+C::Square(C::Cross(At-Body[I].P,N))/L.Spin; }
	void Join(int A,FVec PA,int B,FVec PB)
	{
		const FVec D=PB-PA;
		const float L=D.Length();
		if (L<1.e-6f) return;
		const FVec N=D*(1.f/L), J=N*(L/(Ease(A,PA,N)+Ease(B,PB,N)));
		Nudge(A,PA,J);
		Nudge(B,PB,J*-1.f);
	}
	void Twist(int A,int B,FVec R)
	{
		const float IA=1.f/Built().Made[A].Spin, IB=1.f/Built().Made[B].Spin, S=1.f/(IA+IB);
		Body[A].Q=Spun(Body[A].Q,R*(-IA*S));
		Body[B].Q=Spun(Body[B].Q,R*(IB*S));
	}
	void Apart(int A,FVec PA,int B,FVec PB,float Gap)
	{
		const FVec D=PA-PB;
		const float Q=C::Square(D);
		if (Q>=Gap*Gap || Q<1.e-8f) return;
		const float L=std::sqrt(Q);
		const FVec N=D*(1.f/L), J=N*(.6f*std::min(Gap-L,.02f)/(Ease(A,PA,N)+Ease(B,PB,N)));
		Nudge(A,PA,J);
		Nudge(B,PB,J*-1.f);
	}
	void Land(int I,FVec P,float Above,FVec N,const FPlace* Was,float Grip)
	{
		if (Above>=0.f) return;
		const float Depth=std::min(-Above,Lifts);
		Nudge(I,P,N*(Depth/Ease(I,P,N)));
		const FVec Bind=Was[I].Q.Turn(Body[I].Q.Inverse().Turn(P-Body[I].P))+Was[I].P;
		FVec Slide=P-Bind;
		Slide=Slide-N*Slide.Dot(N);
		const float L=Slide.Length();
		if (L<1.e-6f) return;
		const FVec T=Slide*(1.f/L);
		Nudge(I,P,T*(-std::min(L,Grip*Depth)/Ease(I,P,T)));
	}

	// Where a leg wants to be: Strong is how much of its strength is left, 0 to 1.
	void Muscles(float H)
	{
		const FBody& W=Built();
		const float Dead=Down<0.f ? 0.f : Age-Down;
		const float Alive=Last>0.f && Down>=0.f ? std::clamp(1.f-Dead/Last,0.f,1.f) : 0.f;
		auto Draw=[&](int I,FVec Want,float Pull)
		{
			const FHinge& J=W.Hinge[I];
			const FVec Now=Bend(J.A,J.B);
			Twist(J.A,J.B,Body[J.A].Q.Turn(Want-Now)*Pull);
			return Now;
		};
		auto Per=[&](float Tone) { return 1.f-std::exp(-Tone*H); };

		// The back: held at first, then slack.
		const float Fade=std::exp(-Age*2.2f);
		Draw(0,Bent[0]*Fade,Per(40.f*Fade+5.f));
		// The neck is thrown up as it goes, then drops. Lying on its side, a horse that is not yet dead lifts its head once.
		const float Toss=Smooth(0.f,.16f,Age)*(1.f-Smooth(.30f,.70f,Age));
		const float Raise=Lift>=0.f && Down>=0.f ? Smooth(Lift,Lift+.45f,Dead)*(1.f-Smooth(Lift+.75f,Lift+1.05f,Dead)) : 0.f;
		const float Side=Body[Barrel].Q.Turn({1,0,0}).Y;      // above nothing when its left side is up
		const float Tone=26.f*std::exp(-Age*3.f)+3.f+150.f*Raise;
		for (int I=0; I<3; ++I)
		{
			const FVec Rest{.06f+.10f*Stretch-.20f*Toss*(I==0 ? 1.f : .5f),.34f*Side*Raise,0.f};
			Draw(1+I,Bent[1+I]*std::exp(-Age*4.f)+Rest,Per(Tone));
		}
		Draw(4,Bent[4]*std::exp(-Age*4.f)+FVec{.10f*Droop-.35f*Toss,.10f*Side*Raise,0},Per(18.f*std::exp(-Age*3.f)+4.f+60.f*Raise));

		for (int L=0; L<4; ++L)
		{
			const bool bFore=L<2;
			const int First=5+L*4;
			const float X=L&1 ? -1.f : 1.f;
			const float Gone=Age/Hold[L];
			const float Strong=1.f-Smooth(.45f,1.35f,Gone);                          // carries weight
			const float Buckle=Smooth(.5f,1.2f,Gone)*(1.f-OnSide);      // folds the way a leg folds, until no weight is on it
			const float Swing=Alive*Kick*std::sin(Rate[L]*Dead+Beat[L])*Smooth(.15f,.6f,Dead)*OnSide;
			const float Reach=Swing>0.f ? Swing : Swing*.6f;
			const FVec *B=Bent+First;
			const float* R=Lie[L];
			FVec Fold[4], Lax[4];
			if (bFore)
			{
				Fold[0]={.35f,0,0}; Fold[1]={-1.15f,0,0}; Fold[2]={1.75f,0,0}; Fold[3]={.7f,0,0};
				Lax[0]={-.02f+.30f*R[0]-.8f*Reach,0,X*(.04f+.05f*R[3])}; Lax[1]={-.62f+.34f*R[1]-.5f*Swing,0,0}; Lax[2]={.62f+.40f*R[2]+1.1f*std::fabs(Swing),0,0}; Lax[3]={.42f+.22f*R[3],0,0};
			}
			else
			{
				Fold[0]={-.62f,0,0}; Fold[1]={1.08f,0,0}; Fold[2]={-1.12f,0,0}; Fold[3]={.8f,0,0};
				Lax[0]={-.10f+.26f*R[0]-.9f*Reach,0,X*(.04f+.05f*R[3])}; Lax[1]={.38f+.24f*R[1]+.7f*std::fabs(Swing),0,0}; Lax[2]={}; Lax[3]={.52f+.24f*R[3],0,0};
			}
			const float Pull=Per(170.f*Strong+5.f*Buckle+(bFore ? 5.f : 6.f)+34.f*Alive*OnSide);
			float Stifle=0.f;
			for (int P=0; P<4; ++P)
			{
				if (!bFore && P==2) { Draw(First+P,{-1.04f*Stifle,0,0},Per(45.f)); continue; }      // stifle and hock fold together: tendons, which do not tire
				const FVec To=Lax[P]+(Fold[P]-Lax[P])*Buckle;
				const FVec Now=Draw(First+P,B[P]*Strong+To*(1.f-Strong),P==3 ? Per(60.f*Strong+9.f) : Pull);
				if (P==1) Stifle=Now.X;
			}
		}
	}

	void Substep(float H,const FLump* Around,int Count)
	{
		const FBody& W=Built();
		const FVec Across=Body[Barrel].Q.Turn({1,0,0});
		const float Up=Body[Barrel].Q.Turn({0,1,0}).Y;
		OnSide=Down<0.f ? 0.f : Up<0.f ? Smooth(.80f,.97f,std::fabs(Across.Y)) : Smooth(.55f,.85f,std::fabs(Across.Y));
		if (Down>=0.f && OnSide<1.f)
		{      // nothing holds a dead horse sitting up, on its breast or on its back: it goes on to the side that is nearer
			const float To=Up>0.f && std::fabs(Across.Y)<.3f ? -Over : Across.Y>0.f ? 1.f : -1.f;
			const FVec Ahead=Body[Barrel].Q.Turn({0,0,1}), Roll=Ahead*(To*(Up>0.f ? 1.f : -1.f));
			for (int I : {int(Croup),int(Barrel)}) if (Turning[I].Dot(Roll)<(Up>0.f ? 1.8f : 4.f)) Turning[I]=Turning[I]+Roll*((Up>0.f ? 10.f : 60.f)*(1.f-OnSide)*H);
			if (Body[Barrel].P.Y-Level[Barrel]>.62f*Scale) Speed[Barrel]=Speed[Barrel]+FVec{Ahead.Z,0,-Ahead.X}*(-To*3.f*H);
		}
		if (OnSide>0.f)
		{      // a flank is flatter than the round shapes that stand for it here: it does not roll on by itself
			const FVec Ahead=Body[Barrel].Q.Turn({0,0,1});
			const float Rub=1.f-std::exp(-(40.f/(1.f+.4f*Speed[Barrel].Length()))*OnSide*H);
			for (int I : {int(Croup),int(Barrel)}) Turning[I]=Turning[I]-Ahead*(Turning[I].Dot(Ahead)*Rub);
		}
		FPlace Was[Parts];
		for (int I=0; I<Parts; ++I)
		{
			Was[I]=Body[I];
			Speed[I].Y-=Gravity*H;
			Body[I].P=Body[I].P+Speed[I]*H;
			Body[I].Q=Spun(Body[I].Q,Turning[I]*H);
		}
		Lifts=.0015f+.0125f*Smooth(.08f,.25f,Age);      // a hoof that the clip had pressed into the ground is eased out, not shot out
		Muscles(H);
		const float Ajar=std::exp(-7.f*Age);
		for (int Pass=0; Pass<3; ++Pass)
		{
			for (int I=0; I<Parts-1; ++I)
			{
				const FHinge& J=W.Hinge[I];
				if (Pass!=1)
				{
					const FVec R=Bend(J.A,J.B);
					const FVec Off{std::clamp(R.X,J.Low.X,J.High.X)-R.X,std::clamp(R.Y,J.Low.Y,J.High.Y)-R.Y,std::clamp(R.Z,J.Low.Z,J.High.Z)-R.Z};
					if (C::Square(Off)>1.e-7f) Twist(J.A,J.B,Body[J.A].Q.Turn(Off)*.5f);
				}
				Join(J.A,World(J.A,J.At)+Body[J.A].Q.Turn(Give[I]*Ajar),J.B,World(J.B,J.At));
			}
			if (Pass!=1)
			{
				// Legs lie beside each other and under the body, not inside it.
				const FVec Low=World(Barrel,{0,1.20f,.46f}), Mid=World(Barrel,{0,1.20f,-.20f});
				const FVec Spine=Mid-Low;
				const float Long=1.f/std::max(.01f,C::Square(Spine)), Round=.275f*Girth*Scale;
				auto Clear=[&](int Part,FVec P,float R)
				{
					const FVec On=Low+Spine*std::clamp((P-Low).Dot(Spine)*Long,0.f,1.f);
					Apart(Part,P,Barrel,On,Round+R*Scale);
				};
				FVec Knee[4], Ankle[4], Toe[4];
				for (int L=0; L<4; ++L)
				{
					const float X=L&1 ? -1.f : 1.f;
					Knee[L]=L<2 ? World(Leg(L,Lower),{.153f*X,.52f,.465f}) : World(Leg(L,Lower),{.14f*X,.61f,-.785f});
					Ankle[L]=L<2 ? World(Leg(L,Cannon),{.15f*X,.175f,.45f}) : World(Leg(L,Cannon),{.137f*X,.175f,-.785f});
					Toe[L]=L<2 ? World(Leg(L,Foot),{.15f*X,.045f,.52f}) : World(Leg(L,Foot),{.135f*X,.045f,-.70f});
					Clear(Leg(L,Lower),Knee[L],.045f); Clear(Leg(L,Cannon),Ankle[L],.035f);
				}
				for (int L=0; L<4; L+=2)
				{
					Apart(Leg(L,Lower),Knee[L],Leg(L+1,Lower),Knee[L+1],.115f*Scale);
					Apart(Leg(L,Cannon),Ankle[L],Leg(L+1,Cannon),Ankle[L+1],.095f*Scale);
					Apart(Leg(L,Foot),Toe[L],Leg(L+1,Foot),Toe[L+1],.115f*Scale);
				}
				for (int F=0; F<2; ++F) for (int B=2; B<4; ++B) Apart(Leg(F,Cannon),Ankle[F],Leg(B,Cannon),Ankle[B],.10f*Scale);
				const FVec Nose=World(Head,{0,1.52f,1.16f}), Cheek=World(Head,{0,1.75f,1.02f});
				Clear(Head,Nose,.06f); Clear(Head,Cheek,.09f);
				for (int L=0; L<2; ++L) { Apart(Head,Nose,Leg(L,Lower),Knee[L],.13f*Scale); Apart(Head,Nose,Leg(L,Cannon),Ankle[L],.11f*Scale); }
			}
			for (int I=0; I<W.Touches; ++I)
			{
				const FTouch& T=W.Touch[I];
				const bool bTrunk=T.Part<=Barrel;
				const float R=T.Radius*Scale*(bTrunk ? Girth : 1.f);
				const FVec P=World(T.Part,T.At);
				const float Gap=Above(T.Part,P)-R;
				if (Gap<0.f)
				{
					// Hide slides on grass, a planted hoof holds.
					Land(T.Part,P-Normal*R,Gap,Normal,Was,bTrunk ? 1.0f : T.Part>=Legs && (T.Part-Legs)%4==Foot ? .85f : .75f);
					bHit|=bTrunk;
				}
				if (Pass!=1) for (int K=0; K<Count; ++K)
				{
					const FVec D=P-Around[K].At;
					const float Wide=R+Around[K].Radius, Q=C::Square(D);
					if (Q<Wide*Wide && Q>1.e-6f) { const float L=std::sqrt(Q); Land(T.Part,P,std::max(L-Wide,-.008f),D*(1.f/L),Was,.4f); }
				}
			}
		}
		if (bStone) for (int I : {int(Croup),int(Barrel),int(Neck2),int(Head)})
		{
			const float R=I<=Barrel ? .30f : .12f;
			float X=Body[I].P.X, Z=Body[I].P.Z;
			const bool Pier=PierPush(X,Z,R), Wall=Town::Near(X,Z) && Town::Push(X,Z,R,Open);
			if (Pier || Wall) { Body[I].P.X+=std::clamp(X-Body[I].P.X,-.03f,.03f); Body[I].P.Z+=std::clamp(Z-Body[I].P.Z,-.03f,.03f); }
		}
		const float Quiet=Down<0.f ? 0.f : std::clamp(Age-Down-Last-.3f,0.f,1.5f), Air=std::exp(-(.15f+3.f*Quiet)*H), Stiff=std::exp(-(1.6f+4.f*Quiet)*H);
		for (int I=0; I<Parts; ++I)
		{
			Speed[I]=C::Limit((Body[I].P-Was[I].P)*(Air/H),20.f);
			Turning[I]=C::Limit((Body[I].Q*Was[I].Q.Inverse()).Angle()*(Stiff/H),I<=Barrel ? 9.f : 12.f);
		}
	}

	// The tail is a cord that follows the croup and weighs nothing for it. The mane swings to where down is.
	void Hair(float Dt)
	{
		const int Steps=Dt>.012f ? 2 : 1;
		const float H=Dt/Steps, Keep=std::exp(-2.2f*H);
		for (int S=0; S<Steps; ++S)
		{
			Tail[0]=World(Croup,TailRest(0));
			const FVec Dock=World(Croup,{0,1.36f,-1.02f});      // the bone in the dock keeps the first part off the body
			for (int I=1; I<TailNodes; ++I)
			{
				const FVec Go=C::Limit((Tail[I]-TailWas[I])*Keep,12.f*H);
				TailWas[I]=Tail[I];
				Tail[I]=Tail[I]+Go+FVec{0,-Gravity*H*H,0};
			}
			Tail[1]=Tail[1]+(Dock-Tail[1])*(1.f-std::exp(-9.f*H));
			for (int Pass=0; Pass<3; ++Pass) for (int I=1; I<TailNodes; ++I)
			{
				const float Long=(TailRest(I)-TailRest(I-1)).Length()*Scale;
				const FVec D=Tail[I]-Tail[I-1];
				Tail[I]=Tail[I-1]+D*(Long/std::max(1.e-4f,D.Length()));
				const float Over_=Above(Croup,Tail[I])-.05f*Scale;
				if (Over_<0.f) { Tail[I]=Tail[I]-Normal*std::max(Over_,-.05f); TailWas[I].X+=(Tail[I].X-TailWas[I].X)*.4f; TailWas[I].Z+=(Tail[I].Z-TailWas[I].Z)*.4f; }
			}
		}
		for (int I=0; I<4; ++I)
		{
			const int On=I<3 ? Neck1+I : int(Head);
			const FVec G=Body[On].Q.Inverse().Turn({0,-1,0});
			const FVec Want{std::clamp(-.30f*G.Z,-.25f,.25f),0,std::clamp(.38f*G.X,-.38f,.38f)};
			ManeSpeed[I]=(ManeSpeed[I]+(Want-Mane[I])*(90.f*Dt))*std::exp(-7.f*Dt);
			Mane[I]=Mane[I]+C::Limit(ManeSpeed[I]*Dt,.2f);
		}
	}

	static void Set(float* M,int J,FQ Q,FVec Bind,FVec At)
	{
		const FVec X=Q.Turn({1,0,0}), Y=Q.Turn({0,1,0}), Z=Q.Turn({0,0,1}), T=At-(X*Bind.X+Y*Bind.Y+Z*Bind.Z);
		float* R=M+12*J;
		R[0]=X.X; R[4]=X.Y; R[8]=X.Z; R[1]=Y.X; R[5]=Y.Y; R[9]=Y.Z;
		R[2]=Z.X; R[6]=Z.Y; R[10]=Z.Z; R[3]=T.X; R[7]=T.Y; R[11]=T.Z;
	}
	// The barrel lies where it lies. Every other bone hangs from the one before it, so no joint ever opens.
	void Write(const FHorse& H,float* M) const
	{
		const FBody& W=Built();
		const FQ Un=FTumble::Facing(H.Yaw).Inverse();
		const FVec Pos{H.X,H.Y,H.Z};
		FQ Q[Parts];
		for (int I=0; I<Parts; ++I) Q[I]=(Un*Body[I].Q).Unit();
		const float Ajar=std::exp(-7.f*Age);
		auto Hang=[&](int Bone,FQ Turn,int From,FVec Pivot) { Set(M,Bone,Turn,Pivot,C::Joint(M,From,Pivot)); };
		Set(M,3,Q[Barrel],W.Made[Barrel].At,Un.Turn(Body[Barrel].P-Pos)*(1.f/Scale));
		Hang(2,FQ::Mix(Q[Barrel],Q[Croup],.5f),3,{0,1.38f,.10f});
		Hang(1,Q[Croup],2,{0,1.42f,-.1655f});
		std::copy_n(M+12,12,M);
		Hang(4,Q[Barrel]*FQ::Of(Withers*Ajar),3,{0,1.36f,.36f});
		Hang(5,Q[Neck1],4,{0,1.34f,.56f});
		Hang(6,Q[Neck2],5,{0,1.56f,.68f});
		Hang(7,Q[Neck3],6,{0,1.76f,.79f});
		Hang(8,Q[Head],7,{0,1.90f,.915f});
		const float Slack=1.f-Ajar;
		Hang(9,Q[Head]*FQ::Of(Jaw*Ajar+FVec{(.16f+.08f*Droop)*Slack,0,0}),8,{0,1.8409f,.928f});
		for (int S=0; S<2; ++S) Hang(10+S,Q[Head]*FQ::Of(Ear[S]*Ajar+FVec{(.42f+.12f*(S ? Droop : Stretch))*Slack,0,0}),8,{S ? -.047f : .047f,2.0049f,.9411f});
		for (int L=0; L<4; ++L)
		{
			const float X=L&1 ? -1.f : 1.f;
			const int U=Leg(L,Upper), First=L==0 ? 17 : L==1 ? 23 : L==2 ? 28 : 33;
			int From=1;
			if (L<2)
			{      // the shoulder blade goes a little way with the arm
				const float Arm=(Q[Barrel].Inverse()*Q[U]).Unit().Angle().X;
				From=First-1;
				Hang(From,Q[Barrel]*FQ::Of(Blade[L]*Ajar+FVec{.10f*Arm*Slack,0,0}),4,{.11f*X,1.50f,.38f});
			}
			for (int P=0; P<4; ++P) { Hang(First+P,Q[U+P],From,W.Hinge[5+L*4+P].At); From=First+P; }
			Hang(From+1,Q[U+3]*FQ::Of(Hoof[L]*Ajar+FVec{.10f*Slack,0,0}),From,L<2 ? FVec{.15f*X,.075f,.505f} : FVec{.135f*X,.07f,-.72f});
		}
		// tail
		int On=1;
		FQ Turn=Q[Croup];
		for (int I=0; I<TailNodes-1; ++I)
		{
			const FVec Rest=(TailRest(I+1)-TailRest(I)).Unit(), Now=Turn.Turn(Rest), To=Un.Turn(Tail[I+1]-Tail[I]).Unit(), Axis=C::Cross(Now,To);
			const float Sin=Axis.Length(), Cos=Now.Dot(To);
			if (Sin>1.e-5f) Turn=(FQ::Of(Axis*(std::atan2(Sin,Cos)/Sin))*Turn).Unit();
			Hang(12+I,Turn,On,TailRest(I));
			On=12+I;
		}
		static const FVec Roots[4]={{0,1.80f,.52f},{0,1.935f,.67f},{0,2.005f,.82f},{0,2.02f,1.f}};
		for (int I=0; I<4; ++I) Hang(38+I,Q[I<3 ? Neck1+I : int(Head)]*FQ::Of(Mane[I]),ManeOn(I),Roots[I]);
		// The last breaths, slower and further apart.
		const float Dead=SinceDown();
		if (Last>0.f && Dead>=0.f && Dead<Last)
		{
			const float Left=1.f-Dead/Last, Breath=.5f-.5f*std::cos(7.f*Dead-.45f*Dead*Dead/std::max(1.f,Last)*2.f), Wide=1.f+.045f*Breath*std::min(1.f,2.f*Left);
			float* R=M+12*3;
			for (int K=0; K<3; ++K) R[4*K]*=Wide;      // the bind pose is centred on X=0
		}
	}
};

// All the horses of a battle. One call a frame for each, after its clip has been posed.
struct FHorseFalls
{
	float Watched=95.f, Fine=45.f;      // metres from the camera: beyond the first a horse plays its clip, within the second it is moved in the finest steps
	int Most=24;                        // bodies in motion at once. Those that lie still cost next to nothing

	void Reset(int Horses) { All.assign(size_t(Horses),{}); Moving=0; }
	// Returns true when the pose is the falling body's. H is brought along to where the body lies, so
	// that sounds, dust and culling find it. Blow is the way the last stroke went, if it is known.
	bool Frame(int Row,FHorse& H,float* Mat,float Dt,float Far,float Size,float Girth,float Seed,unsigned Open,FVec Blow={})
	{
		if (Row<0 || Row>=int(All.size())) return false;
		FHorseFall& F=All[size_t(Row)];
		if (!H.IsDown())
		{
			if (F.Active) { if (!F.Asleep) --Moving; F=FHorseFall{}; }
			if (Far<Watched) F.Watch(H,Mat,Dt,Size); else F.Known=false;
			return false;
		}
		if (!F.Active)
		{
			if (!F.Known) return false;
			if (Moving>=Most) { F.Known=false; return false; }
			F.Girth=Girth;
			F.Start(H,Mat,Seed,Blow);
			++Moving;
		}
		if (F.Asleep) { F.Rest(H,Mat); return true; }
		FTumble::FLump Around[32];
		const FVec Mid=F.Middle();
		const int Count=Near(Mid.X,Mid.Z,2.6f,Around,32,Row);
		F.Open=Open;
		F.Step(H,Mat,Dt,Around,Count,Far<Fine ? 240.f : 160.f);
		if (F.Asleep) --Moving;
		const FVec Now=F.Middle();
		const FVec Shift{Now.X-H.X,0,Now.Z-H.Z};
		const float NewY=HeightAt(Now.X,Now.Z);
		for (int J=0; J<FHorseFall::Bones; ++J)
		{      // the matrices are read from where H stands, and H has moved
			const float S=std::sin(H.Yaw), K=std::cos(H.Yaw), Inv=1.f/F.Scale;
			float* R=Mat+J*12;
			R[3]-=(Shift.X*K-Shift.Z*S)*Inv; R[7]-=(NewY-H.Y)*Inv; R[11]-=(Shift.X*S+Shift.Z*K)*Inv;
		}
		H.X=Now.X; H.Y=NewY; H.Z=Now.Z; H.Speed=H.Spin=0.f;
		if (F.Asleep) F.Keep(H,Mat);
		return true;
	}
	bool Falling(int Row) const { return Row>=0 && Row<int(All.size()) && All[size_t(Row)].Active; }
	// How hard the trunk met the ground this frame, metres a second. Nothing on every other frame.
	float Landed(int Row) const { return Falling(Row) && All[size_t(Row)].bLanded ? std::max(.5f,All[size_t(Row)].Slam) : 0.f; }
	// Fallen horses near a place, for a rider who comes down on one.
	int Near(float X,float Z,float Radius,FTumble::FLump* Out,int Room,int Not=-1) const
	{
		int N=0;
		for (int I=0; I<int(All.size()) && N+FHorseFall::LumpsEach<=Room; ++I)
		{
			const FHorseFall& F=All[size_t(I)];
			if (!F.Active || I==Not) continue;
			const FVec M=F.Middle();
			const float A=M.X-X, B=M.Z-Z;
			if (A*A+B*B<Radius*Radius) N+=F.Lumps(Out+N);
		}
		return N;
	}
	int InMotion() const { return Moving; }
	const FHorseFall& At(int Row) const { return All[size_t(Row)]; }

private:
	std::vector<FHorseFall> All;
	int Moving=0;
};
}
