#pragma once

#include "StrandPlanGround.h"
#include "StrandPlanPlots.h"

namespace Strand::Plan
{
namespace WalkDetail
{
inline bool Deck(float X,float Z)
{
    return std::abs(Z-131.f)<=4.f && ((X>=-378.f && X<=-330.f) || (X>=-306.f && X<=-258.f));
}

struct FOpening
{
    FPoint Center, Tangent;
    float Half;

    FOpening(FPoint Anchor,float Width) : Half(Width)
    {
        const float Angle=std::atan2(Anchor.Z/192.5f,Anchor.X/240.f);
        const float S=std::sin(Angle), C=std::cos(Angle);
        Center={240*C,192.5f*S};
        const float L=std::hypot(240*S,192.5f*C);
        Tangent={-240*S/L,192.5f*C/L};
    }
};

inline bool WallBlocks(float X,float Z)
{
    const float U=X/240.f,V=Z/192.5f;
    const float R=std::sqrt(U*U+V*V);
    if (std::abs(R-1.f)>.01f) return false;
    // Convert the radial error to metres along the ellipse normal.
    if (std::abs(R-1.f)*R > 1.6f*std::hypot(U/240.f,V/192.5f)) return false;
    static const FOpening Gates[]={
        {Roads()[0].front(),3.2f},{Roads()[1].front(),3.2f},
        {Roads()[2].front(),3.2f},{Roads()[3].front(),2.f}
    };
    for (const auto& G:Gates)
    {
        const float DX=X-G.Center.X,DZ=Z-G.Center.Z;
        // The same tangent coordinate occurs on the opposite wall.
        if (DX*DX+DZ*DZ<25.f && std::abs(DX*G.Tangent.X+DZ*G.Tangent.Z)<=G.Half) return false;
    }
    return true;
}

inline const std::vector<PlotDetail::FBounds>& Houses()
{
    static const auto Bounds=[] {
        std::vector<PlotDetail::FBounds> Result;
        for (const auto& P:Plots()) Result.emplace_back(P);
        return Result;
    }();
    return Bounds;
}
}

// Cut small level plots into the keep hill. Blend the bank back into the
// slope outside the walls of each house, on the same surface as the walker.
inline float Surface(float X,float Z)
{
    const float Natural=Height(X,Z);
    if (std::abs(X)>232 || std::abs(Z)>184) return Natural;
    float Weight=0.f,Delta=0.f;
    for (const auto& H:WalkDetail::Houses())
    {
        const float DX=X-H.X,DZ=Z-H.Z;
        if(std::abs(DX)>10 || std::abs(DZ)>10) continue;
        const float A=std::abs(DX*H.C-DZ*H.S)-H.W, B=std::abs(DX*H.S+DZ*H.C)-H.D;
        const float D=A>B?A:B;
        if(D<2.65f) { const float W=Landform::Ease(2.65f,-.2f,D); Weight+=W; Delta+=(Height(H.X,H.Z)-Natural)*W; }
    }
    return Natural+Delta/std::max(1.f,Weight);
}

struct FFlight { FPoint A,B; };
inline const std::vector<FFlight>& Footway()
{
    static const std::vector<FFlight> Steps=[]{
        const FPoint P[]={{91,12.4f},{108.5f,17.25f},{126.5f,29.4f},{138.4f,38.1f}};
        std::vector<FFlight> Result;
        for(int I=0;I<3;++I)
        {
            FPoint A=P[I],B=P[I+1]; int N=I==0?3:I==1?4:3;
            auto At=[&](int J){ return FPoint{A.X+(B.X-A.X)*J/N,A.Z+(B.Z-A.Z)*J/N}; };
            for(int J=0;J<N;++J) Result.push_back({At(J),At(J+1)});
        }
        return Result;
    }();
    return Steps;
}

inline float WalkHeight(float X,float Z)
{
    if(X>=90 && X<=140 && Z>10 && Z<40) for(const auto& F:Footway())
    {
        const float DX=F.B.X-F.A.X,DZ=F.B.Z-F.A.Z,L=DX*DX+DZ*DZ;
        const float Along=((X-F.A.X)*DX+(Z-F.A.Z)*DZ)/L;
        if(Along>=0 && Along<=1 && PlotDetail::SegmentSq(X,Z,F.A,F.B)<.98f)
            return .135f+Landform::Blend(Height(F.A.X,F.A.Z),Height(F.B.X,F.B.Z),Along);
    }
    return WalkDetail::Deck(X,Z) ? 4.f : Surface(X,Z);
}

inline bool Walkable(float X,float Z)
{
    if (WalkHeight(X,Z)<-.65f || WalkDetail::WallBlocks(X,Z)) return false;
    if (std::abs(X+272)<5.5f && std::abs(Z-190)<5.5f) return false;
    if (std::abs(X)>240 || std::abs(Z)>192.5f) return true;
    if (MarketObstacle(X,Z)) return false;
    if ((std::abs(X+42)<4 && std::abs(Z-46)<4) ||
        (std::abs(X+70)<5 && std::abs(Z+48)<5) ||
        (std::abs(X-80)<5 && std::abs(Z+35)<5) ||
        (std::abs(X)<6 && std::abs(Z+146)<6)) return false;
    if ((X-192)*(X-192)+(Z-48)*(Z-48)<=16*16) return false;
    for (const auto& H:WalkDetail::Houses())
    {
        const float DX=X-H.X,DZ=Z-H.Z;
        if (std::abs(DX)>H.W+H.D || std::abs(DZ)>H.W+H.D) continue;
        if (std::abs(DX*H.C-DZ*H.S)<=H.W && std::abs(DX*H.S+DZ*H.C)<=H.D) return false;
    }
    return true;
}
}
