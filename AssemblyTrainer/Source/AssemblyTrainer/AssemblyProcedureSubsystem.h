#pragma once

#include "CoreMinimal.h"
#include "AssemblyValidation.h"
#include "ProcedureStepRow.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AssemblyProcedureSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProcedureComplete);

/** Owns the assembly procedure and the current step. The table path comes from DefaultGame.ini. */
UCLASS(Config = Game)
class ASSEMBLYTRAINER_API UAssemblyProcedureSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null if the procedure failed to load or is already complete. */
	const FProcedureStepRow* GetCurrentStep() const;
	int32 GetStepCount() const { return Steps.Num(); }

	/** Judges a placement against the current step without recording anything. */
	EAssemblyPlacementResult EvaluatePlacement(FName PartId, FName SocketId) const;

	/** Judges and logs a placement attempt. Ok advances to the next step, a rejection is recorded in the session errors. */
	EAssemblyPlacementResult SubmitPlacement(FName PartId, FName SocketId);

	const TArray<FAssemblyPlacementError>& GetSessionErrors() const { return SessionErrors; }

	/** Fires once, when the placement of the last step is accepted. */
	UPROPERTY(BlueprintAssignable, Category = "Procedure")
	FOnProcedureComplete OnProcedureComplete;

private:
	void LoadProcedure();
	void LogCurrentStep() const;

	UPROPERTY(Config)
	TSoftObjectPtr<UDataTable> ProcedureTable;

	/** Copy of the table rows sorted by StepIndex. */
	UPROPERTY()
	TArray<FProcedureStepRow> Steps;

	int32 CurrentStepArrayIndex = 0;

	UPROPERTY()
	TArray<FAssemblyPlacementError> SessionErrors;
};
