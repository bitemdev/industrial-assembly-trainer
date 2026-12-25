#include "AssemblyGameMode.h"

#include "AssemblyHUD.h"
#include "AssemblyPlayerController.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblyStation.h"
#include "AssemblyTrainer.h"
#include "ComponentTray.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "SessionMetrics.h"

AAssemblyGameMode::AAssemblyGameMode()
{
	PlayerControllerClass = AAssemblyPlayerController::StaticClass();
	HUDClass = AAssemblyHUD::StaticClass();
	PartTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/Meshes/DT_Components.DT_Components")));
}

void AAssemblyGameMode::BeginPlay()
{
	Super::BeginPlay();
	SpawnTrayIfMissing();

	// The subsystem outlives the level, so a new level always starts from a clean, stopped session.
	if (UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		Procedure->ResetSession();
		Procedure->OnProcedureComplete.AddDynamic(this, &ThisClass::HandleProcedureComplete);
	}
}

void AAssemblyGameMode::SpawnTrayIfMissing()
{
	if (TActorIterator<AComponentTray>(GetWorld()))
	{
		return;
	}

	const UDataTable* Table = PartTable.LoadSynchronous();
	if (!Table)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Part table '%s' is missing, so no component tray was spawned."),
			*PartTable.ToString());
		return;
	}

	// Deferred, so the tray has its PartIds when its BeginPlay adopts the parts.
	if (AComponentTray* Tray = GetWorld()->SpawnActorDeferred<AComponentTray>(AComponentTray::StaticClass(), FTransform::Identity))
	{
		Tray->SetPartIds(Table->GetRowNames());
		Tray->FinishSpawning(FTransform::Identity);
	}
}

void AAssemblyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		Procedure->OnProcedureComplete.RemoveDynamic(this, &ThisClass::HandleProcedureComplete);
	}
	Super::EndPlay(EndPlayReason);
}

bool AAssemblyGameMode::StartSession()
{
	UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	if (SessionState != EAssemblySessionState::Start || !Procedure || !Procedure->StartSession())
	{
		return false;
	}

	SessionState = EAssemblySessionState::Running;

	// Parts that start inside a socket were ignored while the session was stopped.
	for (TActorIterator<AAssemblyStation> It(GetWorld()); It; ++It)
	{
		It->PlaceOverlappingParts();
	}
	return true;
}

void AAssemblyGameMode::RestartSession()
{
	// Reloading resets every part and the game mode. The subsystem is cleared again in BeginPlay.
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void AAssemblyGameMode::HandleProcedureComplete()
{
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	if (SessionState != EAssemblySessionState::Running || !Procedure)
	{
		return;
	}

	SessionState = EAssemblySessionState::Results;
	Score = ComputeScore(*Procedure);
	MetricsPath = SessionMetrics::Write(*Procedure, Score);
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Session complete: %.1f s, %d errors, score %.1f"),
		Procedure->GetSessionSeconds(), Procedure->GetSessionErrors().Num(), Score);
}

float AAssemblyGameMode::ComputeScore(const UAssemblyProcedureSubsystem& Procedure) const
{
	const TArray<FProcedureStepRow>& Steps = Procedure.GetSteps();
	const TArray<float>& StepSeconds = Procedure.GetStepSeconds();

	float OvertimeSeconds = 0.f;
	for (int32 Index = 0; Index < StepSeconds.Num() && Index < Steps.Num(); ++Index)
	{
		OvertimeSeconds += FMath::Max(0.f, StepSeconds[Index] - Steps[Index].MaxSeconds);
	}

	const float Penalty = PenaltyPerError * Procedure.GetSessionErrors().Num() + PenaltyPerOvertimeSecond * OvertimeSeconds;
	return FMath::Clamp(BaseScore - Penalty, 0.f, BaseScore);
}
