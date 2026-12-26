// Shows what Core/StrandDamage works out: hides a thing that has burnt down or been struck down, stands its ruin in the same place, and draws the
// pieces that fly off. It finds what can be damaged by itself, by the names of the meshes on the battle's actor, so nothing that places
// scenery has to know of it. The ruins come from tools/battlefield/ruins.py; a thing whose ruins have not been made simply cannot be damaged.
// DAMAGE.md lists the lines that hook it in.
#pragma once
#include "CoreMinimal.h"
#include "Core/StrandDamage.h"

class AActor;
class FStrandEffects;
class UInstancedStaticMeshComponent;
class UStaticMesh;
namespace Strand { struct FClawNote; struct FShotEvent; class FDragon; }

class FStrandRuins
{
public:
	void Open(AActor* InOwner, TArray<TObjectPtr<UObject>>& Keep);      // once, after StrandField::Open
	void Reset();                                                       // for each new battle, after Effects.Reset
	void Claw(const Strand::FClawNote& Note, const Strand::FDragon& Dragon, float Length);      // a dragon lands or treads
	void Bolt(const Strand::FShotEvent& Shot);                          // a scorpion's bolt ends somewhere
	void Frame(FStrandEffects& Effects, const Strand::FDragon& Pale, const Strand::FDragon& Rust, const FVector& Eye, float Dt);      // after Effects.Frame
	Strand::FDamage Damage;                                             // for whoever has a blow or a heat of its own to add

private:
	static constexpr int32 Looks = int32(Strand::EWreck::Count), Kinds = int32(Strand::EBit::Count);
	enum class EPut : uint8 { Away, Standing, Sinking };                 // out of sight, in its place, or on its way down
	struct FPlace { TWeakObjectPtr<UInstancedStaticMeshComponent> Whole; int32 Index = 0; FTransform At; int32 Slot[Looks] = {-1, -1, -1, -1}; EPut Put[Looks] = {EPut::Standing, EPut::Away, EPut::Away, EPut::Away}; };      // Put: as it was last sent
	struct FModel { UStaticMesh* Mesh[Looks] = {}; UInstancedStaticMeshComponent* Drawn[Looks] = {}; };
	UInstancedStaticMeshComponent* Make(UStaticMesh* Mesh);
	void Show(int32 Thing);
	AActor* Owner = nullptr;
	TArray<FPlace> Places;            // one for each of Damage.Things
	TArray<FModel> Models;            // one for each of Strand::Makes()
	UInstancedStaticMeshComponent* Loose[Kinds] = {};
	TArray<FTransform> Poses, Sent[Kinds]; bool bWereStill = true;            // Sent: where each piece of debris was last drawn
};
