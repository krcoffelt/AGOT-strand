#include "StrandRuins.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Core/StrandClaws.h"
#include "Core/StrandScorpion.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "StrandAssets.h"
#include "StrandEffects.h"

DEFINE_LOG_CATEGORY_STATIC(LogStrandRuins, Log, All);

using namespace Strand;

namespace
{
const TCHAR* const LookNames[] = {TEXT(""), TEXT("_burnt"), TEXT("_wrecked"), TEXT("_razed")};      // in the order of EWreck
const TCHAR* const BitNames[] = {TEXT("beam"), TEXT("char"), TEXT("stone"), TEXT("slate"), TEXT("plank")};      // in the order of EBit
static_assert(UE_ARRAY_COUNT(LookNames) == int32(EWreck::Count) && UE_ARRAY_COUNT(BitNames) == int32(EBit::Count), "A name for each");

UStaticMesh* Find(const FString& Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Strand/Town/SM_%s.SM_%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet); }
FVector Way(const FVec& V) { return FVector(V.X, V.Z, V.Y); }
FTransform Parked(const FTransform& At) { return FTransform(At.GetRotation(), At.GetLocation(), FVector::ZeroVector); }

// The patches of fire. FFx::Hot comes with the new dragonfire (Core/StrandFlame.h); without it, the place where the breath lands will do.
template <class T> void Warm(FDamage& Damage, const T& Fx, const FDragon& Pale, const FDragon& Rust, float Dt)
{
	if constexpr (requires { Fx.Hot; }) { for (const auto& H : Fx.Hot) Damage.Heat(H.At, H.Radius, H.Flux, Dt); }
	else for (const FDragon* D : {&Pale, &Rust}) if (D->bBreathing && D->bScorching) Damage.Heat(D->Hit, 5.f, 160.f, Dt);
}
}

UInstancedStaticMeshComponent* FStrandRuins::Make(UStaticMesh* Mesh)
{
	auto* C = NewObject<UInstancedStaticMeshComponent>(Owner);
	C->SetupAttachment(Owner->GetRootComponent());
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh);
	C->SetCanEverAffectNavigation(false);
	C->SetGenerateOverlapEvents(false);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetAffectDynamicIndirectLighting(false);
	C->RegisterComponent();
	return C;
}

void FStrandRuins::Open(AActor* InOwner, TArray<TObjectPtr<UObject>>& Keep)
{
	Owner = InOwner; Damage.Clear(); Places.Reset(); Models.Reset(); Models.SetNum(int32(Makes().size()));
	for (int32 M = 0; M < Models.Num(); ++M)
	{
		const FString Name = ANSI_TO_TCHAR(Makes()[M].Name); bool bAll = true;
		for (int32 L = 1; L < Looks; ++L) { Models[M].Mesh[L] = Find(Name + LookNames[L]); bAll &= Models[M].Mesh[L] != nullptr; }
		if (!bAll) { Models[M] = FModel(); continue; }
		for (int32 L = 1; L < Looks; ++L) Keep.Add(Models[M].Mesh[L]);
	}
	TArray<UInstancedStaticMeshComponent*> All; Owner->GetComponents(All);
	for (UInstancedStaticMeshComponent* C : All)
	{
		if (!C->GetStaticMesh()) continue;
		FString Name = C->GetStaticMesh()->GetName(); if (!Name.RemoveFromStart(TEXT("SM_"))) continue;
		const int32 M = MakeOf(TCHAR_TO_ANSI(*Name)); if (M < 0 || !Models[M].Mesh[1]) continue;
		for (int32 I = 0; I < C->GetInstanceCount(); ++I)
		{
			FPlace P; P.Whole = C; P.Index = I; if (!C->GetInstanceTransform(I, P.At, true)) continue;
			const FVector At = P.At.GetLocation() / 100.; Damage.Add(Makes()[M].Name, {float(At.X), float(At.Z), float(At.Y)}, float(P.At.Rotator().Yaw), float(P.At.GetScale3D().X)); Places.Add(P);
		}
		// the scenery keeps its shadow whatever happens to it, unless told otherwise
		C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid; C->MarkRenderStateDirty();
	}
	for (int32 K = 0; K < Kinds; ++K)
	{
		UStaticMesh* const Mesh = Find(FString(TEXT("debris_")) + BitNames[K]); if (!Mesh) continue;
		Keep.Add(Mesh); Loose[K] = Make(Mesh); Loose[K]->SetAffectDistanceFieldLighting(false);      // too small to darken anything
		Sent[K].Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), FDamage::MostBits); Loose[K]->AddInstances(Sent[K], false, true);
	}
	UE_LOG(LogStrandRuins, Display, TEXT("%d things can be damaged"), Places.Num());
	if (!Places.Num()) UE_LOG(LogStrandRuins, Warning, TEXT("No ruins found. Run tools/battlefield/ruins.py into Art/Town and open the project in the editor once."));
}

