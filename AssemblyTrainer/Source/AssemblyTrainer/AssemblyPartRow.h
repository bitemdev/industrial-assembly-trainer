#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AssemblyPartRow.generated.h"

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
};
