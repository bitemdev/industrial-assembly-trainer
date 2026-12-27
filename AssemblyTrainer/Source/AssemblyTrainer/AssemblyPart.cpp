#include "AssemblyPart.h"

#include "AssemblyMaterials.h"
#include "AssemblyPartRow.h"
#include "AssemblyTrainer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Cast finishes per part, so each one is told apart at a glance. */
	void GetFinish(FName PartId, FColor& Color, float& Roughness)
	{
		struct FFinish { const TCHAR* PartId; FColor Color; float Roughness; };
		static const FFinish Finishes[] = {
			{ TEXT("motor_housing"), FColor(104, 128, 158), 0.45f },
			{ TEXT("shaft"), FColor(208, 214, 224), 0.22f },
			{ TEXT("gasket"), FColor(206, 76, 52), 0.85f },
			{ TEXT("cover"), FColor(34, 128, 132), 0.4f },
			{ TEXT("bolt"), FColor(226, 186, 80), 0.28f }
		};

		Color = FColor(150, 150, 150);
		Roughness = 0.5f;
		for (const FFinish& Finish : Finishes)
		{
			if (PartId == Finish.PartId)
			{
				Color = Finish.Color;
				Roughness = Finish.Roughness;
			}
		}
	}
}

AAssemblyPart::AAssemblyPart()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	// Overlay materials, used for hover and held feedback, are not drawn on Nanite meshes.
	Mesh->bForceDisableNanite = true;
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

	FColor Color;
	float Roughness = 0.f;
	GetFinish(GetPartId(), Color, Roughness);
	UMaterialInstanceDynamic* Surface = AssemblyMaterials::MakeSurface(this, Color, Roughness);
	for (int32 Index = 0; Surface && Index < Mesh->GetNumMaterials(); ++Index)
	{
		Mesh->SetMaterial(Index, Surface);
	}
	HoverOverlay = AssemblyMaterials::MakeGlow(this, FColor(255, 255, 255), 0.09f, 0.5f);
	HeldOverlay = AssemblyMaterials::MakeGlow(this, FColor(245, 166, 35), 0.3f, 0.9f);
}

void AAssemblyPart::SetHighlight(EAssemblyHighlight Highlight)
{
	Mesh->SetOverlayMaterial(Highlight == EAssemblyHighlight::Hover ? HoverOverlay
		: Highlight == EAssemblyHighlight::Held || Highlight == EAssemblyHighlight::Snapped ? HeldOverlay : nullptr);
	Mesh->SetRelativeLocation(BaseOffset + FVector(0.0, 0.0, Highlight == EAssemblyHighlight::Held ? 1.5 : 0.0));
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
			BaseOffset = FVector(0.0, 0.0, -LoadedMesh->GetBoundingBox().Min.Z * Row->MeshScale.Z);
			Mesh->SetRelativeLocation(BaseOffset);
		}
	}

	FString Name = Row ? Row->DisplayName.ToString() : PartRow.RowName.ToString();
	Name = Name.Left(1) + Name.Mid(1).ToLower();
	DisplayName = FText::FromString(Name);

	MassKg = Row ? Row->MassKg : 0.f;
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, Row != nullptr);
}
