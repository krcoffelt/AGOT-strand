#include "StrandPlanWalk.h"
#include "StrandPlanStreets.h"
#include <cstdio>

using namespace Strand::Plan;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n",__LINE__,#x);return 1; } } while(0)

static bool Traverse(FPoint A,FPoint B,bool OnStreet)
{
    const int Count=int(std::hypot(B.X-A.X,B.Z-A.Z)*10)+1;
    for (int I=0;I<=Count;++I)
    {
        float T=float(I)/Count, X=A.X+(B.X-A.X)*T, Z=A.Z+(B.Z-A.Z)*T;
        if (!Walkable(X,Z) || (OnStreet && Street(X,Z)>.001f))
        {
            std::printf("Blocked at %.3f, %.3f\n",X,Z);
            return false;
        }
    }
    return true;
}

int main()
{
    const auto Lots=Plots();
    std::printf("Lots %zu\n",Lots.size());
    CHECK(Lots.size()>=430 && Lots.size()<=490);
    float Gap=999.f;
    int Counts[6][2]={};
    for (const auto& P:Lots)
    {
        CHECK(P.Kind>=0 && P.Kind<6 && P.Look>=0 && P.Look<2);
        ++Counts[P.Kind][P.Look];
        const PlotDetail::FBounds B(P);
        CHECK(!Walkable(P.X,P.Z));
        CHECK(!Walkable(P.X+.97f*(B.C*B.W+B.S*B.D),P.Z+.97f*(B.C*B.D-B.S*B.W)));
        CHECK(!PlotDetail::Reserved(B));
        for (const auto& Q:Lots) if (&Q!=&P)
        {
            const float D=PlotDetail::Gap(B,PlotDetail::FBounds(Q));
            if (D<Gap) Gap=D;
        }
    }
    CHECK(Gap>=1.f);
    for (const auto& Pair:Counts) CHECK(Pair[0] && Pair[1]);
    for (int I=0;I<5;++I)
    {
        const auto& R=Roads()[I];
        for (std::size_t J=1;J<R.size();++J) CHECK(Traverse(R[J-1],R[J],true));
        if (I==4) continue;
        const FPoint A=R.front();
        const float T=std::atan2(A.Z/192.5f,A.X/240.f);
        const float C=std::cos(T),S=std::sin(T), L=std::hypot(240*S,192.5f*C);
        const float X=240*C,Z=192.5f*S;
        CHECK(Traverse({X*1.04f,Z*1.04f},A,false));
        for (int Side:{-1,1})
        {
            const float W=I==3 ? 2.f : 3.2f;
            for (float D:{W-.05f,W+.05f})
                CHECK(Walkable(X-Side*D*240*S/L,Z+Side*D*192.5f*C/L)==(D<W));
        }
    }
    // All mapped streets must meet their intended surface. Sample both the
    // centre and the working width so the routes can actually be used.
    int Streets=0;
    for(const auto& R:Roads())
    {
        const bool Main=Streets<2 || Streets==4;
        const bool Cart=Streets==2 || (Streets>=5 && Streets<=9);
        const float Width=Main?1.8f:Cart?1.36f:.62f;
        for(std::size_t J=1;J<R.size();++J)
        {
            FPoint A=R[J-1],B=R[J];
            float X=B.X-A.X,Z=B.Z-A.Z,L=std::hypot(X,Z);
            for(int I=0;I<=int(4*L);++I)
            {
                float T=I/(4*L),U=A.X+X*T,V=A.Z+Z*T;
                auto D=Lanes(U,V);
                CHECK((Main?D.High:Cart?D.Cart:D.Foot)<.001f);
                for(int S:{-1,1}) if(!Walkable(U+S*Width*Z/L,V-S*Width*X/L)) {std::printf("Blocked shoulder %d at %f %f\n",Streets,U,V);return 1;}
            }
        }
        ++Streets;
    }
    int Connected=0;
    for(const auto& House:Lots)
    {
        const PlotDetail::FBounds B(House);
        if(Lanes(B.X-B.S*B.D,B.Z-B.C*B.D).Verge()<=.01f) ++Connected;
    }
    std::printf("%d streets, %d doorstep links, %zu court routes\n",Streets,Connected,CourtWays().size());
    CHECK(Connected==int(Lots.size()));
    for(const auto& R:CourtWays()) for(std::size_t J=1;J<R.size();++J)
    {
        CHECK(Traverse(R[J-1],R[J],false));
        CHECK(Lanes(R[J].X,R[J].Z).Verge()<=-.8f);
    }
    // Keep the ascent fit for a cart, including the last bend at the door.
    const auto& StreetUp=Roads()[4];
    float Grade=0;
    for(std::size_t I=1;I<StreetUp.size();++I)
    {
        const FPoint A=StreetUp[I-1], B=StreetUp[I];
        const float Run=std::hypot(B.X-A.X,B.Z-A.Z);
        const int N=int(std::ceil(Run*4));
        float Last=Surface(A.X,A.Z);
        for (int J=1;J<=N;++J)
        {
            float H=Surface(A.X+(B.X-A.X)*J/N,A.Z+(B.Z-A.Z)*J/N);
            Grade=std::max(Grade,std::abs(H-Last)*N/Run);
            Last=H;
        }
    }
    CHECK(Grade<.16f);
    for(float X:{-24.f,24.f}) for(float Z:{-20.f,20.f})
        CHECK(std::abs(Surface(192+X,48+Z)-KeepLevel)<.02f);
    for(const auto& T:Footway())
    {
        CHECK(Traverse(T.A,T.B,false));
        const float Rise=Height(T.B.X,T.B.Z)-Height(T.A.X,T.A.Z);
        CHECK(Rise>.35f && Rise<1.1f);
    }
    CHECK(Height(-118,364)-Height(-26,240)>6.f);
    CHECK(Height(304,-265)-Height(200,-440)>9.f);
    std::printf("Keep %.1f m above square, steepest grade %.1f%%, %zu stair sections\n",
                KeepLevel-Height(0,0),Grade*100,Footway().size());
    // Count transitions around the complete wall, including the far side of each gate.
    int Openings=0;
    bool Prev=false;
    for (int K=0;K<20000;++K)
    {
        const float T=6.283185307f*K/20000;
        bool Here=Walkable(240*std::cos(T),192.5f*std::sin(T));
        if (Here && !Prev) ++Openings;
        Prev=Here;
    }
    CHECK(Openings==4);
    CHECK(!Walkable(241.59f,0) && Walkable(241.61f,0));
    CHECK(!Walkable(238.41f,0) && Walkable(238.39f,0));
    CHECK(!Walkable(192,48) && !Walkable(177,48) && Walkable(175,48));
    for (auto P:{FPoint{-42,46},FPoint{-70,-48},FPoint{80,-35},FPoint{0,-146}})
        CHECK(!Walkable(P.X,P.Z));
    for (int X=-46;X<=46;++X) for (int Z=-12;Z<=12;++Z)
        CHECK(Street(float(X),float(Z))==0 && Walkable(float(X),float(Z))!=MarketObstacle(float(X),float(Z)));
    CHECK(!Walkable(6,-7) && !Walkable(-40,6.7f) && Walkable(0,0));
    CHECK(!Walkable(-272,190) && Walkable(-272,181));
    CHECK(RiverX(131)==-318 && RiverX(190)==-326);
    CHECK(Walkable(-560,-25) && Walkable(-205,520));
    CHECK(!Walkable(-326,190) && !Walkable(-318,131));
    CHECK(!Walkable(-333,126.9f) && !Walkable(-303,135.1f));
    CHECK(Traverse({-378,131},{-330,131},false) && Traverse({-306,131},{-258,131},false));
    CHECK(WalkHeight(-330,127)==4 && WalkHeight(-306,135)==4);
    CHECK(!Walkable(-329.9f,131) && !Walkable(-306.1f,131));
    std::printf("%zu houses, %.3f m minimum gap, %d entrances, all five walks clear\n",Lots.size(),Gap,Openings);
    return 0;
}
