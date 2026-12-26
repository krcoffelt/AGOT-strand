#pragma once
#include "StrandRecoil.h"
#include "StrandFigure.h"

namespace Strand
{
// What keeps a soldier from moving like a wound-up toy. FCarriage gives each man a build and a style; this gives him a body.
// The back bends in links that follow one another instead of turning in one piece, the arms hang from the shoulder and trail
// at the elbow and wrist, the boots come down a little differently at every step, and he leans into a start, a stop, a turn or
// a hill. Standing, he puts his weight on one leg and later on the other. Nothing here repeats on a fixed beat.
//
// Laid over the pose after FCarriage and before FRecoil and FFootwork. It fits the legs itself, so it also serves the men of
// the middle distance, who have no footwork. It takes no Dt: a man drawn in two palettes at once is moved only once a frame.
struct FGait
{
	// How this man moves, 0 to 1 unless noted. The same man always moves the same way.
	struct FManner
	{
		float Loose=.5f, Wander=.5f, Wide=0.f, Left=1.f, Right=1.f, Delay=.4f, Drop=0.f, Curious=.5f, Restless=.5f, Heavy=.5f;
		float Hang=.5f, Slung=.5f, Tuck=0.f, Chin=0.f, Bow=0.f, Square=0.f, Vault=.5f;      // how he holds himself with nobody to fight
	};
	static FManner MannerOf(int I)
	{
		const FFigure Body=FigureOf(I);
		FManner W;
		W.Loose=std::clamp(.25f+.65f*LotOf(I,31)+.2f*Body.Swagger-.2f*Body.Stoop,0.f,1.f);
		W.Wander=LotOf(I,32);                                       // how unlike each other his steps are
		W.Wide=.022f*BellOf(I,33)+.012f*Body.Sway;                  // metres each boot is set further out
		W.Left=.55f+.9f*LotOf(I,34);                                // nobody swings both arms alike
		W.Right=.55f+.9f*LotOf(I,35);
		W.Delay=.25f+.5f*LotOf(I,36);                               // how far the shoulders trail the hips, in radians of the stride
		W.Drop=.075f*BellOf(I,37);                                  // one shoulder is carried lower
		W.Curious=LotOf(I,38);
		W.Restless=LotOf(I,39);
		W.Heavy=std::clamp(.55f*Body.Build+.3f*LotOf(I,40)+.25f*Body.Stoop,0.f,1.f);      // how hard he comes down on his heels
		// The weapon hangs from a long arm or is carried at the hip, the shield is held up or slung low at his side.
		W.Hang=LotOf(I,71); W.Slung=std::clamp(.75f*LotOf(I,72)+.35f*W.Loose,0.f,1.f); W.Tuck=LotOf(I,73);
		W.Chin=.11f*BellOf(I,74); W.Bow=.07f*BellOf(I,75); W.Square=.13f*BellOf(I,76); W.Vault=LotOf(I,77);
		return W;
	}

	FManner Manner;
	FRecoil::FSpring Trunk, Eyes, Elbows, Fists, Aside;      // Elbows and Fists: X is the left arm, Z the right
	FVec Went{};
	float Last=-99.f, WasPhase=0.f, WasYaw=0.f, Turned=0.f, Spin=0.f, Share=0.f, Hill=0.f;
	int Man=-1;

	// A smooth wandering value from -1 to 1. It passes through a new lot at every whole At.
	static float Drift(int I,std::uint32_t About,float At)
	{
		const float Whole=std::floor(At), U=At-Whole, S=U*U*(3.f-2.f*U);
		const std::uint32_t K=About+977u*std::uint32_t(std::int32_t(Whole));
		const float A=LotOf(I,K), B=LotOf(I,K+977u);
		return 2.f*(A+(B-A)*S)-1.f;
	}
	static float Smooth(float V,float From,float To) { return FRecoil::Rise(V,From,To); }

