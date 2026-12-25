#include "AssemblyGameMode.h"

#include "AssemblyHUD.h"
#include "AssemblyPlayerController.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblySceneSetup.h"
#include "AssemblyStation.h"
#include "AssemblyTrainer.h"
#include "Camera/CameraActor.h"
#include "ComponentTray.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "SessionMetrics.h"
#include "UObject/ConstructorHelpers.h"

AAssemblyGameMode::AAssemblyGameMode()
{
	PlayerControllerClass = AAssemblyPlayerController::StaticClass();
	HUDClass = AAssemblyHUD::StaticClass();
	// The view is the station camera. A free pawn would turn it while dragging a part.
	DefaultPawnClass = nullptr;
	PartTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/Meshes/DT_Components.DT_Components")));

	// A constructor reference also gets the engine mesh cooked.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	BoxMesh = CubeFinder.Object;
}

void AAssemblyGameMode::StartPlay()
{
	const UDataTable* Table = PartTable.LoadSynchronous();
	if (!Table)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Part table '%s' is missing, so no parts were spawned."), *PartTable.ToString());
	}
	ACameraActor* Camera = AssemblySceneSetup::SpawnMissing(*GetWorld(), Table, BoxMesh);

	Super::StartPlay();

	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		Player->SetViewTarget(Camera);
	}
}

void AAssemblyGameMode::BeginPlay()
{
	Super::BeginPlay();

	// The subsystem outlives the level, so a new level always starts from a clean, stopped session.
	if (UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		Procedure->ResetSession();
		Procedure->OnProcedureComplete.AddDynamic(this, &ThisClass::HandleProcedureComplete);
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

bool AAssemblyGameMode::StartSession(EAssemblySessionMode Mode)
{
	UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	if (SessionState != EAssemblySessionState::Start || !Procedure || !Procedure->StartSession(Mode))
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
	if (const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		const EAssemblySessionMode Mode = Procedure->GetMode();
		ReturnToStart();
		StartSession(Mode);
	}
}

void AAssemblyGameMode::ReturnToStart()
{
	if (UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		Procedure->ResetSession();
	}
	SessionState = EAssemblySessionState::Start;
	Score = 0.f;
	MetricsPath.Reset();

	for (TActorIterator<AComponentTray> It(GetWorld()); It; ++It)
	{
		It->ReturnAll();
	}
	// Clears the highlight, as no session is running.
	for (TActorIterator<AAssemblyStation> It(GetWorld()); It; ++It)
	{
		It->PlaceOverlappingParts();
	}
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
