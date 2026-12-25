#include "ComponentTray.h"

#include "AssemblyPart.h"
#include "AssemblyTrainer.h"
#include "Components/StaticMeshComponent.h"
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

bool AComponentTray::IsOverHome(const AAssemblyPart& Part) const
{
	const FTransform* Home = HomeTransforms.Find(const_cast<AAssemblyPart*>(&Part));
	if (!Home)
	{
		return false;
	}

	// The footprint of the part, widened so small parts such as bolts are not fiddly to put back.
	const FVector Extent = Part.GetMeshComponent()->Bounds.BoxExtent;
	const FVector Offset = Part.GetActorLocation() - Home->GetLocation();
	return FMath::Abs(Offset.X) <= FMath::Max(Extent.X, 4.0) && FMath::Abs(Offset.Y) <= FMath::Max(Extent.Y, 4.0);
}

void AComponentTray::ReturnPart(AAssemblyPart& Part)
{
	if (const FTransform* Home = HomeTransforms.Find(&Part))
	{
		Part.SetActorTransform(*Home);
		Part.SetState(EAssemblyPartState::InTray);
	}
}

void AComponentTray::ReturnAll()
{
	for (const TPair<TWeakObjectPtr<AAssemblyPart>, FTransform>& Home : HomeTransforms)
	{
		if (AAssemblyPart* Part = Home.Key.Get())
		{
			ReturnPart(*Part);
		}
	}
}

void AComponentTray::GetSlotLabels(TArray<TPair<FVector, FText>>& OutLabels) const
{
	struct FGroup
	{
		FBox Area = FBox(ForceInit);
		FText Name;
		int32 Count = 0;
	};
	TMap<FName, FGroup> Groups;

	for (const TPair<TWeakObjectPtr<AAssemblyPart>, FTransform>& Home : HomeTransforms)
	{
		if (const AAssemblyPart* Part = Home.Key.Get())
		{
			const FVector Extent = Part->GetMeshComponent()->Bounds.BoxExtent;
			const FVector Location = Home.Value.GetLocation();
			FGroup& Group = Groups.FindOrAdd(Part->GetPartId());
			Group.Area += FBox(Location - FVector(Extent.X, Extent.Y, 0.0), Location + FVector(Extent.X, Extent.Y, 0.0));
			Group.Name = Part->GetDisplayName();
			++Group.Count;
		}
	}

	for (const TPair<FName, FGroup>& Group : Groups)
	{
		// The camera looks along +X, so the smallest X is the near edge.
		const FVector Point(Group.Value.Area.Min.X - 3.0, Group.Value.Area.GetCenter().Y, Group.Value.Area.Min.Z);
		OutLabels.Emplace(Point, Group.Value.Count > 1
			? FText::FromString(FString::Printf(TEXT("%s \u00D7%d"), *Group.Value.Name.ToString(), Group.Value.Count))
			: Group.Value.Name);
	}
}
