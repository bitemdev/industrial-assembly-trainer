#include "AssemblyPart.h"

#include "AssemblyPartRow.h"
#include "AssemblyTrainer.h"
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

void AAssemblyPart::SetPartRow(const UDataTable& Table, FName RowName)
{
	PartRow.DataTable = &Table;
	PartRow.RowName = RowName;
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
		// Not LoadSynchronous: the imported table holds package paths without the asset name, which a soft
		// pointer resolves to the package instead of the mesh. LoadObject completes the name.
		UStaticMesh* RowMesh = LoadObject<UStaticMesh>(nullptr, *Row->MeshPath.ToString());
		if (!RowMesh)
		{
			UE_LOG(LogAssemblyTrainer, Error, TEXT("Mesh '%s' of part '%s' could not be loaded."),
				*Row->MeshPath.ToString(), *PartRow.RowName.ToString());
		}
		Mesh->SetStaticMesh(RowMesh);
		Mesh->SetRelativeScale3D(Row->MeshScale);

		// The imported meshes have centred pivots. Lift them so the actor origin is the base of the part.
		if (const UStaticMesh* LoadedMesh = Mesh->GetStaticMesh())
		{
			Mesh->SetRelativeLocation(FVector(0.0, 0.0, -LoadedMesh->GetBoundingBox().Min.Z * Row->MeshScale.Z));
		}
	}

	MassKg = Row ? Row->MassKg : 0.f;
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, Row != nullptr);
}
