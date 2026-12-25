#include "AssemblyPlayerController.h"

#include "AssemblyGameMode.h"
#include "AssemblyPart.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblySocketComponent.h"
#include "AssemblyStation.h"
#include "AssemblyTrainer.h"
#include "ComponentTray.h"
#include "Camera/PlayerCameraManager.h"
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
	CancelAction = NewObject<UInputAction>(this, TEXT("IA_Cancel"));
	RestartAction = NewObject<UInputAction>(this, TEXT("IA_Restart"));

	DesktopMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Desktop"));
	DesktopMappingContext->MapKey(InteractAction, EKeys::LeftMouseButton);
	DesktopMappingContext->MapKey(InteractAction, EKeys::E);
	DesktopMappingContext->MapKey(CancelAction, EKeys::Escape);
	DesktopMappingContext->MapKey(RestartAction, EKeys::R);
}

void AAssemblyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	CreateInputAssets();
	UEnhancedInputComponent* EnhancedInput = CastChecked<UEnhancedInputComponent>(InputComponent);

	// Started fires once per press, Completed once per release.
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ThisClass::Interact);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Completed, this, &ThisClass::InteractReleased);
	EnhancedInput->BindAction(CancelAction, ETriggerEvent::Started, this, &ThisClass::Cancel);
	EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &ThisClass::Restart);
}

void AAssemblyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateHeldPart();
}

void AAssemblyPlayerController::Interact()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Interact"));

	AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	if (!GameMode)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("The active game mode is not AssemblyGameMode. Clear the World Settings override."));
		return;
	}

	switch (GameMode->GetSessionState())
	{
	case EAssemblySessionState::Start:
		GameMode->StartSession();
		break;
	case EAssemblySessionState::Running:
		BeginGrab();
		break;
	default:
		break;
	}
}

void AAssemblyPlayerController::InteractReleased()
{
	ReleaseHeldPart(true);
}

void AAssemblyPlayerController::Cancel()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Cancel"));
	ReleaseHeldPart(false);
}

void AAssemblyPlayerController::Restart()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Restart"));

	ReleaseHeldPart(false);
	if (AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>())
	{
		GameMode->RestartSession();
	}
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

void AAssemblyPlayerController::BeginGrab()
{
	if (HeldPart)
	{
		return;
	}

	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, true, Hit))
	{
		return;
	}

	AAssemblyPart* Part = Cast<AAssemblyPart>(Hit.GetActor());
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	const FProcedureStepRow* Step = Procedure ? Procedure->GetCurrentStep() : nullptr;

	// Only the part of the current step can be picked, and only from the tray.
	if (!Part || !Step || Part->GetState() != EAssemblyPartState::InTray
		|| Part->GetPartId() != Step->PartId || !FindTrayOwning(*Part))
	{
		return;
	}

	Part->SetState(EAssemblyPartState::Held);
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

	FVector CursorOrigin, CursorDirection;
	if (!DeprojectMousePositionToWorld(CursorOrigin, CursorDirection))
	{
		return;
	}
	const FVector CursorEnd = CursorOrigin + CursorDirection * CursorTraceDistance;

	// Complex traces, so a mesh imported without simple collision can still be hit.
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(HeldPartCursor), true, HeldPart);

	// The active socket wins even when a placed part hides it, e.g. the shaft socket inside the housing.
	for (TActorIterator<AAssemblyStation> It(GetWorld()); It; ++It)
	{
		UAssemblySocketComponent* Socket = It->GetActiveSocket();
		FHitResult SocketHit;
		if (Socket && Socket->LineTraceComponent(SocketHit, CursorOrigin, CursorEnd, Params))
		{
			HeldPart->SetActorLocation(Socket->GetComponentLocation());
			return;
		}
	}

	// Slide over whatever surface is under the cursor, so the part reaches the station at the right depth.
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, CursorOrigin, CursorEnd, ECC_Visibility, Params))
	{
		HeldPart->SetActorLocation(Hit.ImpactPoint);
		return;
	}

	// Over empty space: stay at the depth of the grab.
	if (FMath::Abs(FVector::DotProduct(CursorDirection, DragPlaneNormal)) > KINDA_SMALL_NUMBER)
	{
		HeldPart->SetActorLocation(FMath::LinePlaneIntersection(CursorOrigin, CursorEnd, DragPlaneOrigin, DragPlaneNormal));
	}
}

void AAssemblyPlayerController::ReleaseHeldPart(bool bTryPlace)
{
	AAssemblyPart* Part = HeldPart;
	if (!Part)
	{
		return;
	}
	HeldPart = nullptr;

	if (bTryPlace)
	{
		for (TActorIterator<AAssemblyStation> It(GetWorld()); It && Part->GetState() != EAssemblyPartState::Placed; ++It)
		{
			It->TryPlacePart(*Part);
		}
	}

	// Outside every socket, or rejected by the procedure: back to the tray.
	if (Part->GetState() != EAssemblyPartState::Placed)
	{
		if (AComponentTray* Tray = FindTrayOwning(*Part))
		{
			Tray->ReturnPart(*Part);
		}
		else
		{
			Part->SetState(EAssemblyPartState::InTray);
		}
	}
}
