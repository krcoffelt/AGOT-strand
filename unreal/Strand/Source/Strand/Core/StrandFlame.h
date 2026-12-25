// The physics of a dragon's breath, as plain C++17 with no engine types. It knows nothing of the battle: StrandFx gives it the jaws, the aim and the
// ground, and turns what it works out into cards. All lengths are metres, times seconds, temperatures kelvin.
//
// Two things leave the jaws. Burning fuel flies like the stream of a flamethrower: it keeps the speed of the dragon that threw it, falls, and is
// slowed by the air. Hot gas is torn off that stream: it draws in cold air, which first feeds the fire and then cools it, so it slows, swells, rises
// and ends as smoke. Fuel that strikes something splashes: part of it stays and burns there, the rest rolls away along the surface.
#pragma once
#include "StrandHeroes.h"
#include <array>
#include <functional>
#include <vector>

namespace Strand
{
// Heat on a surface: a round patch, and what lands on each square metre at its middle, in kW. A jet gives 100 to 250, burning ground 30 to 60.
struct FHotSpot { FVec At; float Radius = 0, Flux = 0; };

struct FFlameWorld
{
	std::function<float(float X, float Z)> Ground;      // ground or water, whichever is higher
	// the first wall or roof between two points: how far along it is, 0 to 1, and which way it faces. May be empty.
	std::function<bool(const FVec& From, const FVec& To, float& Enter, FVec& Normal)> Solid;
	FVec Wind;
};
// Every number to tune
struct FFlameTuning
{
	float Speed = 130.f;           // of the fuel as it leaves the jaws, on top of the dragon's own
	float Carry = 350.f;           // the air takes 63 percent of its speed over this distance
	float BurnTime = 1.3f;         // fuel that meets nothing is used up after this long
	float Spread = 0.05f;          // how much half the stream's width grows with each metre
	float Opening = 0.10f;         // the throat needs this long to open and to close
	float Lead = 0.26f;            // the farthest the throw turns away from the target to allow for movement and fall, radians. In a harder turn the fire trails behind
	// How much of the dragon's own turning the fuel in the air still follows: 0 is a true stream, which a hard turn leaves 70 m behind at full reach, 1 a stiff
	// rod. The rules burn men where the breath points at this moment (FDragon::Hit), so most of it follows. If they come to burn where the fire lands, lower this.
	float Hold = 0.8f;
	float Shed = 60.f;             // clouds of gas torn off in a second
	float Entrain = 0.045f;        // how fast a cloud's edge eats into the air, as a part of its speed
	float Stir = 0.14f;            // and as a part of the speed at which its own heat would lift it: fire stirs itself
	float FlameHeat = 1350.f;      // above the air, where vapour burns
	float SmokeHeat = 420.f;       // above the air. Colder than this it no longer glows
	float FuelTemperature = 1650.f;
};

struct FPuff
{
	FVec At, Vel, Off;             // Off: the way out of the surface it last touched
	float Age = 0, Radius = 1, Seed = 0;
	float Mass = 0, Vapour = 0, Rich = 0;      // of gas: kilograms, how many kilograms of air it can still burn, and could at first
	float Above = 0;               // kelvin above the air
	float Spent = 0;               // 0 fresh to 1 burnt out. Never goes back
	bool bOn = false, bTouching = false;
};
struct FFlameTouch { FVec At, Normal, Vel; };      // fuel struck here

class FFlame
{
public:
	static constexpr size_t Fuel = 96, Gas = 120, Count = Fuel + Gas;      // the first Fuel places are the stream, the others the clouds around it
	std::array<FPuff, Count> Puffs;
	std::vector<FFlameTouch> Touches;      // this step
	std::vector<FPuff> Smoke;              // clouds that stopped glowing in this step
	FVec Land; bool bLanding = false;      // where the fuel comes down, smoothed, and whether any has in the last moment
	bool bAlive = false;                   // something still burns in the air
	float Flight = 0.5f;                   // seconds from the jaws to the target, as solved for the last shot
	FFlameTuning Tuning;

	void Reset();
	// One frame. Target is where the dragon means the fire to go, TargetVel how that spot moves as the dragon flies, and Swing how fast
	// the aim turns, in lengths of the aim each second. The throw allows for fall, drag and all of these.
	void Step(const FFlameWorld& World, const FVec& Mouth, const FVec& MouthVel, const FVec& Target, const FVec& TargetVel, const FVec& Swing, bool bBreathing, float Dt);
	// adds the patches where the fire lies against something, merged to a few
	void Heat(std::vector<FHotSpot>& Out) const;
	static void Merge(std::vector<FHotSpot>& Spots, const FHotSpot& One, float Near);

private:
	FVec Throw(const FVec& Mouth, const FVec& MouthVel, const FVec& Target, const FVec& TargetVel);
	void Spit(const FVec& Mouth, const FVec& MouthVel, const FVec& Way, float Late, const FFlameWorld& World);
	void MoveFuel(FPuff& P, const FFlameWorld& World, float Dt);
	void MoveGas(FPuff& P, const FFlameWorld& World, float Dt);
	void Strike(FPuff& P, const FVec& Normal);
	FPuff* Cloud(const FVec& At, const FVec& Vel, float Radius, float Richness);
	float Between(float A, float B) { return A + (B - A) * Rand.Next(); }
	FVec Ball();
	FRandom Rand{90210};
	FVec WasMouth, WasVel; float Valve = 0, Owed = 0, OwedGas = 0, Clock = 0, SinceTouch = 9; size_t NextFuel = 0; bool bWasOpen = false;
};
}
