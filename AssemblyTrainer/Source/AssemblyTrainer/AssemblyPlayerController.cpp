#include "AssemblyPlayerController.h"

#include "AssemblyTrainer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"

void AAssemblyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// The subsystem belongs to the local player, so it is null on a non-local controller.
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!InputSubsystem)
	{
		return;
	}

	if (!DesktopMappingContext)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("%s has no DesktopMappingContext assigned."), *GetName());
		return;
	}

	InputSubsystem->AddMappingContext(DesktopMappingContext, 0);
}

void AAssemblyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput = CastChecked<UEnhancedInputComponent>(InputComponent);

	if (!InteractAction || !CancelAction || !RestartAction)
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("%s has unassigned input actions."), *GetName());
	}

	// Started fires once per press, not every frame while held.
	if (InteractAction)
	{
		EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ThisClass::Interact);
	}
	if (CancelAction)
	{
		EnhancedInput->BindAction(CancelAction, ETriggerEvent::Started, this, &ThisClass::Cancel);
	}
	if (RestartAction)
	{
		EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &ThisClass::Restart);
	}
}

void AAssemblyPlayerController::Interact()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Interact"));
}

void AAssemblyPlayerController::Cancel()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Cancel"));
}

void AAssemblyPlayerController::Restart()
{
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Restart"));
}
