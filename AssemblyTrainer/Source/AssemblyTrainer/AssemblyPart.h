#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "AssemblyPart.generated.h"

UENUM(BlueprintType)
enum class EAssemblyPartState : uint8
{
	InTray,
	Held,
	Placed
};

/** How the cursor is treating a part. */
enum class EAssemblyHighlight : uint8
{
	None,
	Hover,
	Held,
	/** Held, and resting on its target. */
	Snapped
};

/** A physical part to assemble. Mesh, scale and mass come from PartRow, so no Blueprint subclass is needed. */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyPart : public AActor
{
	GENERATED_BODY()

public:
	AAssemblyPart();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Only before FinishSpawning, so construction applies the row. */
	void SetPartRow(const UDataTable& Table, FName RowName);

	const UStaticMeshComponent* GetMeshComponent() const { return Mesh; }
	FName GetPartId() const { return PartRow.RowName; }
	/** Name from the parts table in sentence case, e.g. "Motor housing". */
	const FText& GetDisplayName() const { return DisplayName; }
	/** Glow over the mesh, and a small lift while held. The actor itself does not move. */
	void SetHighlight(EAssemblyHighlight Highlight);
	float GetMassKg() const { return MassKg; }
	EAssemblyPartState GetState() const { return State; }
	void SetState(EAssemblyPartState NewState) { State = NewState; }

protected:
	virtual void BeginPlay() override;

	/** Separate root so the mesh can be offset to put the actor origin at the base of the part. */
	UPROPERTY(VisibleAnywhere, Category = "Part")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Part")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Part", meta = (RowType = "/Script/AssemblyTrainer.AssemblyPartRow"))
	FDataTableRowHandle PartRow;

	UPROPERTY(VisibleAnywhere, Category = "Part", meta = (Units = "kg"))
	float MassKg = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Part")
	EAssemblyPartState State = EAssemblyPartState::InTray;

private:
	void ApplyPartRow();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> HoverOverlay;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> HeldOverlay;

	FText DisplayName;

	/** Lifts the mesh so the actor origin is its base. */
	FVector BaseOffset = FVector::ZeroVector;
};
