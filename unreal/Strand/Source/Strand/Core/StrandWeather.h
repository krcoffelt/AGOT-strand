// One weather for the whole battle, as plain C++17 with no engine types: a wind that turns, gusts and can break into rain, how wet the ground
// has become, what walls and streets do to the wind, and the air that a dragon's wings throw at the ground. WEATHER.md says how it is joined
// to the game, and Tests/weather_test.cpp runs all of it on its own.
//
//   Reset    a new battle: which weather, and from which seed. The same seed gives the same weather at any frame rate
//   Survey   once for each layout of the town: how the wind runs round its walls and houses
//   Step     every frame, with the battle's own clock, then Beat for each dragon
//   At       the wind at any place, for whoever needs it
//   Blow     after FFx::Step: turns the smoke, dust, embers and mist born in this frame to the wind where they are, and adds the splashes of rain
//   Carry    before FBattle::Step: the drift of the arrows
//
// Kyle's brief is section 5 of outputs/Tumbleton/Combat-Weather-and-Dragon-Gameplay-Prompt.md.
#pragma once
#include "StrandHeroes.h"
#include <array>
#include <type_traits>
#include <utility>
#include <vector>

namespace Strand
{
class FFx;

// Story: begins fair, and may turn to rain. The others start as they are named and stay so, for tests.
enum class EWeather : uint8_t { Story, Dry, Wet, Storm, Count };

// The wind that the effects were made for. StrandFx has it written into its cards, so Blow only adds what is different.
constexpr FVec MadeFor{2.3f, 0, -1.1f};

// What the sky does at one moment. Speeds are metres a second at 10 m above open ground.
struct FSky
{
	float Speed = 2.55f, Gust = 0.2f;       // Gust: how far the wind swings about its mean, as a share of it
	float Toward = 2.0169f;                 // the way the wind blows, as a heading: 0 along +z, a quarter turn along +x
	float Cover = 0.25f, Rain = 0;          // cloud, and how hard it rains, 0 to 1
	float Soak = 0;                         // how wet open ground is, 0 to 1. It fills in a minute or two of rain and takes several minutes to dry
	double Travel = 0;                      // how far the air has gone since the battle began, metres: gusts ride on it, so that they never jump
};

class FWeather
{
public:
	FWeather() { Reset(1u); }
	void Reset(uint32_t InSeed, EWeather InKind = EWeather::Story);
	void Survey();                                            // reads Town::Blocks. About 0.1 s, so do it while loading
	void Step(float Time);
	void Beat(const FDragon& Dragon, int Which, float Dt);    // a wing that beats, or a body that passes, low over the ground

	FSky Now;
	const FVec& Steady() const { return Mean; }               // the wind without its gusts, over open ground
	FVec At(const FVec& P) const;                             // with gusts, shelter, streets and dragons
	float Gust(float X, float Z) const;                       // -1 to 1. Content/Python/strand_weather.py works out the same for grass and flags
	float Shelter(const FVec& P) const;                       // 0 in the open, 1 close behind a wall
	float Wetness(const FVec& P) const;                       // how wet the ground is there, with what the river has done left out
	float Grip() const { return 1.f - 0.28f * Now.Soak; }     // of a boot that has to stop
	FVec Drift(float Seconds) const { return Mean * (0.5f * Drag * Seconds * Seconds); }      // how far the wind carries an arrow in that time

	void Carry(FBattle& Battle, float Dt) const;
	void Blow(FFx& Fx, const FBattle& Battle, const FVec& Eye, float Dt);
	template <class T> void Tell(T& Fire) const;              // hands wind and rain to FFx or FDamage, if it has a place for them

	bool Raining() const { return Now.Rain > 0.01f; }
	EWeather Kind() const { return Is; }
	float Front() const { return Turn; }                      // when the wind shifts, seconds into the battle
	bool Breaks() const { return bBreaks; }                   // whether rain comes with it

	static constexpr float Drag = 0.035f;                     // how much of the wind an arrow takes up in a second
	static constexpr int Cell = 2, NX = int(2 * Town::ReachX) / Cell, NZ = int(Town::FarZ - Town::NearZ) / Cell, Ways = 16;
	static constexpr int MostWakes = 10;

private:
	struct FWake { FVec At, Ahead; float Birth = -99, Power = 0; };
	FSky Sky(float T) const;
	float Next(); float Between(float A, float B) { return A + (B - A) * Next(); }
	bool Inside(float X, float Z, float& I, float& J) const;
	float Lee(int I, int J, float Way) const;
	FVec Wash(const FVec& P) const;

	EWeather Is = EWeather::Story; uint32_t Dice = 1; std::array<float, 6> Phase{};
	float Turn = 0, Veer = 0, Peak = 0, Lasts = 0; bool bBreaks = false;
	static constexpr float Tick = 0.25f; int Ticks = 0; FSky Was, Will; float Clock = 0;      // the sky is worked out four times a second and drawn in between
	FVec Mean, Ahead{0, 0, 1}, Across{1, 0, 0};
	// the wind round the town for a wind of 1 along x and along z, and for each of 16 ways the height below which the air is sheltered
	struct FFlow { float XX = 1, XZ = 0, ZX = 0, ZZ = 1; };
	std::vector<FFlow> Flow; std::vector<uint8_t> Shade; std::vector<uint8_t> Solid;
	std::array<FWake, MostWakes> Wakes; int NextWake = 0; std::array<float, 2> WasFlap{}, Owed{}; float OwedDrops = 0;
};

namespace WeatherDetail
{
template <class T, class = void> struct THasAir : std::false_type {}; template <class T> struct THasAir<T, std::void_t<decltype(std::declval<T&>().Air = FVec{})>> : std::true_type {};
template <class T, class = void> struct THasBreeze : std::false_type {}; template <class T> struct THasBreeze<T, std::void_t<decltype(std::declval<T&>().Breeze = FVec{})>> : std::true_type {};
template <class T, class = void> struct THasRain : std::false_type {}; template <class T> struct THasRain<T, std::void_t<decltype(std::declval<T&>().Rain = 0.f)>> : std::true_type {};
}
template <class T> void FWeather::Tell(T& Fire) const
{
	if constexpr (WeatherDetail::THasAir<T>::value) Fire.Air = Mean;
	if constexpr (WeatherDetail::THasBreeze<T>::value) Fire.Breeze = Mean;
	if constexpr (WeatherDetail::THasRain<T>::value) Fire.Rain = Now.Rain;
}
}
