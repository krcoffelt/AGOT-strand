// The physics of a dragon's breath, as plain C++17 with no engine types. It knows nothing of the battle: StrandFx gives it the jaws, the aim and the
// ground, and turns what it works out into cards. All lengths are metres, times seconds, temperatures kelvin.
//
// A dragon breathes, it does not pump: for as long as it is asked for fire it throws one breath after another. Each swells, wavers, dies away and is
// followed by a pause to draw air, and no two are equally long or strong. Force is how hard it is blowing at this moment.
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
	float Spread = 0.13f;          // how much half the breath's width grows with each metre at first. The wider it is, the slower
	float Fray = 0.035f;           // how far the fuel scatters from the aim, radians
	float ShortBreath = 1.1f, LongBreath = 1.8f;      // seconds
	float WeakBreath = 0.7f, StrongBreath = 1.15f;    // Force at its height
	float ShortPause = 0.3f, LongPause = 0.6f;        // seconds to draw air
	float Swell = 0.13f;           // seconds until a breath is at its height: it bursts out, and then runs down
	float Kindling = 0.35f;        // so long before the next breath the throat begins to glow
	float Closing = 0.25f;         // cut short, a breath dies away in this time
	float Lead = 0.26f;            // the farthest the throw turns away from the target to allow for movement and fall, radians. In a harder turn the fire trails behind
	// How much of the dragon's own turning the fuel in the air still follows: 0 is a true stream, which a hard turn leaves 70 m behind at full reach, 1 a stiff
	// rod. The rules burn men where the breath points at this moment (FDragon::Hit), so most of it follows. If they come to burn where the fire lands, lower this.
	float Hold = 0.8f;
	float Shed = 80.f;             // clouds of gas torn off in a second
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
	float Force = 0;                       // how hard it blows: 0 between two breaths, about 1 at the height of one
	float Throat = 0;                      // 0 to 1: fire gathering behind the teeth before the next breath
	float Blown = 0;                       // seconds since this breath began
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
	void Lungs(bool bBreathing, float Dt);
	void Spit(const FVec& Mouth, const FVec& MouthVel, const FVec& Way, float Late, const FFlameWorld& World);
	void MoveFuel(FPuff& P, const FFlameWorld& World, float Dt);
	void MoveGas(FPuff& P, const FFlameWorld& World, float Dt);
	void Strike(FPuff& P, const FVec& Normal);
	FPuff* Cloud(const FVec& At, const FVec& Vel, float Radius, float Richness);
	float Between(float A, float B) { return A + (B - A) * Rand.Next(); }
	FVec Ball();
	FRandom Rand{90210}, Lung{4177};
	FVec WasMouth, WasVel; float Valve = 0, Length = 0, Pause = 0, Strength = 0, Phase = 0, Owed = 0, OwedGas = 0, Clock = 0, SinceTouch = 9; size_t NextFuel = 0; bool bWasOpen = false;
};
}
