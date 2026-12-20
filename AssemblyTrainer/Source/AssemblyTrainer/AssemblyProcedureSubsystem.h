#pragma once

#include "CoreMinimal.h"
#include "AssemblyValidation.h"
#include "ProcedureStepRow.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AssemblyProcedureSubsystem.generated.h"

/** Owns the assembly procedure and the current step. The table path comes from DefaultGame.ini. */
UCLASS(Config = Game)
class ASSEMBLYTRAINER_API UAssemblyProcedureSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null if the procedure failed to load. */
	const FProcedureStepRow* GetCurrentStep() const;
	int32 GetStepCount() const { return Steps.Num(); }

	/** Judges a placement against the current step without recording anything. */
	EAssemblyPlacementResult EvaluatePlacement(FName PartId, FName SocketId) const;

	/** Judges a placement attempt, logs it and records it in the session errors if rejected. */
	EAssemblyPlacementResult SubmitPlacement(FName PartId, FName SocketId);

	const TArray<FAssemblyPlacementError>& GetSessionErrors() const { return SessionErrors; }

private:
	void LoadProcedure();

	UPROPERTY(Config)
	TSoftObjectPtr<UDataTable> ProcedureTable;

	/** Copy of the table rows sorted by StepIndex. */
	UPROPERTY()
	TArray<FProcedureStepRow> Steps;

	int32 CurrentStepArrayIndex = 0;

	UPROPERTY()
	TArray<FAssemblyPlacementError> SessionErrors;
};
