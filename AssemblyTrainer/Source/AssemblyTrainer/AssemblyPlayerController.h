#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AssemblyPlayerController.generated.h"

class AAssemblyPart;
class AComponentTray;
class UInputAction;
class UInputMappingContext;

/**
 * Desktop input and mouse grab. Actions and mapping are built at runtime, so no input assets are needed:
 * Interact = left mouse or E, Cancel = Esc, Restart = R, Training = 1, Exam = 2.
 */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void CreateInputAssets();

	void Interact();
	void InteractReleased();
	void Cancel();
	void Restart();
	void StartTraining();
	void StartExam();

	void BeginGrab();
	void UpdateHeldPart();
	/**
	 * Drops the held part. When bTryPlace, releasing it anywhere but its own tray spot is a placement attempt.
	 * A part that is not placed returns to the tray.
	 */
	void ReleaseHeldPart(bool bTryPlace);
	AComponentTray* FindTrayOwning(AAssemblyPart& Part) const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DesktopMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CancelAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RestartAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TrainingAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ExamAction;

	UPROPERTY(Transient)
	TObjectPtr<AAssemblyPart> HeldPart;

	/** A press and release without movement must not count as a placement. */
	FVector2D GrabCursor = FVector2D::ZeroVector;
	bool bDragging = false;

	/** Camera-facing plane through the part at grab time, used while the cursor is not over a surface. */
	FVector DragPlaneOrigin = FVector::ZeroVector;
	FVector DragPlaneNormal = FVector::ForwardVector;
};
