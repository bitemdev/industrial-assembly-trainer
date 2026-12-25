#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "AssemblySocketComponent.generated.h"

/**
 * Detection area of one placement target. A part is over it when its actor origin is within the radius,
 * measured horizontally: the cursor slides parts over whatever surface is under it, so height carries no
 * intent. Needs no collision, and large meshes cannot trigger neighbouring sockets.
 */
UCLASS(ClassGroup = (Assembly), meta = (BlueprintSpawnableComponent))
class ASSEMBLYTRAINER_API UAssemblySocketComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UAssemblySocketComponent();

	bool Contains(const FVector& WorldLocation) const;

	/** Matches TargetSocketId in the procedure table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assembly")
	FName SocketId;
};
