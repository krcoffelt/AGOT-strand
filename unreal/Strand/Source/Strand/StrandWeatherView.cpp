#include "StrandWeatherView.h"
#include "StrandAssets.h"
#include "Core/StrandCloud.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Sound/SoundWave.h"

using namespace Strand;

DEFINE_LOG_CATEGORY_STATIC(LogStrandWeather, Log, All);

namespace
{
TAutoConsoleVariable<int32> CVarWeather(TEXT("Strand.Weather"), 0, TEXT("0 as the battle's seed has it, 1 fair and dry, 2 rain on wet ground, 3 storm. Takes effect at once."));
TAutoConsoleVariable<float> CVarRain(TEXT("Strand.Rain"), 1.f, TEXT("How many raindrops are drawn. 0 none, 1 as made. It does not change the weather."));
constexpr float Terminal = 8.6f;      // metres a second, of a middling drop

int32 Asked() { return FMath::Clamp(CVarWeather.GetValueOnGameThread(), 0, int32(EWeather::Count) - 1); }

// One upright card. Its material sets it anywhere round the eye.
UStaticMesh* DropMesh(UObject* Outer, UMaterialInterface* Material)
{
	TArray<TArray<FStrandVertex>> V; TArray<TArray<uint32>> I; TArray<FStrandVertex>& Out = V.AddDefaulted_GetRef();
	for (int32 K = 0; K < 4; ++K) { FStrandVertex Q{}; Q.UV = FVector2f(K & 1, K >> 1); Q.P = FVector3f(Q.UV.X - 0.5f, 0.f, Q.UV.Y - 0.5f); Q.N = FVector3f(0, 1, 0); Q.Shade = 1.f; Out.Add(Q); }
	I.Add({0, 2, 1, 1, 2, 3});
	UStaticMesh* M = StrandAssets::BuildMesh(Outer, V, I, Material); if (!M) return nullptr;
	const FVector Field(HalfW * 110.f, HalfD * 130.f, 100000.f); M->SetPositiveBoundsExtension(Field); M->SetNegativeBoundsExtension(Field); M->CalculateExtendedBounds(); return M;
}
}

void FStrandWeather::Open(AActor* InOwner, TArray<TObjectPtr<UObject>>& Keep)
{
	Owner = InOwner; Air.Survey();
	TArray<UDirectionalLightComponent*> Suns; Owner->GetComponents(Suns);
	for (UDirectionalLightComponent* L : Suns) if (L->CastShadows && !Sun) Sun = L;      // the other one is the light thrown back by the river
	Sky = Owner->FindComponentByClass<USkyLightComponent>(); if (Sun) SunMade = Sun->Intensity; if (Sky) SkyMade = Sky->Intensity;

	Shared = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Strand/Weather/MPC_Weather.MPC_Weather"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Shared) Keep.Add(Shared);
	UMaterialInterface* const Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Strand/Weather/M_Rain.M_Rain"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Shared || !Look) UE_LOG(LogStrandWeather, Warning, TEXT("The rain's materials are missing. Open the project in the editor once to make them."));
	if (Look)
	{
		RainSkin = UMaterialInstanceDynamic::Create(Look, Owner); Keep.Add(RainSkin); UStaticMesh* const Mesh = DropMesh(Owner, RainSkin);
		if (Mesh)
		{
			Keep.Add(Mesh); UInstancedStaticMeshComponent* C = Rain = NewObject<UInstancedStaticMeshComponent>(Owner); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Owner->GetRootComponent()); C->SetStaticMesh(Mesh); C->SetMaterial(0, RainSkin);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetGenerateOverlapEvents(false); C->SetAffectDynamicIndirectLighting(false); C->SetAffectDistanceFieldLighting(false); C->bReceivesDecals = false; C->SetTranslucentSortPriority(20);
			// where each drop is in its box, which box it falls in, how hard it must rain for it to fall, and its shade. Nothing is sent again after this
			C->SetNumCustomDataFloats(6); TArray<FTransform> At; At.Init(FTransform::Identity, Drops); C->AddInstances(At, false, true); FRandomStream R(20261225);
			for (int32 I = 0; I < Drops; ++I) { const float D[6] = {R.FRand(), R.FRand(), R.FRand(), I % 10 < 7 ? 0.f : 1.f, R.FRand(), R.FRand()}; C->SetCustomData(I, MakeArrayView(D, 6), I == Drops - 1); }
			C->SetVisibility(false); C->RegisterComponent();
		}
	}
	const auto Bed = [&](const TCHAR* Name) -> UAudioComponent*
	{
		USoundWave* const W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Strand/Sound/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!W) { UE_LOG(LogStrandWeather, Warning, TEXT("The sound %s is missing."), Name); return nullptr; }
		W->bLooping = true; W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; Keep.Add(W);
		UAudioComponent* C = NewObject<UAudioComponent>(Owner); C->bAutoActivate = false; C->bAutoDestroy = false; C->bStopWhenOwnerDestroyed = true; C->bAllowSpatialization = false; C->SetupAttachment(Owner->GetRootComponent()); C->RegisterComponent(); Keep.Add(C); C->SetSound(W); C->SetVolumeMultiplier(0.f); C->Play(W->Duration * 0.37f); return C;
	};
	Patter = Bed(TEXT("rain")); Gusts = Bed(TEXT("wind"));
}
void FStrandWeather::Muster(uint32 InSeed) { Seed = InSeed; Shown = Asked(); Air.Reset(Seed, EWeather(Shown)); Fallen = FVector::ZeroVector; Flutter = 0.; }
void FStrandWeather::Before(FBattle& Battle, float Dt) { Air.Step(Battle.Time); Air.Carry(Battle, Dt); }
void FStrandWeather::Hold(bool bHeld) { if (bHeld == bHeldNow) return; bHeldNow = bHeld; for (UAudioComponent* C : {Patter, Gusts}) if (C) C->SetPaused(bHeld); }
float FStrandWeather::Haze() const { return 1.f + 0.5f * FMath::Max(0.f, Air.Now.Cover - 0.3f) + 1.3f * Air.Now.Rain; }

