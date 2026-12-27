#include "AssemblyPlayerController.h"

#include "AssemblyGameMode.h"
#include "AssemblyPart.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblyStation.h"
#include "AssemblyTrainer.h"
#include "ComponentTray.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

namespace
{
	/** Cursor trace length in cm. */
	constexpr double CursorTraceDistance = 10000.0;

	/** Cursor travel in pixels before a press becomes a drag. */
	constexpr double DragThreshold = 6.0;
}

void AAssemblyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// The grab needs a visible cursor that is not captured by the viewport.
	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	// The subsystem belongs to the local player, so it is null on a non-local controller.
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!InputSubsystem)
	{
		return;
	}

	CreateInputAssets();
	InputSubsystem->AddMappingContext(DesktopMappingContext, 0);
}

void AAssemblyPlayerController::CreateInputAssets()
{
	// SetupInputComponent can run before BeginPlay, so whichever comes first builds the assets.
	if (DesktopMappingContext)
	{
		return;
	}

	// Boolean is the default value type of UInputAction, and the default trigger fires on press and release.
	InteractAction = NewObject<UInputAction>(this, TEXT("IA_Interact"));
	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	MenuAction = NewObject<UInputAction>(this, TEXT("IA_Menu"));
	RestartAction = NewObject<UInputAction>(this, TEXT("IA_Restart"));

	TrainingAction = NewObject<UInputAction>(this, TEXT("IA_Training"));
	ExamAction = NewObject<UInputAction>(this, TEXT("IA_Exam"));

	DesktopMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Desktop"));
	DesktopMappingContext->MapKey(InteractAction, EKeys::LeftMouseButton);
	DesktopMappingContext->MapKey(InteractAction, EKeys::E);
	DesktopMappingContext->MapKey(PauseAction, EKeys::Escape);
	// Esc stops Play In Editor, so P pauses too.
	DesktopMappingContext->MapKey(PauseAction, EKeys::P);
	DesktopMappingContext->MapKey(MenuAction, EKeys::M);
	DesktopMappingContext->MapKey(RestartAction, EKeys::R);
	DesktopMappingContext->MapKey(TrainingAction, EKeys::One);
	DesktopMappingContext->MapKey(ExamAction, EKeys::Two);
}

void AAssemblyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	CreateInputAssets();
	UEnhancedInputComponent* EnhancedInput = CastChecked<UEnhancedInputComponent>(InputComponent);

	// Started fires once per press, Completed once per release.
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ThisClass::Interact);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Completed, this, &ThisClass::InteractReleased);
	EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &ThisClass::TogglePause);
	EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &ThisClass::RestartSession);
	EnhancedInput->BindAction(MenuAction, ETriggerEvent::Started, this, &ThisClass::ReturnToMenu);
	EnhancedInput->BindAction(TrainingAction, ETriggerEvent::Started, this, &ThisClass::StartTraining);
	EnhancedInput->BindAction(ExamAction, ETriggerEvent::Started, this, &ThisClass::StartExam);
}

void AAssemblyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateHover();
	UpdateHeldPart();
}

void AAssemblyPlayerController::Interact()
{
	const AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	if (!GameMode)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("The active game mode is not AssemblyGameMode. Clear the World Settings override."));
		return;
	}

	if (GameMode->GetSessionState() == EAssemblySessionState::Running && !IsInMenu())
	{
		BeginGrab();
	}
}

void AAssemblyPlayerController::InteractReleased()
{
	ReleaseHeldPart(true);
}

bool AAssemblyPlayerController::IsInMenu() const
{
	const AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	return (GameMode && GameMode->GetSessionState() == EAssemblySessionState::Results) || (Procedure && Procedure->IsPaused());
}

void AAssemblyPlayerController::StartMode(EAssemblySessionMode Mode)
{
	if (AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>())
	{
		GameMode->StartSession(Mode);
	}
}

void AAssemblyPlayerController::StartTraining()
{
	StartMode(EAssemblySessionMode::Training);
}

void AAssemblyPlayerController::StartExam()
{
	StartMode(EAssemblySessionMode::Exam);
}

void AAssemblyPlayerController::TogglePause()
{
	if (HeldPart)
	{
		ReleaseHeldPart(false);
		return;
	}
	if (UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>())
	{
		Procedure->SetPaused(!Procedure->IsPaused());
	}
}

void AAssemblyPlayerController::RestartSession()
{
	AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	if (GameMode && IsInMenu())
	{
		GameMode->RestartSession();
	}
}

void AAssemblyPlayerController::ReturnToMenu()
{
	AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	if (GameMode && IsInMenu())
	{
		GameMode->ReturnToStart();
	}
}

void AAssemblyPlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

AComponentTray* AAssemblyPlayerController::FindTrayOwning(AAssemblyPart& Part) const
{
	for (TActorIterator<AComponentTray> It(GetWorld()); It; ++It)
	{
		if (It->OwnsPart(Part))
		{
			return *It;
		}
	}
	return nullptr;
}

