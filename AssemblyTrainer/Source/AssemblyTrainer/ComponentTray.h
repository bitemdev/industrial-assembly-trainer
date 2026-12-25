#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ComponentTray.generated.h"

class AAssemblyPart;

/**
 * Holds the parts that wait to be assembled. Parts whose PartId is listed here are adopted at BeginPlay
 * and remember where they were placed in the level, which is where ReturnPart puts them back.
 * AssemblyGameMode spawns one if the level has none.
 */
UCLASS()
class ASSEMBLYTRAINER_API AComponentTray : public AActor
{
	GENERATED_BODY()

public:
	AComponentTray();

	/** Only takes effect before BeginPlay, so spawn the tray deferred. */
	void SetPartIds(const TArray<FName>& InPartIds) { PartIds = InPartIds; }

	bool OwnsPart(AAssemblyPart& Part) const;

	/** True while the part is over its own starting spot, which is how a grab is called off. */
	bool IsOverHome(const AAssemblyPart& Part) const;

	/** Moves the part back to its starting transform and marks it InTray. */
	void ReturnPart(AAssemblyPart& Part);

	/** ReturnPart for every adopted part, placed ones included. */
	void ReturnAll();

	/**
	 * One caption per kind of part, e.g. "Bolt x4", just in front of where those parts wait.
	 * The points are on the tray and do not move when parts leave it.
	 */
	void GetSlotLabels(TArray<TPair<FVector, FText>>& OutLabels) const;

protected:
	virtual void BeginPlay() override;

private:
	/** Row names of the parts table, e.g. motor_housing, bolt. */
	UPROPERTY(EditAnywhere, Category = "Tray")
	TArray<FName> PartIds;

	TMap<TWeakObjectPtr<AAssemblyPart>, FTransform> HomeTransforms;
};
