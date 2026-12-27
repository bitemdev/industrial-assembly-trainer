#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AssemblyStation.generated.h"

class AAssemblyPart;
class UAssemblySocketComponent;
class UMaterialInstanceDynamic;

/**
 * Work station holding the sockets named by the procedure table, created from it at BeginPlay. A socket
 * component already on the actor keeps its own place. In Training it shows a ghost of the expected part in the
 * active one.
 * The actor origin is the base of the motor housing.
 */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyStation : public AActor
{
	GENERATED_BODY()

public:
	AAssemblyStation();

	/** Pulses the highlighted target. */
	virtual void Tick(float DeltaSeconds) override;

	/** Submits the part to the procedure if it is over a socket. False if it is outside every socket. */
	bool TryPlacePart(AAssemblyPart& Part);

	/**
	 * Where a held part at Location snaps to. True only in Training, for the current step's part near its socket.
	 */
	bool GetSnapPoint(const AAssemblyPart& Part, const FVector& Location, FVector& OutPoint) const;

	/** Treats every part already resting in a socket as a placement attempt. */
	void PlaceOverlappingParts();

	/** Top centre of the highlighted target, for the HUD arrow. False while no socket is active. */
	bool GetTargetPoint(FVector& OutPoint) const;

protected:
	virtual void BeginPlay() override;

private:
	void AddProcedureSockets();
	void RefreshActiveSocket();
	void RefreshGhost(FName PartId);

	UPROPERTY(Transient)
	TObjectPtr<UAssemblySocketComponent> ActiveSocket;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	TObjectPtr<UStaticMeshComponent> Ghost;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;
};
