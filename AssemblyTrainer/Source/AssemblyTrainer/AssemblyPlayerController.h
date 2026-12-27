#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AssemblyPlayerController.generated.h"

class AAssemblyPart;
class AComponentTray;
class UInputAction;
class UInputMappingContext;
enum class EAssemblySessionMode : uint8;

/**
 * Desktop input and mouse grab. Actions and mapping are built at runtime, so no input assets are needed:
 * Interact = left mouse or E, Pause = Esc or P, Training = 1, Exam = 2, and in the menus Restart = R, Menu = M.
 * The public actions are shared by the keys and the on-screen buttons.
 */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PlayerTick(float DeltaTime) override;

	void StartMode(EAssemblySessionMode Mode);

	/** Puts a held part back first; otherwise pauses or resumes. */
	void TogglePause();

	/** Only from the pause and results screens, so a stray key cannot wipe a session. */
	void RestartSession();
	void ReturnToMenu();
	void QuitGame();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void CreateInputAssets();

	/** True on the pause and results screens. */
	bool IsInMenu() const;

	void Interact();
	void InteractReleased();
	void StartTraining();
	void StartExam();

	void BeginGrab();
	/** Highlights the waiting part under the cursor. */
	void UpdateHover();
	void UpdateHeldPart();
	/** Moves the held part under the cursor, or onto its target where the station snaps it. */
	void MoveHeldPart(const FVector& CursorPoint);
	/**
	 * Drops the held part. When bTryPlace, releasing it anywhere but its own tray spot is a placement attempt.
	 * A part that is not placed returns to the tray.
	 */
	void ReleaseHeldPart(bool bTryPlace);
	AComponentTray* FindTrayOwning(AAssemblyPart& Part) const;
	/** The part under the cursor if it can be picked up, otherwise null. */
	AAssemblyPart* FindPartUnderCursor() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DesktopMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RestartAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TrainingAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ExamAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MenuAction;

	UPROPERTY(Transient)
	TObjectPtr<AAssemblyPart> HeldPart;

	UPROPERTY(Transient)
	TObjectPtr<AAssemblyPart> HoveredPart;

	/** A press and release without movement must not count as a placement. */
	FVector2D GrabCursor = FVector2D::ZeroVector;
	bool bDragging = false;

	/** Camera-facing plane through the part at grab time, used while the cursor is not over a surface. */
	FVector DragPlaneOrigin = FVector::ZeroVector;
	FVector DragPlaneNormal = FVector::ForwardVector;
};