void FStrandRuins::Reset()
{
	Damage.Reset();
	for (int I : Damage.Changed) Show(I);
	Damage.Changed.clear(); bWereStill = false;
}

void FStrandRuins::Show(int32 Thing)
{
	FPlace& P = Places[Thing]; const FThing& T = Damage.Things[Thing]; FModel& Model = Models[T.Make]; const int32 Look = int32(T.Look);
	// while fire brings it down, what it was sinks into what it becomes
	const int32 Going = T.Give < 1.f ? int32(T.Was) : -1; const FSinking Sink = Damage.Sinking(Thing);
	const FTransform Low(P.At.GetRotation() * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(Sink.Lean)), P.At.GetLocation() - FVector(0, 0, Sink.Down * 100.), P.At.GetScale3D() * FVector(Sink.Wide, Sink.Wide, 1));
	// Only what moves is sent: sending an instance again can have its shadow drawn again, even if it stands still.
	for (int32 L = 0; L < Looks; ++L)
	{
		const EPut Put = L == Look ? EPut::Standing : L == Going ? EPut::Sinking : EPut::Away;
		if (Put == P.Put[L] && Put != EPut::Sinking) continue;
		const FTransform To = Put == EPut::Standing ? P.At : Put == EPut::Sinking ? Low : Parked(P.At);
		if (L == 0) { if (UInstancedStaticMeshComponent* C = P.Whole.Get()) C->UpdateInstanceTransform(P.Index, To, true, true, true); }
		else if (P.Slot[L] >= 0) Model.Drawn[L]->UpdateInstanceTransform(P.Slot[L], To, true, true, true);
		else if (Put == EPut::Standing)
		{
			if (!Model.Drawn[L]) Model.Drawn[L] = Make(Model.Mesh[L]);
			P.Slot[L] = Model.Drawn[L]->AddInstance(To, true);
		}
		P.Put[L] = Put;
	}
}

void FStrandRuins::Claw(const FClawNote& Note, const FDragon& Dragon, float Length)
{
	const FVec Ahead = Heading(Dragon.Yaw, 0.f);
	if (Note.What == EClawEvent::Touchdown) Damage.Strike(Note.At, Ahead, 350.f + 900.f * Note.Force, Length * .25f);
	else if (Note.What == EClawEvent::Step) Damage.Strike(Note.At, Ahead, 160.f * Note.Force, 1.8f);
}
void FStrandRuins::Bolt(const FShotEvent& Shot) { if (Shot.Type == EShot::Miss) Damage.Strike(Shot.At, Shot.Way, 45.f, 1.5f); }

void FStrandRuins::Frame(FStrandEffects& Effects, const FDragon& Pale, const FDragon& Rust, const FVector& Eye, float Dt)
{
	if (!Places.Num() || Dt <= 0.f) return;
	FFx& Fx = Effects.Cardmaker();
	Warm(Damage, Fx, Pale, Rust, Dt); Damage.Join(Fx.Town); Damage.Step(Dt);
	Damage.Show(Fx, {float(Eye.X) / 100.f, float(Eye.Z) / 100.f, float(Eye.Y) / 100.f}, Dt);
	for (int I : Damage.Changed) Show(I);
	Damage.Changed.clear();

	bool bStill = true; for (const FBit& B : Damage.Bits) bStill &= B.bRest;
	if (bStill && bWereStill) return;
	bWereStill = bStill;
	for (int32 K = 0; K < Kinds; ++K)
	{
		if (!Loose[K]) continue;
		Poses.Reset();
		for (const FBit& B : Damage.Bits) if (int32(B.Kind) == K) Poses.Emplace(FRotationMatrix::MakeFromXY(Way(B.Out({1, 0, 0})), Way(B.Out({0, 0, 1}))).ToQuat(), ToUnreal(B.At.X, B.At.Y, B.At.Z));
		const int32 Used = Poses.Num(); Poses.SetNum(FDamage::MostBits, EAllowShrinking::No); for (int32 I = Used; I < Poses.Num(); ++I) Poses[I] = FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
		// each run of pieces that moved. Those that lie still, and the places not in use, are left alone
		for (int32 I = 0; I < Poses.Num();)
		{
			if (Poses[I].Equals(Sent[K][I], 0.f)) { ++I; continue; }
			const int32 First = I; for (; I < Poses.Num() && !Poses[I].Equals(Sent[K][I], 0.f); ++I) Sent[K][I] = Poses[I];
			Loose[K]->BatchUpdateInstancesTransforms(First, MakeArrayView(Poses.GetData() + First, I - First), true, true, true);
		}
	}
}
