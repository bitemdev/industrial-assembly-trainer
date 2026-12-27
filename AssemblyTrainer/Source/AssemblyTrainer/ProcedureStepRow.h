#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ProcedureStepRow.generated.h"

/** One row of Data/procedure_motor.csv. StepIndex is 1-based and defines the order, not the row order. */
USTRUCT(BlueprintType)
struct FProcedureStepRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure")
	int32 StepIndex = 0;

	/** Row name in the parts table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure")
	FName PartId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure")
	FName TargetSocketId;

	/** Where the socket is: the base of the placed part, relative to the station. Rows sharing an id use the first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure", meta = (Units = "cm"))
	FVector SocketLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure", meta = (Units = "s"))
	float MaxSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procedure")
	FText InstructionText;
};