// Cloud takes most of the sun and little of the sky. Fair weather leaves the light as it was made.
void FStrandWeather::Light()
{
	const float Dim = FMath::SmoothStep(0.33f, 1.f, Air.Now.Cover); if (FMath::Abs(Dim - Dimmed) < 0.004f && (Dim > 0.f || Dimmed == 0.f)) return; Dimmed = Dim;
	if (Sun) Sun->SetIntensity(SunMade * (1.f - 0.8f * Dim)); if (Sky) Sky->SetIntensity(SkyMade * (1.f - 0.22f * Dim));
}
void FStrandWeather::Frame(const FBattle& Battle, const FDragon& Pale, const FDragon& Rust, const FVector& Eye, float Loud, float Dt)
{
	if (!Owner) return;
	if (const int32 Want = Asked(); Want != Shown) { Shown = Want; Air.Reset(Seed, EWeather(Want)); }
	Air.Step(Battle.Time); Air.Beat(Pale, 0, Dt); Air.Beat(Rust, 1, Dt); Light();
	const FSky& Now = Air.Now; const FVec Spot{float(Eye.X) * 0.01f, float(Eye.Z) * 0.01f, float(Eye.Y) * 0.01f}, Here = Air.At(Spot); const float Speed = FMath::Sqrt(Here.X * Here.X + Here.Z * Here.Z);

	Flutter += Dt * FMath::Sqrt(double(Now.Speed) / 2.55);      // flags beat faster in a stronger wind. Added up, so that a change of wind never makes them jump
	if (UMaterialParameterCollectionInstance* P = Shared && Owner->GetWorld() ? Owner->GetWorld()->GetParameterCollectionInstance(Shared) : nullptr)
	{
		P->SetVectorParameterValue(TEXT("Wind"), FLinearColor(FMath::Sin(Now.Toward), FMath::Cos(Now.Toward), Now.Speed, Now.Gust));      // the battle's x and z are Unreal's x and y
		P->SetScalarParameterValue(TEXT("Travel"), float(FMath::Fmod(Now.Travel, 2000. * UE_DOUBLE_PI))); P->SetScalarParameterValue(TEXT("Flutter"), float(Flutter)); P->SetScalarParameterValue(TEXT("Soak"), Now.Soak); P->SetScalarParameterValue(TEXT("Rain"), Now.Rain);
	}
	const float Under = 1.f - FMath::SmoothStep(CloudBase, CloudBase + 90.f, Spot.Y);      // no rain above the cloud it falls from
	if (Rain)
	{
		const float Share = Under * Now.Rain * FMath::Clamp(CVarRain.GetValueOnGameThread(), 0.f, 1.f); const bool bShow = Share > 0.01f; if (Rain->IsVisible() != bShow) Rain->SetVisibility(bShow);
		if (bShow)
		{
			const FVector Fall(Here.X, Here.Z, -Terminal); Fallen += Fall * Dt;
			RainSkin->SetVectorParameterValue(TEXT("Fall"), FLinearColor(Fall)); RainSkin->SetVectorParameterValue(TEXT("Fallen"), FLinearColor(Fallen)); RainSkin->SetScalarParameterValue(TEXT("Share"), Share);
		}
	}
	const float Ease = 1.f - FMath::Exp(-Dt * 1.5f); PatterLoud += (0.75f * Under * FMath::Sqrt(Now.Rain) - PatterLoud) * Ease; GustLoud += (FMath::Clamp((Speed - 3.f) / 11.f, 0.f, 0.8f) - GustLoud) * Ease;
	const auto Set = [Loud](UAudioComponent* C, float To) { if (C && FMath::Abs(C->VolumeMultiplier - To * Loud) > 0.003f) C->SetVolumeMultiplier(To * Loud); }; Set(Patter, PatterLoud); Set(Gusts, GustLoud);
}
