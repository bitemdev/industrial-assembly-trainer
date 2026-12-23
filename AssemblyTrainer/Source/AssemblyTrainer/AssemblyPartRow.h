#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UObject/SoftObjectPtr.h"
#include "AssemblyPartRow.generated.h"

class UStaticMesh;

/** One row of Data/parts.csv. The row name matches PartId. */
USTRUCT(BlueprintType)
struct FAssemblyPartRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName PartId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	float MassKg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	int32 TrayOrder = 0;

	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UStaticMesh> MeshPath;

	UPROPERTY(EditAnywhere)
	FVector MeshScale = FVector(1.0f, 1.0f, 1.0f);
};
