#include "AssemblyHUD.h"

#include "AssemblyPlayerController.h"
#include "AssemblyScreens.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

void AAssemblyHUD::BeginPlay()
{
	Super::BeginPlay();

	AAssemblyPlayerController* Player = Cast<AAssemblyPlayerController>(GetOwningPlayerController());
	if (Player && GEngine && GEngine->GameViewport)
	{
		SAssignNew(Screens, SAssemblyScreens).Player(Player);
		GEngine->GameViewport->AddViewportWidgetContent(Screens.ToSharedRef());
	}
}

void AAssemblyHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Screens && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Screens.ToSharedRef());
	}
	Screens.Reset();
	Super::EndPlay(EndPlayReason);
}
