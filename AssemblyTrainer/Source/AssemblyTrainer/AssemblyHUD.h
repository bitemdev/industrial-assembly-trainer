#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AssemblyHUD.generated.h"

class SAssemblyScreens;

/** Puts the Slate interface on the viewport for as long as the level runs. */
UCLASS()
class ASSEMBLYTRAINER_API AAssemblyHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TSharedPtr<SAssemblyScreens> Screens;
};
