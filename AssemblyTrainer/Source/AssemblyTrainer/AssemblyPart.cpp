#include "AssemblyPart.h"

#include "AssemblyPartRow.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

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

	// Set here so it wins over the mesh asset and Blueprint settings. Parts are only ever hit by cursor traces.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AAssemblyPart::ApplyPartRow()
{
	const FAssemblyPartRow* Row = nullptr;
	if (PartRow.DataTable && !PartRow.RowName.IsNone())
	{
		Row = PartRow.GetRow<FAssemblyPartRow>(TEXT("AAssemblyPart"));
	}

	if (Row && !Row->MeshPath.IsNull())
	{
		Mesh->SetStaticMesh(Row->MeshPath.LoadSynchronous());
		Mesh->SetRelativeScale3D(Row->MeshScale);
	}

	MassKg = Row ? Row->MassKg : 0.f;
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, Row != nullptr);
}
