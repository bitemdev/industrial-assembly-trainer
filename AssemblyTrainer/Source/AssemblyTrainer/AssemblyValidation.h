#pragma once

#include "CoreMinimal.h"
#include "AssemblyValidation.generated.h"

struct FProcedureStepRow;

UENUM(BlueprintType)
enum class EAssemblyPlacementResult : uint8
{
	Ok,
	WrongPart,
	WrongPosition,
	WrongOrder
};

/** One rejected placement attempt of the session. */
USTRUCT(BlueprintType)
struct FAssemblyPlacementError
{
	GENERATED_BODY()

	/** Step that was active when the attempt was made. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Procedure")
	int32 StepIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Procedure")
	EAssemblyPlacementResult Result = EAssemblyPlacementResult::Ok;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Procedure")
	FName PartId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Procedure")
	FName SocketId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Procedure")
	FDateTime Timestamp;
};

namespace AssemblyValidation
{
	/**
	 * Judges putting PartId into SocketId while Steps[CurrentStep] is active. No world or actor access.
	 * WrongOrder: the pair belongs to a later step. WrongPart: the active socket got another part,
	 * or the procedure never uses the part. WrongPosition: any other socket mismatch.
	 */
	ASSEMBLYTRAINER_API EAssemblyPlacementResult ValidatePlacement(
		TConstArrayView<FProcedureStepRow> Steps, int32 CurrentStep, FName PartId, FName SocketId);
}