AAssemblyPart* AAssemblyPlayerController::FindPartUnderCursor() const
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, true, Hit))
	{
		return nullptr;
	}

	// Any waiting part can be picked, right or wrong: choosing is part of what is assessed.
	AAssemblyPart* Part = Cast<AAssemblyPart>(Hit.GetActor());
	return Part && Part->GetState() == EAssemblyPartState::InTray && FindTrayOwning(*Part) ? Part : nullptr;
}

void AAssemblyPlayerController::UpdateHover()
{
	const AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	const bool bCanPick = !HeldPart && GameMode && GameMode->GetSessionState() == EAssemblySessionState::Running && !IsInMenu();
	AAssemblyPart* Part = bCanPick ? FindPartUnderCursor() : nullptr;
	if (Part == HoveredPart)
	{
		return;
	}

	// The held part keeps its own highlight.
	if (HoveredPart && HoveredPart != HeldPart)
	{
		HoveredPart->SetHighlight(EAssemblyHighlight::None);
	}
	HoveredPart = Part;
	if (HoveredPart)
	{
		HoveredPart->SetHighlight(EAssemblyHighlight::Hover);
	}
}

void AAssemblyPlayerController::BeginGrab()
{
	if (HeldPart)
	{
		return;
	}

	AAssemblyPart* Part = FindPartUnderCursor();
	if (!Part)
	{
		return;
	}

	float MouseX = 0.f, MouseY = 0.f;
	GetMousePosition(MouseX, MouseY);
	GrabCursor = FVector2D(MouseX, MouseY);
	bDragging = false;

	Part->SetState(EAssemblyPartState::Held);
	Part->SetHighlight(EAssemblyHighlight::Held);
	HoveredPart = nullptr;
	HeldPart = Part;
	DragPlaneOrigin = Part->GetActorLocation();
	DragPlaneNormal = PlayerCameraManager->GetCameraRotation().Vector();
}

void AAssemblyPlayerController::UpdateHeldPart()
{
	if (!HeldPart)
	{
		return;
	}

	if (!bDragging)
	{
		float MouseX = 0.f, MouseY = 0.f;
		if (!GetMousePosition(MouseX, MouseY) || FVector2D::Distance(GrabCursor, FVector2D(MouseX, MouseY)) < DragThreshold)
		{
			return;
		}
		bDragging = true;
	}

	FVector CursorOrigin, CursorDirection;
	if (!DeprojectMousePositionToWorld(CursorOrigin, CursorDirection))
	{
		return;
	}
	const FVector CursorEnd = CursorOrigin + CursorDirection * CursorTraceDistance;

	// Complex traces, so a mesh imported without simple collision can still be hit.
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(HeldPartCursor), true, HeldPart);

	// Slide over whatever surface is under the cursor, so the part reaches the station at the right depth.
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, CursorOrigin, CursorEnd, ECC_Visibility, Params))
	{
		MoveHeldPart(Hit.ImpactPoint);
		return;
	}

	// Over empty space: stay at the depth of the grab.
	if (FMath::Abs(FVector::DotProduct(CursorDirection, DragPlaneNormal)) > KINDA_SMALL_NUMBER)
	{
		MoveHeldPart(FMath::LinePlaneIntersection(CursorOrigin, CursorEnd, DragPlaneOrigin, DragPlaneNormal));
	}
}

void AAssemblyPlayerController::MoveHeldPart(const FVector& CursorPoint)
{
	FVector Location = CursorPoint;
	bool bSnapped = false;
	for (TActorIterator<AAssemblyStation> It(GetWorld()); It && !bSnapped; ++It)
	{
		bSnapped = It->GetSnapPoint(*HeldPart, CursorPoint, Location);
	}
	// A snapped part sits exactly in place; releasing confirms it.
	HeldPart->SetHighlight(bSnapped ? EAssemblyHighlight::Snapped : EAssemblyHighlight::Held);
	HeldPart->SetActorLocation(Location);
}

void AAssemblyPlayerController::ReleaseHeldPart(bool bTryPlace)
{
	AAssemblyPart* Part = HeldPart;
	if (!Part)
	{
		return;
	}
	HeldPart = nullptr;
	// Also lowers it again before it is judged or returned.
	Part->SetHighlight(EAssemblyHighlight::None);

	AComponentTray* Tray = FindTrayOwning(*Part);

	// Back on its own spot calls the grab off. Anywhere else is an attempt, right or wrong.
	if (bTryPlace && bDragging && !(Tray && Tray->IsOverHome(*Part)))
	{
		bool bOverSocket = false;
		for (TActorIterator<AAssemblyStation> It(GetWorld()); It && !bOverSocket; ++It)
		{
			bOverSocket = It->TryPlacePart(*Part);
		}

		UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
		if (!bOverSocket && Procedure)
		{
			Procedure->RejectPlacement(Part->GetPartId());
		}
	}

	if (Part->GetState() != EAssemblyPartState::Placed)
	{
		if (Tray)
		{
			Tray->ReturnPart(*Part);
		}
		else
		{
			Part->SetState(EAssemblyPartState::InTray);
		}
	}
}
