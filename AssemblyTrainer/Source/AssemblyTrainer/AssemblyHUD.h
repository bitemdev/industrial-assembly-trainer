#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AssemblyHUD.generated.h"

class UAssemblyProcedureSubsystem;

/** Canvas HUD: start screen, step prompt with timer and error counter, arrow over the target, error flash, results screen. */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void UpdateErrorFlash(const UAssemblyProcedureSubsystem& Procedure);
	void DrawStartScreen(const UAssemblyProcedureSubsystem& Procedure);
	void DrawTargetArrow();
	void DrawRunning(const UAssemblyProcedureSubsystem& Procedure);
	void DrawResults(const UAssemblyProcedureSubsystem& Procedure, float Score, const FString& MetricsPath);

	void DrawCentered(const FString& Text, float Y, const FLinearColor& Color, float Scale = 1.f);
	void DrawDim(float Alpha);

	UPROPERTY(EditDefaultsOnly, Category = "Feedback", meta = (Units = "s"))
	float ErrorFlashSeconds = 0.5f;

	int32 LastErrorCount = INDEX_NONE;
	float ErrorFlashStartTime = -1000.f;
};