	// Which leg he rests on, -1 to 1. Each man changes over at times of his own and takes about a second to do it.
	static float Hip(int I,float Time,float Restless)
	{
		const float Long=11.f-6.f*Restless, At=Time/Long+7.f*LotOf(I,41), Whole=std::floor(At);
		const auto Side=[&](float N)
		{
			const float Lot=LotOf(I,5000u+std::uint32_t(std::int32_t(N)));
			return (Lot<.5f ? -1.f : 1.f)*(.35f+1.3f*std::abs(Lot-.5f));
		};
		const float Start=.15f+.6f*LotOf(I,9000u+std::uint32_t(std::int32_t(Whole)));
		return Side(Whole)+(Side(Whole+1.f)-Side(Whole))*Smooth((At-Whole-Start)*Long,0.f,1.15f);
	}
	// Now and then he looks at something, for as long as it is worth it.
	static FVec Glance(int I,float Time,float Curious)
	{
		const float Long=6.5f-3.5f*Curious, At=Time/Long+5.f*LotOf(I,42), Whole=std::floor(At);
		const std::uint32_t N=std::uint32_t(std::int32_t(Whole));
		if (LotOf(I,13000u+N)>.35f+.45f*Curious) return {};
		const float From=.1f+.35f*LotOf(I,17000u+N), For=.12f+.35f*LotOf(I,19000u+N);
		if (At-Whole<From || At-Whole>From+For) return {};
		return {.16f*(LotOf(I,21000u+N)-.35f),1.05f*(LotOf(I,23000u+N)-.5f),0};
	}

