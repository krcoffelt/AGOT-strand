// What fire and heavy blows do to the scenery, as plain C++17 with no engine types: a thing warms, catches, burns and
// gives way where it stands, or is knocked down, and afterwards it is shown as a different model. tools/battlefield/ruins.py makes those models. The loose pieces are real
// tumbling boxes that come to rest on the ground. Tests/damage_test.cpp runs all of it on its own, and DAMAGE.md says how to join it to the game.
//
//   Add      once for each thing that can be damaged
//   Heat     every frame, for each patch of fire (FFx::Hot)
//   Strike   when something heavy lands on it
//   Join     every frame: the houses that FTownFire has set alight burn here too, and their flames die down as they burn out
//   Step     every frame, then Show for its flames, smoke, embers and dust
//
// It never changes the battle or how men walk: a ruin stands on the same footprint as the thing it was.
#pragma once
#include "StrandHeroes.h"
#include <vector>

namespace Strand
{
class FFx; class FTownFire;

enum class EStuff : uint8_t { House, Thatch, Timber, Goods, Canvas, Hay, Bush, Tree, Count };
// Which model to draw. Razed: knocked down and burnt.
enum class EWreck : uint8_t { Whole, Burnt, Wrecked, Razed, Count };
enum class EBit : uint8_t { Beam, Char, Stone, Slate, Plank, Count };
enum class EDamage : uint8_t { Caught, FellIn, Knocked, BurntOut };

// How each kind of stuff takes fire and blows.
struct FStuff
{
	float Skin;        // kJ to warm a square metre of its surface by one degree: how fast it catches
	float Catch;       // the surface temperature at which it catches, degrees C
	float Grow;        // seconds for a young fire to grow about threefold
	float Lasts;       // seconds it burns at full height. Much shorter than in life, so that it happens within a battle
	float Output;      // MW at full height: how it warms what stands near
	float Tough;       // kJ to knock it down when it is whole
	float Falls;       // the share of its fuel left when it can no longer carry itself
	float Ends;        // the share left when what still stands comes down as well. 0: that stays up
	float Gives;       // seconds it takes to sink when fire brings it down
	int Bits;          // how many pieces come off when it falls
};
extern const std::array<FStuff, size_t(EStuff::Count)> Stuffs;

struct FMake { const char* Name; EStuff Stuff; float HalfX, HalfZ, High; };      // metres at scale 1, on the model's own axes
const std::vector<FMake>& Makes();            // everything that ruins.py makes ruins of
int MakeOf(const char* Name);                        // -1: it cannot be damaged

// How the old model is drawn while it sinks into its ruin: metres down, how wide against its own width, and degrees over towards its own +X.
struct FSinking { float Down = 0, Wide = 1, Lean = 0; };

struct FThing
{
	FVec At; float Yaw = 0, Scale = 1; int Make = 0;      // Yaw in degrees, as Unreal turns it
	bool bHeld = false;                                   // a house of the town: only FTownFire sets it alight
	EWreck Look = EWreck::Whole, Was = EWreck::Whole;
	float Give = 1;                                       // below 1 it is coming down: Was is still drawn as well, as Sinking says
	float Warm = 15, Flame = 0, Fuel = 1, Ember = 0, Hurt = 0;      // degrees C, then 0 to 1. Hurt: 1 is knocked down
	float Char = 0;                                       // 0 to 1: how black it is, for a material that wants to show it before the model changes
	float Taken = 0, Near = 0;                            // kJ a square metre since the last step, and kW a square metre from its burning neighbours
	std::array<float, 4> Owed{};                          // flames, smoke and sparks not yet drawn, and pieces not yet dropped
	bool bAwake = false;
};
struct FBit
{
	struct FTurn { float X = 0, Y = 0, Z = 0, W = 1; };
	EBit Kind; FVec At, Vel, Spin, Half; FTurn Turn; float Still = 0, Age = 0; bool bRest = false, bHot = false;
	FVec Out(const FVec& V) const;                        // from its own axes to the battle's
};
struct FDamageNote { EDamage What; int Thing; FVec At; float Force; };

class FDamage
{
public:
	static constexpr int MostBits = 260;
	int Add(const char* Name, const FVec& At, float Yaw, float Scale = 1);      // its number, or -1
	void Clear();                                         // forgets everything that was added
	void Reset();                                         // a new battle: all whole again
	void Heat(const FVec& At, float Radius, float Flux, float Seconds);         // Flux in kW a square metre at the middle; it falls off towards Radius
	void Strike(const FVec& At, const FVec& Way, float Energy, float Radius);   // Energy in kJ
	void Kindle(int Thing);
	void Join(FTownFire& Town);
	void Step(float Dt) { Step(Dt, Breeze); }
	void Step(float Dt, const FVec& Wind);
	void Show(FFx& Fx, const FVec& Eye, float Dt);

	// The weather, for whoever keeps it to set. Reset leaves it alone. Rain slows fire that spreads by itself, but not what Heat puts on a thing
	FVec Breeze{2.3f, 0, -1.1f};                          // metres a second
	float Rain = 0;                                       // 0 to 1

	std::vector<FThing> Things;
	std::vector<FBit> Bits;
	std::vector<int> Changed;                             // things that look different since the last Step or Strike, or are sinking. Whoever draws them clears this
	std::vector<FDamageNote> Notes;                       // for sound, likewise
	int Burning() const { return Alight; }
	const FStuff& StuffOf(const FThing& T) const { return Stuffs[size_t(Makes()[size_t(T.Make)].Stuff)]; }
	float FlameTall(const FThing& T) const { return (1.2f + .75f * std::sqrt(StuffOf(T).Output)) * std::sqrt(T.Scale); }      // metres
	FSinking Sinking(int Thing) const;
	float Away(const FThing& T, const FVec& P) const;     // from a point to the box that the thing fills

private:
	template <class F> void Around(float X, float Z, float Reach, F&& Do);
	void Wake(int I) { if (!Things[size_t(I)].bAwake) { Things[size_t(I)].bAwake = true; Awake.push_back(I); } }
	void Sort();
	void Become(int I, EWreck Look, EDamage Why, const FVec& Way, float Force);
	void Scatter(const FThing& T, int Count, const FVec& Way, float Force);      // Force 0: they only drop
	void Spread(const FVec& Wind);
	void Tumble(FBit& B, float Dt);
	float Roll(float A, float B) { return A + (B - A) * Rand.Next(); }
	static constexpr float Cell = 24.f;
	struct FCell { int X, Z, First, Count; };
	std::vector<FCell> Cells; std::vector<int> Sorted, Awake; bool bSorted = true; float Largest = 0;
	std::vector<int> Homes; std::vector<std::array<float, 2>> Heights;      // the thing for each house of FTownFire, and its roof as it was
	float NextSpread = 0, OwedTumble = 0; int Alight = 0; FRandom Rand{2207};
};
}
