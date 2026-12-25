#include "AssemblySceneSetup.h"

#include "AssemblyPart.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblyStation.h"
#include "AssemblyTrainer.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ComponentTray.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DataTable.h"
#include "Engine/DirectionalLight.h"
#include "Engine/GameInstance.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "LandscapeProxy.h"

namespace
{
	const FName WorkbenchTag(TEXT("Workbench"));

	/** Height of the station above the floor, when the station is spawned here. */
	constexpr double BenchHeight = 90.0;

	/** Tray positions in station space, one per procedure step. Sized for the meshes of the motor procedure. */
	const FVector TraySlots[] = {
		FVector(0.0, -38.0, 0.0), FVector(-30.0, -38.0, 0.0), FVector(-30.0, 38.0, 0.0), FVector(0.0, 38.0, 0.0),
		FVector(-26.0, -9.0, 0.0), FVector(-26.0, -3.0, 0.0), FVector(-26.0, 3.0, 0.0), FVector(-26.0, 9.0, 0.0)
	};

	FVector GetTraySlot(int32 Index)
	{
		const int32 SlotCount = UE_ARRAY_COUNT(TraySlots);
		// Longer procedures continue in a row behind the station.
		return Index < SlotCount ? TraySlots[Index] : FVector(30.0, -54.0 + (Index - SlotCount) * 8.0, 0.0);
	}

	template <typename ActorType>
	ActorType* FindFirst(UWorld& World)
	{
		TActorIterator<ActorType> It(&World);
		return It ? *It : nullptr;
	}

	/** Box from the engine cube, which is 100 cm per side with a centred pivot. */
	void SpawnBox(UWorld& World, UStaticMesh* BoxMesh, const FVector& Center, const FVector& Size, FName Tag)
	{
		const FTransform Transform(FRotator::ZeroRotator, Center, Size / 100.0);
		if (AStaticMeshActor* Box = World.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform))
		{
			Box->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Box->GetStaticMeshComponent()->SetStaticMesh(BoxMesh);
			Box->Tags.Add(Tag);
			Box->FinishSpawning(Transform);
		}
	}

	void SpawnFloorAndBench(UWorld& World, UStaticMesh* BoxMesh, const FVector& StationLocation)
	{
		// Checked before the bench exists, because the bench is a static mesh actor too.
		const bool bHasFloor = FindFirst<AStaticMeshActor>(World) || FindFirst<ALandscapeProxy>(World);
		if (!bHasFloor)
		{
			SpawnBox(World, BoxMesh, FVector(0.0, 0.0, -5.0), FVector(1000.0, 1000.0, 10.0), TEXT("Floor"));
		}

		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			if (It->ActorHasTag(WorkbenchTag))
			{
				return;
			}
		}
		if (StationLocation.Z > 0.0)
		{
			SpawnBox(World, BoxMesh, FVector(StationLocation.X, StationLocation.Y, StationLocation.Z * 0.5),
				FVector(120.0, 140.0, StationLocation.Z), WorkbenchTag);
		}
	}

	void SpawnLights(UWorld& World)
	{
		if (!FindFirst<ADirectionalLight>(World))
		{
			const FTransform Transform(FRotator(-50.0, 30.0, 0.0));
			if (ADirectionalLight* Sun = World.SpawnActorDeferred<ADirectionalLight>(ADirectionalLight::StaticClass(), Transform))
			{
				Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
				Sun->FinishSpawning(Transform);
			}
		}

		if (!FindFirst<ASkyLight>(World))
		{
			// The sky light captures the atmosphere. Without one an empty level gives it nothing but black.
			if (!FindFirst<ASkyAtmosphere>(World))
			{
				World.SpawnActor<ASkyAtmosphere>();
			}
			if (ASkyLight* Sky = World.SpawnActorDeferred<ASkyLight>(ASkyLight::StaticClass(), FTransform::Identity))
			{
				Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
				Sky->GetLightComponent()->bRealTimeCapture = true;
				Sky->FinishSpawning(FTransform::Identity);
			}
		}
	}

	/** One part per procedure step, minus the parts already in the level. */
	void SpawnParts(UWorld& World, const UDataTable& PartTable, const FTransform& StationTransform)
	{
		const UAssemblyProcedureSubsystem* Procedure = World.GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
		if (!Procedure)
		{
			return;
		}

		TMap<FName, int32> Existing;
		for (TActorIterator<AAssemblyPart> It(&World); It; ++It)
		{
			++Existing.FindOrAdd(It->GetPartId());
		}

		const TArray<FProcedureStepRow>& Steps = Procedure->GetSteps();
		for (int32 Index = 0; Index < Steps.Num(); ++Index)
		{
			const FName PartId = Steps[Index].PartId;
			if (int32* Count = Existing.Find(PartId); Count && *Count > 0)
			{
				--*Count;
				continue;
			}
			if (!PartTable.GetRowMap().Contains(PartId))
			{
				UE_LOG(LogAssemblyTrainer, Error, TEXT("Part '%s' of step %d is not in %s."),
					*PartId.ToString(), Steps[Index].StepIndex, *PartTable.GetName());
				continue;
			}

			const FTransform Transform(StationTransform.TransformPosition(GetTraySlot(Index)));
			if (AAssemblyPart* Part = World.SpawnActorDeferred<AAssemblyPart>(AAssemblyPart::StaticClass(), Transform))
			{
				Part->SetPartRow(PartTable, PartId);
				Part->FinishSpawning(Transform);
			}
		}
	}
}

ACameraActor* AssemblySceneSetup::SpawnMissing(UWorld& World, const UDataTable* PartTable, UStaticMesh* BoxMesh)
{
	AAssemblyStation* Station = FindFirst<AAssemblyStation>(World);
	if (!Station)
	{
		Station = World.SpawnActor<AAssemblyStation>(FVector(0.0, 0.0, BenchHeight), FRotator::ZeroRotator);
	}
	const FTransform StationTransform = Station->GetActorTransform();

	SpawnFloorAndBench(World, BoxMesh, StationTransform.GetLocation());
	SpawnLights(World);

	if (PartTable)
	{
		SpawnParts(World, *PartTable, StationTransform);

		if (!FindFirst<AComponentTray>(World))
		{
			// Deferred, so the tray has its PartIds when its BeginPlay adopts the parts.
			if (AComponentTray* Tray = World.SpawnActorDeferred<AComponentTray>(AComponentTray::StaticClass(), FTransform::Identity))
			{
				Tray->SetPartIds(PartTable->GetRowNames());
				Tray->FinishSpawning(FTransform::Identity);
			}
		}
	}

	ACameraActor* Camera = FindFirst<ACameraActor>(World);
	if (!Camera)
	{
		const FTransform Transform = FTransform(FRotator(-37.6, 0.0, 0.0), FVector(-90.0, 0.0, 65.0)) * StationTransform;
		Camera = World.SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Transform);
		Camera->GetCameraComponent()->SetFieldOfView(60.f);
		Camera->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	return Camera;
}
