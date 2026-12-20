#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AssemblyPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

/** Desktop input entry point. The action and mapping assets are assigned in a Blueprint subclass. */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DesktopMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CancelAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RestartAction;

private:
	void Interact();
	void Cancel();
	void Restart();
};
