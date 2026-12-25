#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AssemblyStation.generated.h"

class AAssemblyPart;
class UAssemblySocketComponent;

/**
 * Work station holding one socket per procedure step, with a ghost of the expected part in the active one. 
 * The actor origin is the base of the motor housing.
 */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyStation : public AActor
{
	GENERATED_BODY()

public:
	AAssemblyStation();

	/** Submits the part to the procedure if it rests in a socket. False if it is outside every socket. */
	bool TryPlacePart(AAssemblyPart& Part);

	/** Treats every part already resting in a socket as a placement attempt. */
	void PlaceOverlappingParts();

	/** Socket of the current step, null while no session is running. */
	UAssemblySocketComponent* GetActiveSocket() const { return ActiveSocket; }

	/** Top centre of the highlighted target, for the HUD arrow. False while no socket is active. */
	bool GetTargetPoint(FVector& OutPoint) const;

protected:
	virtual void BeginPlay() override;

private:
	void AddDefaultSocket(FName SocketId, const FVector& Location);
	void RefreshActiveSocket();
	void RefreshGhost(FName PartId);

	UPROPERTY(Transient)
	TObjectPtr<UAssemblySocketComponent> ActiveSocket;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	TObjectPtr<UStaticMeshComponent> Ghost;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	TObjectPtr<UMaterialInterface> GhostMaterial;
};
