#include "AssemblyPart.h"

#include "AssemblyPartRow.h"
#include "Components/StaticMeshComponent.h"

AAssemblyPart::AAssemblyPart()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
}

void AAssemblyPart::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyPartRow();
}

void AAssemblyPart::BeginPlay()
{
	Super::BeginPlay();
	// Placed actors do not rerun construction in packaged builds, so read the table again.
	ApplyPartRow();
}

void AAssemblyPart::ApplyPartRow()
{
	const FAssemblyPartRow* Row = nullptr;
	if (PartRow.DataTable && !PartRow.RowName.IsNone())
	{
		Row = PartRow.GetRow<FAssemblyPartRow>(TEXT("AAssemblyPart"));
	}

	MassKg = Row ? Row->MassKg : 0.f;
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, Row != nullptr);
}