	// Weight is how much of all this shows, for fading it out where the plain crowd takes over.
	void Step(const FBattle& B,int I,float* M,float Time,float Weight=1.f)
	{
		using F=FContact;
		if (Man!=I) { *this=FGait{}; Man=I; Manner=MannerOf(I); }
		const EAct Act=B.Act[I];
		const float Vx=B.VX[I], Vz=B.VZ[I], Yaw=B.Yaw[I], Sin=std::sin(Yaw), Cos=std::cos(Yaw);
		const float Guard=std::clamp(B.Ready[I],0.f,1.f), Calm=1.f-Guard;
		const float Want=Act==EAct::Ready ? 1.f : Act==EAct::Loose || Act==EAct::Rise ? .3f : .15f;
		const float Dt=Time-Last;
		const bool Fresh=Dt>.25f || Dt<0.f;
		Last=Time;
		const FManner& W=Manner;
		const float Amp=std::clamp(B.Amp[I],0.f,1.f), Walk=Smooth(Amp,.02f,.34f), Run=Smooth(Amp,.6f,.95f), Still=1.f-Walk;
		const float Tired=std::clamp(1.f-B.Breath[I],0.f,1.f), Hurt=std::clamp(1.f-B.Health[I],0.f,1.f);
		const FVec Now{Vx*Cos-Vz*Sin,0,Vx*Sin+Vz*Cos};
		if (Fresh)
		{
			Trunk={}; Eyes={}; Elbows={}; Fists={}; Aside={}; Went={Vx,0,Vz};
			Turned=B.Phase[I]; WasPhase=B.Phase[I]; WasYaw=Yaw; Spin=Hill=0.f; Share=Want;
		}
		else if (Dt>1.e-5f)
		{
			auto Follow=[Dt](float& X,float Goal,float Rate){ X+=(Goal-X)*(1.f-std::exp(-Rate*Dt)); };
			const float Lap=6.2831853f;
			Turned+=std::remainder(B.Phase[I]-WasPhase,Lap); WasPhase=B.Phase[I];
			Follow(Spin,std::clamp(std::remainder(Yaw-WasYaw,Lap)/Dt,-5.f,5.f),7.f); WasYaw=Yaw;
			Follow(Share,Want,7.f);
			// The feet start and stop before the chest does. Went trails his speed, so what is between them is the push.
			const float Ease=1.f-std::exp(-4.5f*Dt);
			Went=Went+(FVec{Vx,0,Vz}-Went)*Ease;
			const FVec Push{(Vx-Went.X)*Cos-(Vz-Went.Z)*Sin,0,(Vx-Went.X)*Sin+(Vz-Went.Z)*Cos};
			const float Speed=std::hypot(Vx,Vz);
			float Climb=0.f;
			if (Speed>.3f)
			{
				const float A=.6f*Vx/Speed, C=.6f*Vz/Speed;
				Climb=std::clamp((HeightAt(B.X[I]+A,B.Z[I]+C)-HeightAt(B.X[I]-A,B.Z[I]-C))/1.2f,-.45f,.45f);
			}
			Follow(Hill,Climb,3.5f);
			const FVec Lean{std::clamp(.085f*Push.Z,-.13f,.16f)+(Hill>0.f ? .30f : .16f)*Hill,0,
				-std::clamp(.075f*Push.X+.019f*Spin*std::max(0.f,Now.Z),-.13f,.13f)};
			Trunk.Step(Lean,.95f,.62f-.14f*W.Loose,Dt);
			Trunk.Limit(.24f);
			Eyes.Step(Glance(I,Time,W.Curious)*Calm,1.5f,.86f,Dt);
		}
		const float Shown=Share*Weight;

		// Boots as the clip has them. The body moves over them and the legs are fitted again at the end.
		FVec Sole[2];
		const FVec HipAt[2]={{.1f,.95f,0},{-.1f,.95f,0}}, KneeAt[2]={{.115f,.52f,.015f},{-.115f,.52f,.015f}},
			AnkleAt[2]={{.12f,.095f,-.02f},{-.12f,.095f,-.02f}};
		for (int S=0; S<2; ++S) Sole[S]=F::Joint(M,S ? 16 : 10,AnkleAt[S]);
		const float Stretched=Low(M,Sole,HipAt,KneeAt,AnkleAt);
		FVec Knees[2]={F::Joint(M,9,KneeAt[0]),F::Joint(M,15,KneeAt[1])};

		// Turned/2pi counts strides. The left heel lands on the whole number, the right half way to the next.
		const float Cycle=Turned*.159154943f, P=Turned;
		const float Odd=.35f+.65f*W.Wander;
		const float Size=1.f+.52f*Odd*Drift(I,51,2.f*Cycle)+.2f*Drift(I,52,.31f*Cycle);      // this step against his others
		const float Beat=std::sin(P), Counter=std::cos(P);
		const float Gone=2.f*Cycle-std::floor(2.f*Cycle);                                   // since the last heel came down
		const auto Jolt=[](float U,float Peak)
		{
			if (U<=0.f) return 0.f;
			const float V=U/Peak;
			// Gone before the next one lands.
			return V*std::exp(1.f-V)*(1.f-Smooth(U,.55f,1.f));
		};
		const float Down=(.45f+.55f*W.Heavy)*(1.f+.5f*Tired+.9f*Run)*Size;

		// Standing. Slow wandering, and the weight on one leg. In guard he stays on the balls of his feet and never quite settles.
		const float Hips=Hip(I,Time,W.Restless)*Calm*Still;
		const float Fidget=Guard*Still;
		const float Tx=Drift(I,61,Time*.47f)+.5f*Drift(I,62,Time*1.13f), Tz=Drift(I,63,Time*.41f)+.5f*Drift(I,64,Time*1.02f), Ty=Drift(I,65,Time*(1.2f+.7f*W.Restless));
		const float Rate=1.35f+.9f*Tired+.35f*LotOf(I,43);
		const float Air=std::sin(Time*Rate+6.28f*LotOf(I,44)+.5f*Drift(I,66,Time*.3f))*(.5f+.9f*Tired);

		// ---- the pelvis
		const FVec Shift{
			(.043f*Hips+.006f*Tx*Still+.017f*Tx*Fidget)+.010f*Beat*Walk*(Size-1.f)*3.f,
			-.013f*std::abs(Hips)-(.007f+.007f*Ty)*Fidget-.024f*Down*Jolt(Gone,.13f)*Walk-.02f*Hurt*Walk
				// The clips walk on bent knees. Rise over the standing leg, as people do.
				+(.010f+(.008f+.020f*W.Vault)*Beat*Beat)*Walk*Calm*(1.f-Run)*(1.f-.6f*std::max(Tired,Hurt)),
			.005f*Tz*Still+.017f*Tz*Fidget-.010f*Jolt(Gone,.17f)*Walk+.10f*Trunk.At.X};
		const int Lastly=B.Arm[I]==Bow ? 19 : 17;
		for (int J=0; J<Lastly; ++J)
		{
			float* R=M+12*J;
			R[3]+=Shift.X*Shown; R[7]+=Shift.Y*Shown; R[11]+=Shift.Z*Shown;
		}
		// The free side drops, late and never the same twice.
		const FVec Belt=F::Joint(M,0,{0,1.f,0});
		const FVec Seat=FVec{.020f*Jolt(Gone,.2f)*Down*Walk,.065f*Counter*(Size-1.f)*Walk+.11f*Hips+.05f*Tz*Fidget,
			(.022f*std::sin(P-.3f)*Size)*Walk*(1.f-.4f*Run)+.075f*Hips}*Shown;
		const FVec Top=F::Joint(M,0,{0,1.12f,0});
		FBearing::Turn(M,0,Belt,Seat);
		// The back stands on the hips.
		const FVec Carried=F::Joint(M,0,{0,1.12f,0})-Top;
		for (int J=1; J<Lastly; ++J) if (J<8 || (J>10 && J<14) || J>16) Shift3(M,J,Carried);

		// ---- the back, in links. Each takes its share of the same movement later than the one below it.
		const auto Lift=[&](int From,FVec At,FVec Angle)
		{
			for (int J=From; J<Lastly; ++J) if (J<8 || (J>10 && J<14) || J>16) FBearing::Turn(M,J,At,Angle);
		};
		const float Coil=(.055f+.085f*W.Loose)*Size*Walk*(1.f-.35f*Guard);
		const float Roll=(.026f+.048f*W.Loose)*Size*Walk;
		const float Sag=.050f*Down*Walk;
		const auto Link=[&](float Late,float Part)
		{
			const float U=Gone-.5f*Late*.159154943f*2.f;
			return FVec{Trunk.At.X*Part+Sag*Jolt(U,.16f+.12f*Late),
				Coil*std::cos(P-Late),
				-Roll*std::sin(P-Late)+Trunk.At.Z*Part};
		};
		const FVec Slump{(.10f*Tired+.12f*Hurt)*(.4f+.6f*Calm)+W.Bow*Calm,W.Square*Calm,0};
		const FVec Waist=F::Joint(M,1,{0,1.12f,0});
		Lift(1,Waist,(Link(W.Delay,.5f)+Slump*.5f+FVec{.012f*Tz*Still,-.06f*Hips+.03f*Tx*Fidget,-.085f*Hips-.012f*Tx*Still})*Shown);
		const FVec Ribs=F::Joint(M,2,{0,1.28f,0});
		Lift(2,Ribs,(Link(W.Delay*2.f,.5f)+Slump*.5f+FVec{-.017f*Air,-.05f*Hips+.02f*Ty*Fidget,-.055f*Hips+W.Drop*(.5f+.5f*Calm)})*Shown);

		// ---- the head rides on all that and is kept nearly level, a moment late
		const FVec Nape=F::Joint(M,3,{0,1.5f,0}), Below=(Link(W.Delay,.5f)+Link(W.Delay*2.f,.5f))*-.55f;
		const FVec Bob=FVec{.020f*Down*Walk*Jolt(Gone-.10f,.2f)+.012f*Air,.02f*Drift(I,67,Time*.6f),.08f*Hips-.6f*W.Drop};
		const FVec Look=Eyes.At*(1.f-.5f*Run);
		const FVec Up=(Below-FVec{Slump.X*.55f-W.Chin*Calm,Slump.Y*.9f,0}+Bob+Look)*Shown;
		FBearing::Turn(M,3,Nape,Up*.4f);
		FBearing::Turn(M,4,Nape,Up*.4f);
		FBearing::Turn(M,4,F::Joint(M,4,{0,1.59f,.01f}),Up*.6f);

		// ---- the arms. A bow needs both hands where the clip has them.
		if (B.Arm[I]!=Bow)
		{
			const float Free=(Calm+.16f*Guard)*Walk*Size, Reach=.16f+.24f*W.Loose+.14f*Run;
			const float Swing[2]={Reach*.55f*W.Left*Free*std::cos(P-.18f),-Reach*W.Right*Free*std::cos(P-.18f-.2f*W.Loose)};
			// The forearm wants to be where the upper arm was, and the fist where the forearm was. Heels shake both.
			if (!Fresh && Dt>1.e-5f)
			{
				const float Shake=.05f*Down*Walk*Jolt(Gone,.12f), Slow=.35f+.45f*W.Loose;
				const auto Bent=[&](float S){ return -std::max(0.f,-S)*.7f-Slow*S*.35f; };
				Elbows.Step({Bent(Swing[0])+Shake-.25f*Trunk.At.X,0,Bent(Swing[1])+Shake-.35f*Trunk.At.X},2.1f,.6f,Dt);
				Fists.Step({-.35f*Swing[0]+Shake,0,-.55f*Swing[1]+1.6f*Shake},2.6f,.42f,Dt);
				Elbows.Limit(.4f); Fists.Limit(.3f);
			}
			for (int S=0; S<2; ++S)
			{
				const float Out=S ? -1.f : 1.f;
				const int J=S ? 11 : 5;
				const FVec Shoulder=F::Joint(M,J,{Out*.195f,1.445f,-.005f});
				const float Bend=S ? Elbows.At.Z : Elbows.At.X, Flick=S ? Fists.At.Z : Fists.At.X;
				const bool Pike=S && B.Arm[I]==Spear;
				const float Held=Calm*(1.f-.8f*Run);
				const FVec Upper=FVec{Swing[S]+.02f*Tz*Still+(S ? -.12f*W.Hang : .30f*W.Slung)*Held,0,Out*(-(S ? (Pike ? .06f : .16f)*W.Tuck : .10f*W.Slung)*Held+.018f*Air+.03f*Jolt(Gone,.2f)*Down*Walk*Calm)}*Shown;
				for (int K=J; K<=J+2; ++K) FBearing::Turn(M,K,Shoulder,Upper);
				const FVec Elbow=F::Joint(M,J+1,{Out*.35929313f,1.2184327f,-.02f});
				const FVec Lower=FVec{Bend*(Calm+.25f*Guard)*(S ? 1.f : .6f)+(S ? (Pike ? .14f : .42f)*W.Hang : .38f*W.Slung)*Held,0,0}*Shown;
				for (int K=J+1; K<=J+2; ++K) FBearing::Turn(M,K,Elbow,Lower);
				// A strapped shield goes with the forearm.
				if (!S) continue;
				FVec Wrist=FVec{Flick*(Calm+.2f*Guard)-.22f*W.Hang*Held,0,.4f*Flick*Calm}*Shown;
				// Two metres of ash magnify whatever the arm does, so the wrist takes most of it out again.
				if (Pike) Wrist=Wrist*.25f-(Upper+Lower)*.85f;
				FBearing::Turn(M,J+2,F::Joint(M,J+2,{Out*.49083725f,1.0131373f,.015f}),Wrist);
			}
		}

		// ---- the boots. Where one lands is settled while it is in the air and then stays, so nothing slides.
		FVec Goal[2];
		const float Duty=.53f-.225f*Run;
		for (int S=0; S<2; ++S)
		{
			const float C=Cycle+.5f*S, Whole=std::floor(C), T=C-Whole, U=std::clamp((T-Duty)/(1.f-Duty),0.f,1.f), G=U*U*(3.f-2.f*U);
			const auto Spot=[&](float N)
			{
				const std::uint32_t K=std::uint32_t(std::int32_t(N))*2u+std::uint32_t(S);
				return FVec{.034f*(2.f*LotOf(I,31000u+K)-1.f),0,.055f*(2.f*LotOf(I,47000u+K)-1.f)}*Odd;
			};
			const FVec A=Spot(Whole), Z=Spot(Whole+1.f);
			FVec Move=A+(Z-A)*G;
			Move.X+=(S ? -1.f : 1.f)*W.Wide*(1.f-.6f*Run);
			// Some lift their feet, others barely clear the grass.
			const float Air2=4.f*U*(1.f-U), Own=2.f*LotOf(I,45)-1.f, Step2=2.f*LotOf(I,53000u+std::uint32_t(std::int32_t(Whole))*2u+std::uint32_t(S))-1.f;
			Move.Y=(.013f+.016f*Own+.012f*Odd*Step2)*Air2*Air2;
			Goal[S]=Sole[S]+Move*(Walk*Shown);
			Shift3(M,S ? 16 : 10,Goal[S]-Sole[S]);
		}
		Legs(M,Goal,Knees,HipAt,KneeAt,AnkleAt,Lastly,Stretched);
		if (B.Arm[I]!=Bow)
		{
			const FVec Off=Clear(M,B.Arm[I]==Spear,B.Side[I],HipAt,KneeAt,AnkleAt)*Calm;
			if (Fresh) Aside.At=Off;
			else if (Dt>1.e-5f) Aside.Step(Off,3.f,.95f,Dt);
			FBearing::Turn(M,13,F::Joint(M,13,{-.49083725f,1.0131373f,.015f}),Aside.At*Shown);
		}
	}

