#pragma once
#include "StrandHeroes.h"

namespace Strand
{
// Unattended rider only. Fly through a company, extend beyond it far
// enough to turn, then choose a new line. Aim at a living soldier even
// when the company centre has become an empty patch in the melee.
struct FTourPass
{
    int Target = -1;
    float Exit = 0.f, Course = 0.f, Chase = 0.f;
    bool Guide(const FBattle& B, FDragon& D, float Dt, float& Yaw, float& Pitch)
    {
        Exit -= Dt;
        Chase += Dt;
        if (Target>=0)
        {
            const float Range=std::hypot(B.X[Target]-D.Pos.X,B.Z[Target]-D.Pos.Z);
            if (Range<24.f || Chase>12.f)
            {
                Target=-1;
                Course=D.Yaw;
                Exit=3.8f;
            }
            else if (B.Out[Target] || B.Dead[Target]>0.f) Target=-1;
        }
        if (Target<0 && Exit<=0.f)
        {
            const FVec Nose=Heading(D.Yaw,0);
            float Best=-1.e8f;
            for (int I=0; I<B.Count; ++I)
            {
                if (B.Side[I]==D.Side || B.Out[I] || B.Dead[I]>0.f) continue;
                const FVec Delta{B.X[I]-D.Pos.X,0,B.Z[I]-D.Pos.Z};
                const float Range=Delta.Length();
                if (Range<26.f) continue;
                const float Ahead=Nose.Dot(Delta)*(1.f/Range);
                const float Score=85.f*Ahead-std::abs(Range-128.f)*.52f
                    - .23f*std::abs(B.Z[I]) + .08f*B.Companies[B.Company[I]].Alive;
                if (Score>Best) { Best=Score; Target=I; }
            }
            Chase=0.f;
        }
        if (Target<0) { Yaw=Course; Pitch=.045f; return false; }
        const FVec Point{B.X[Target],B.Y[Target],B.Z[Target]};
        const FVec To=Point-D.Pos;
        const float Flat=std::hypot(To.X,To.Z);
        Yaw=std::atan2(To.X,To.Z);
        Pitch=std::clamp(std::atan2(To.Y+24.f,Flat),-.45f,.17f)-.1f;
        FVec Jet=Point-D.Mouth();
        if (Jet.Length()>90.f || Jet.Unit().Dot(Heading(D.Yaw,D.Pitch))<.58f) return false;
        Jet.Y+=.0016f*Jet.Dot(Jet);
        D.Aim=Jet.Unit();
        return true;
    }
};
}
