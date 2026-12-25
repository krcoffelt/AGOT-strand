// Shows the weather that Core/StrandWeather works out: falling rain, a sun that dims behind the cloud, haze, the sound of rain and gusts, and the wind that
// grass, flags and the wet ground read from the material collection MPC_Weather (Content/Python/strand_weather.py). WEATHER.md lists the lines that hook it in.
// Console: Strand.Weather 0 as the battle's seed has it, 1 fair, 2 rain on wet ground, 3 storm. Strand.Rain scales how many drops are drawn, 0 for none.
#pragma once
#include "CoreMinimal.h"
#include "Core/StrandWeather.h"

class AActor;
class UAudioComponent;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;
class USkyLightComponent;

class FStrandWeather
{
public:
	void Open(AActor* InOwner, TArray<TObjectPtr<UObject>>& Keep);      // once, after the lights and the town are there
	void Muster(uint32 InSeed);                                         // for each new battle
	void Before(Strand::FBattle& Battle, float Dt);                     // before Battle.Step
	void Frame(const Strand::FBattle& Battle, const Strand::FDragon& Pale, const Strand::FDragon& Rust, const FVector& Eye, float Loud, float Dt);      // before Effects.Frame
	void Hold(bool bHeld);                                              // silent while the game is paused
	float Haze() const;                                                 // how much thicker the ground fog is than in fair weather
	Strand::FWeather Air;                                               // for whoever wants to know the wind
	float HazeShown = 1.f;                                              // what the fog was last set to; AStrandBattle::ClearFog keeps it

private:
	static constexpr int32 Drops = 6000;
	void Light();
	AActor* Owner = nullptr; uint32 Seed = 1; int32 Shown = 0;
	UInstancedStaticMeshComponent* Rain = nullptr; UMaterialInstanceDynamic* RainSkin = nullptr; UMaterialParameterCollection* Shared = nullptr;
	UDirectionalLightComponent* Sun = nullptr; USkyLightComponent* Sky = nullptr; float SunMade = 0.f, SkyMade = 0.f, Dimmed = 0.f;
	UAudioComponent *Patter = nullptr, *Gusts = nullptr; float PatterLoud = 0.f, GustLoud = 0.f;
	FVector Fallen = FVector::ZeroVector; double Flutter = 0.; bool bHeldNow = false;
};
