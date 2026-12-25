#include "StrandTour.h"
#include "StrandMelee.h"
#include "StrandFx.h"
#include <cstdio>
using namespace Strand;

int main()
{
    FBattle B(948);
    FDragon A(0), R(1);
    int Total=0, Small=999, Large=0;
    for (const auto& C : B.Companies)
    {
        Total+=C.Roster;
        Small=std::min(Small,C.Roster);
        Large=std::max(Large,C.Roster);
    }
    std::printf("%d soldiers, companies from %d to %d\n",Total,Small,Large);
    if (Total!=B.Count || Small==Large) return 1;
    EnterMelee(B,nullptr,A,R,3);
    FTourPass Pass;
    const int Before=A.FireKills;
    int Contact=0, Bursts=0;
    const float Dt=1.f/30;
    FFx Fx;
    const FDragon* Pair[]={&A,&R};
    for (int I=0; I<45*30; ++I)
    {
        B.Step(Dt);
        B.Events.clear();
        float Yaw=0, Pitch=0;
        const bool Fire=Pass.Guide(B,A,Dt,Yaw,Pitch);
        if (Fire && !A.bBreathing) ++Bursts;
        A.Fly(B,Dt,Yaw,Pitch+.1f,.37f,Fire,true);
        R.Pilot(B,Dt,A,true);
        if (!A.bScorching) continue;
        if (Contact++ % 10) continue;
        for (auto& Row : Fx.New) Row.clear();
        Fx.Step(B,Pair,A.Pos,A.Aim,Dt);
        bool Mouth=false, Impact=false;
        for (const auto& Row : Fx.New) for (const auto& C : Row)
        {
            if (C.Look!=ELook::Burst || C.Tint!=0.f) continue;
            Mouth|=(C.At-A.Mouth()).Length()<.01f;
            Impact|=(C.At-A.Hit).Length()<.01f;
        }
        if (!Mouth || !Impact) return 2;
    }
    std::printf("45 seconds, %d fire starts, %d frames on ground, %d fire kills\n",Bursts,Contact,A.FireKills-Before);
    return (Contact>10 && A.FireKills>Before) ? 0 : 3;
}