	// The blade, or the haft, from end to end in the space of the bind pose. As in FContact.
	static void Weapon(bool Pike,int Side,FVec& From,FVec& To)
	{
		const FVec Elbow{.35929313f,1.2184327f,-.02f}, Wrist{.49083725f,1.0131373f,.015f}, Axis=(Wrist-Elbow).Unit();
		const FVec Grip=FVec{-Wrist.X,Wrist.Y,Wrist.Z}+(Pike ? FVec{-Axis.X,Axis.Y,0}.Unit()*.092f : FVec{-.04466f,-.06993f,.024f});
		const FVec Along=Pike ? FVec{0,0,1} : FVec{0,.22f,1}.Unit();
		From=Grip+Along*(Pike ? -1.04f : .048f);
		To=Grip+Along*(Pike ? 2.019f : Side ? .82f : .94f);
	}

private:
	// A long arm and a low blade must not go through his own legs: the wrist turns the weapon off them, by this much.
	static FVec Clear(const float* M,bool Pike,int Side,const FVec* HipAt,const FVec* KneeAt,const FVec* AnkleAt)
	{
		using F=FContact;
		const FVec Wrist{-.49083725f,1.0131373f,.015f};
		FVec From, To;
		Weapon(Pike,Side,From,To);
		const FVec Bones[4][2]={{F::Joint(M,14,HipAt[1]),F::Joint(M,14,KneeAt[1])},{F::Joint(M,15,KneeAt[1]),F::Joint(M,15,AnkleAt[1])},
			{F::Joint(M,8,HipAt[0]),F::Joint(M,8,KneeAt[0])},{F::Joint(M,9,KneeAt[0]),F::Joint(M,9,AnkleAt[0])}};
		const FVec Hand=F::Joint(M,13,Wrist);
		FVec All{}, A=F::Joint(M,13,From), Z=F::Joint(M,13,To);
		for (int Pass=0; Pass<4; ++Pass)
		{
			float Worst=0.f;
			FVec Turn{};
			for (int K=0; K<4; ++K) for (int N=0; N<=16; ++N)
			{
				const float Room=(K&1 ? .085f : .125f);
				const FVec P=A+(Z-A)*(N/16.f), D=Bones[K][1]-Bones[K][0];
				const FVec Near=Bones[K][0]+D*std::clamp((P-Bones[K][0]).Dot(D)/F::Square(D),0.f,1.f);
				const FVec Off=P-Near, Arm=P-Hand;
				const float In=Room-Off.Length(), Lever=Arm.Length();
				if (In<=0.f || Lever<.12f || In/Lever<=Worst) continue;
				Worst=In/Lever;
				// Off the leg, and rather to his right than between his knees.
				Turn=F::Cross(Arm,(Off+FVec{-.05f,0,0}).Unit())*(In/(Lever*Lever));
			}
			if (Worst<=0.f) break;
			All=F::Limit(All+Turn,.6f);
			A=Hand+F::Rotate(F::Joint(M,13,From)-Hand,All); Z=Hand+F::Rotate(F::Joint(M,13,To)-Hand,All);
		}
		return All;
	}
	static void Shift3(float* M,int J,FVec V) { float* R=M+12*J; R[3]+=V.X; R[7]+=V.Y; R[11]+=V.Z; }
	// Where a leg would have to stretch, the body must come down instead: by this much.
	static float Low(const float* M,const FVec* Goal,const FVec* HipAt,const FVec* KneeAt,const FVec* AnkleAt)
	{
		const float Reach=.9985f*((KneeAt[0]-HipAt[0]).Length()+(AnkleAt[0]-KneeAt[0]).Length());
		float Down=0.f;
		for (int S=0; S<2; ++S)
		{
			const FVec D=FContact::Joint(M,0,HipAt[S])-Goal[S];
			const float Need=D.Y-std::sqrt(std::max(0.f,Reach*Reach-D.X*D.X-D.Z*D.Z)), Soft=std::clamp(Need+.012f,0.f,.024f);
			Down=std::max(Down,Need>.012f ? Need : Soft*Soft/.048f);
		}
		return std::min(Down,.08f);
	}
	static void Legs(float* M,const FVec* Goal,const FVec* Knees,const FVec* HipAt,const FVec* KneeAt,const FVec* AnkleAt,int Lastly,float Stretched)
	{
		using F=FContact;
		const float A=(KneeAt[0]-HipAt[0]).Length(), B=(AnkleAt[0]-KneeAt[0]).Length(), Reach=.9998f*(A+B);
		// What the clip itself was short of is left as it was.
		const float Drop=std::max(0.f,Low(M,Goal,HipAt,KneeAt,AnkleAt)-Stretched);
		for (int J=0; J<Lastly; ++J) if (J!=10 && J!=16) M[12*J+7]-=Drop;
		for (int S=0; S<2; ++S)
		{
			const int J=S ? 14 : 8;
			const FVec Root=F::Joint(M,0,HipAt[S]), End=Root+F::Limit(Goal[S]-Root,Reach), Axis=(End-Root).Unit(), Bend=Knees[S]-Root;
			const FVec Pole=FVec{0,0,.012f}+F::Limit(Bend-Axis*Axis.Dot(Bend),.2f);
			const FVec Knee=F::Bend(Root,End,Pole,A,B);
			F::Fit(M,J,HipAt[S],KneeAt[S],Root,Knee);
			F::Fit(M,J+1,KneeAt[S],AnkleAt[S],Knee,End);
			Shift3(M,J+2,End-F::Joint(M,J+2,AnkleAt[S]));
		}
	}
};
}
