#pragma once

#include "CoreMinimal.h"
#include "AssemblyValidation.h"
#include "ProcedureStepRow.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AssemblyProcedureSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProcedureComplete);

/** Training guides the trainee and reports errors at once. Exam gives no guidance and reports at the end. */
UENUM(BlueprintType)
enum class EAssemblySessionMode : uint8
{
	Training,
	Exam
};

/** Owns the assembly procedure and the current step. DefaultGame.ini can override the table path. */
UCLASS(Config = Game)
class ASSEMBLYTRAINER_API UAssemblyProcedureSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UAssemblyProcedureSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null if the procedure failed to load or is already complete. */
	const FProcedureStepRow* GetCurrentStep() const;
	int32 GetStepCount() const { return Steps.Num(); }

	/** Judges a placement against the current step without recording anything. */
	EAssemblyPlacementResult EvaluatePlacement(FName PartId, FName SocketId) const;

	/** Judges and logs a placement attempt. Ok advances to the next step, a rejection is recorded in the session errors. */
	EAssemblyPlacementResult SubmitPlacement(FName PartId, FName SocketId);

	/** Records a part released away from every socket. Ignored while no session is running. */
	void RejectPlacement(FName PartId);

	const TArray<FAssemblyPlacementError>& GetSessionErrors() const { return SessionErrors; }
	const TArray<FProcedureStepRow>& GetSteps() const { return Steps; }

	/** Clears progress, errors and timing and stops the clock. */
	void ResetSession();

	/** ResetSession, then starts the clock in the given mode. False if no procedure is loaded. */
	bool StartSession(EAssemblySessionMode Mode);

	/** Mode of the current or last session. */
	EAssemblySessionMode GetMode() const { return SessionMode; }

	bool IsSessionRunning() const { return bSessionRunning; }

	/** Stops and restarts the clock of a running session, so paused time counts for nothing. */
	void SetPaused(bool bPause);
	bool IsPaused() const { return bPaused; }

	/** Seconds since StartSession while running, without pauses, the frozen total once complete, 0 before. */
	double GetSessionSeconds() const;
	FDateTime GetSessionStartUtc() const { return SessionStartUtc; }

	/** Seconds spent on each completed step, in step order. */
	const TArray<float>& GetStepSeconds() const { return StepSeconds; }

	/** Fires once, when the placement of the last step is accepted. */
	UPROPERTY(BlueprintAssignable, Category = "Procedure")
	FOnProcedureComplete OnProcedureComplete;

private:
	void LoadProcedure();
	void LogCurrentStep() const;
	void RecordError(EAssemblyPlacementResult Result, FName PartId, FName SocketId);

	UPROPERTY(Config)
	TSoftObjectPtr<UDataTable> ProcedureTable;

	/** Copy of the table rows sorted by StepIndex. */
	UPROPERTY()
	TArray<FProcedureStepRow> Steps;

	int32 CurrentStepArrayIndex = 0;
	EAssemblySessionMode SessionMode = EAssemblySessionMode::Training;

	UPROPERTY()
	TArray<FAssemblyPlacementError> SessionErrors;

	// Monotonic clock (FPlatformTime), so the timing does not depend on frame rate or Tick.
	bool bSessionRunning = false;
	bool bPaused = false;
	double PauseStartSeconds = 0.0;
	double SessionStartSeconds = 0.0;
	double StepStartSeconds = 0.0;
	double SessionTotalSeconds = 0.0;
	FDateTime SessionStartUtc;
	TArray<float> StepSeconds;
};
