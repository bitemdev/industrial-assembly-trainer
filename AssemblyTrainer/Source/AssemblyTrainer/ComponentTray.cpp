#include "ComponentTray.h"

#include "AssemblyPart.h"
#include "AssemblyTrainer.h"
#include "EngineUtils.h"

AComponentTray::AComponentTray()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AComponentTray::BeginPlay()
{
	Super::BeginPlay();

	for (TActorIterator<AAssemblyPart> It(GetWorld()); It; ++It)
	{
		if (PartIds.Contains(It->GetPartId()))
		{
			It->SetState(EAssemblyPartState::InTray);
			HomeTransforms.Add(*It, It->GetActorTransform());
		}
	}

	if (HomeTransforms.IsEmpty())
	{
		UE_LOG(LogAssemblyTrainer, Warning, TEXT("%s adopted no parts. Check PartIds and the parts placed in the level."), *GetName());
	}
}

bool AComponentTray::OwnsPart(AAssemblyPart& Part) const
{
	return HomeTransforms.Contains(&Part);
}

void AComponentTray::ReturnPart(AAssemblyPart& Part)
{
	if (const FTransform* Home = HomeTransforms.Find(&Part))
	{
		Part.SetActorTransform(*Home);
		Part.SetState(EAssemblyPartState::InTray);
	}
}
