#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AssemblyStation.generated.h"

class AAssemblyPart;
class UAssemblySocketComponent;

/** Work station holding one socket per procedure step. The actor origin is the base of the motor housing. */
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

protected:
	virtual void BeginPlay() override;

private:
	void AddDefaultSocket(FName SocketId, const FVector& Location);
	void RefreshActiveSocket();

	UPROPERTY(Transient)
	TObjectPtr<UAssemblySocketComponent> ActiveSocket;
};
