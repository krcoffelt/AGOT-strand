// The demo rider's flight for unattended pictures: fire on the enemy line, up through the cloud,
// past the castle within the scorpions' reach, then down on open ground.
#pragma once
#include "StrandClaws.h"

namespace Strand
{
struct FTourRide
{
	int Leg = 0; float Clock = 0, Ask = 0;
	// Works out what the rider presses this frame. bAir: the dragon flies, so it can be told to land.
	void Step(const FDragon& D, bool bAir, float Dt, float& WantYaw, float& WantPitch, bool& bRun, bool& bFire, bool& bLand)
	{
		static constexpr float Way[5][3] = {{70.f, 48.f, 110.f}, {-60.f, 330.f, 420.f}, {-90.f, 200.f, 640.f}, {-330.f, 120.f, 480.f}, {-330.f, 45.f, 120.f}};
		Clock += Dt; Ask -= Dt; bLand = false; bRun = Leg == 1 || Leg == 2; bFire = Leg == 0;
		const FVec To = FVec{Way[Leg][0], Way[Leg][1], Way[Leg][2]} - D.Pos; const float Far = std::hypot(To.X, To.Z);
		WantYaw = std::atan2(To.X, To.Z); WantPitch = std::clamp(std::atan2(To.Y, Far), -.5f, .62f);
		if (!bAir) { WantYaw = D.Yaw; WantPitch = -.05f; bRun = bFire = false; return; }
		if (Leg < 4 && Far < 55.f) ++Leg;
		if (Leg == 4 && Ask <= 0.f && D.Pos.Y - HeightAt(D.Pos.X, D.Pos.Z) < 80.f) { bLand = true; Ask = .5f; }
	}
};
}
