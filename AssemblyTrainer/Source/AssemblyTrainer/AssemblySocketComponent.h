#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "AssemblySocketComponent.generated.h"

/**
 * Detection sphere of one placement target. A part is inside when its actor origin is within the radius,
 * so detection needs no collision and large meshes cannot trigger neighbouring sockets.
 * Only the socket of the current step answers visibility traces, for cursor aiming.
 */
UCLASS(ClassGroup = (Assembly), meta = (BlueprintSpawnableComponent))
class ASSEMBLYTRAINER_API UAssemblySocketComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UAssemblySocketComponent();

	bool Contains(const FVector& WorldLocation) const;

	void SetTraceable(bool bTraceable);

	/** Matches TargetSocketId in the procedure table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assembly")
	FName SocketId;
};
