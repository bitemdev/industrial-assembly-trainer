#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AssemblyGameMode.generated.h"

class UAssemblyProcedureSubsystem;
class UDataTable;
enum class EAssemblySessionMode : uint8;

UENUM(BlueprintType)
enum class EAssemblySessionState : uint8
{
	Start,
	Running,
	Results
};

/**
 * Owns the session flow: Start -> Running -> Results, and back. Step progress, errors, timing and pause stay in
 * UAssemblyProcedureSubsystem; this class only decides when a session starts and scores it.
 * Set as the default game mode in DefaultEngine.ini.
 */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAssemblyGameMode();

	EAssemblySessionState GetSessionState() const { return SessionState; }

	/** Start -> Running. False if the state is not Start or no procedure is loaded. */
	bool StartSession(EAssemblySessionMode Mode);

	/** Puts every part back and starts again in the same mode. */
	void RestartSession();

	/** Puts every part back and returns to Start, where the mode is chosen. */
	void ReturnToStart();

	/** 0..BaseScore, valid in Results. */
	float GetScore() const { return Score; }

	/** Metrics file of the finished session, empty if it could not be written. */
	const FString& GetMetricsPath() const { return MetricsPath; }

	/** Builds the scene before any actor begins play, then looks through the station camera. */
	virtual void StartPlay() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleProcedureComplete();

	float ComputeScore(const UAssemblyProcedureSubsystem& Procedure) const;

	UPROPERTY(EditDefaultsOnly, Category = "Tray")
	TSoftObjectPtr<UDataTable> PartTable;

	/** Engine cube used for the spawned floor and workbench. */
	UPROPERTY()
	TObjectPtr<UStaticMesh> BoxMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Score")
	float BaseScore = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Score")
	float PenaltyPerError = 5.f;

	/** Applied per second spent beyond a step's MaxSeconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Score")
	float PenaltyPerOvertimeSecond = 0.5f;

	EAssemblySessionState SessionState = EAssemblySessionState::Start;
	float Score = 0.f;
	FString MetricsPath;
};
