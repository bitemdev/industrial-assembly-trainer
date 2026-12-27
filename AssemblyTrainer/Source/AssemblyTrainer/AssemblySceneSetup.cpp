#include "AssemblySceneSetup.h"

#include "AssemblyMaterials.h"
#include "AssemblyPart.h"
#include "AssemblyPartRow.h"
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
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Height of the station above the floor, when the station is spawned here. */
	constexpr double BenchHeight = 90.0;

	/** A marked space in the tray, in station space: where the part waits and the compartment around it. */
	struct FTraySlot
	{
		FVector2D Home;
		FVector2D Center;
		FVector2D Size;
	};

	/** Compartments of different sizes, filled by PlanTray. X points away from the camera. */
	// The large compartments reach further forward than their part, which leaves room for the caption.
	const FTraySlot TraySlots[] = {
		{ { 7.0, -35.0 }, { 4.0, -35.0 }, { 40.0, 24.0 } },      // Housing
		{ { -24.0, 46.0 }, { -27.0, 46.0 }, { 20.0, 10.0 } },    // Shaft
		{ { -32.0, -35.0 }, { -35.0, -35.0 }, { 36.0, 24.0 } },  // Gasket
		{ { 7.0, 35.0 }, { 4.0, 35.0 }, { 40.0, 24.0 } },        // Cover
		{ { -23.0, 27.0 }, { -23.0, 27.0 }, { 10.0, 8.0 } },     // Bolts
		{ { -23.0, 35.0 }, { -23.0, 35.0 }, { 10.0, 8.0 } },
		{ { -33.0, 27.0 }, { -33.0, 27.0 }, { 10.0, 8.0 } },
		{ { -33.0, 35.0 }, { -33.0, 35.0 }, { 10.0, 8.0 } }
	};

	/** A part to spawn and the compartment where it waits. */
	struct FTrayEntry
	{
		FName PartId;
		int32 TrayOrder;
		FVector2D Footprint;
		FTraySlot Slot;
	};

	/**
	 * One part per procedure step. In TrayOrder, each takes the first free compartment its mesh fits, so the
	 * layout does not depend on the step order. Parts that fit none wait in a row behind the station.
	 */
	TArray<FTrayEntry> PlanTray(const UAssemblyProcedureSubsystem& Procedure, const UDataTable& PartTable)
	{
		TArray<FTrayEntry> Entries;
		for (const FProcedureStepRow& Step : Procedure.GetSteps())
		{
			const FAssemblyPartRow* Row = PartTable.FindRow<FAssemblyPartRow>(Step.PartId, TEXT("AssemblySceneSetup"), false);
			if (!Row)
			{
				UE_LOG(LogAssemblyTrainer, Error, TEXT("Part '%s' of step %d is not in %s."),
					*Step.PartId.ToString(), Step.StepIndex, *PartTable.GetName());
				continue;
			}

			// LoadObject for the reason given in AAssemblyPart::ApplyPartRow, which reports a missing mesh.
			const UStaticMesh* Mesh = Row->MeshPath.IsNull() ? nullptr
				: LoadObject<UStaticMesh>(nullptr, *Row->MeshPath.ToString());
			const FVector Size = Mesh ? Mesh->GetBoundingBox().GetSize() * Row->MeshScale : FVector::ZeroVector;
			Entries.Add({ Step.PartId, Row->TrayOrder, FVector2D(Size.X, Size.Y), {} });
		}
		Entries.StableSort([](const FTrayEntry& A, const FTrayEntry& B) { return A.TrayOrder < B.TrayOrder; });

		bool bTaken[UE_ARRAY_COUNT(TraySlots)] = {};
		int32 Overflow = 0;
		for (FTrayEntry& Entry : Entries)
		{
			int32 Index = 0;
			while (Index < UE_ARRAY_COUNT(TraySlots)
				&& (bTaken[Index] || Entry.Footprint.X > TraySlots[Index].Size.X || Entry.Footprint.Y > TraySlots[Index].Size.Y))
			{
				++Index;
			}
			if (Index < UE_ARRAY_COUNT(TraySlots))
			{
				bTaken[Index] = true;
				Entry.Slot = TraySlots[Index];
			}
			else
			{
				const FVector2D Spot(28.0, -54.0 + Overflow++ * 10.0);
				Entry.Slot = { Spot, Spot, { 10.0, 10.0 } };
			}
		}
		return Entries;
	}

	template <typename ActorType>
	ActorType* FindFirst(UWorld& World)
	{
		TActorIterator<ActorType> It(&World);
		return It ? *It : nullptr;
	}

	/** Spawns the set dressing. Positions are relative to the station: X away from the camera, Z up from the bench top. */
	struct FSetBuilder
	{
		UWorld& World;
		FVector Origin;

		void Shape(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FColor& Color, float Roughness,
			const FRotator& Rotation = FRotator::ZeroRotator) const
		{
			const FTransform Transform(Rotation, Origin + Center, Size / 100.0);
			if (AStaticMeshActor* Actor = World.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform))
			{
				UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
				Component->SetMobility(EComponentMobility::Movable);
				Component->SetStaticMesh(Mesh);
				Component->SetMaterial(0, AssemblyMaterials::MakeSurface(Actor, Color, Roughness));
				Actor->FinishSpawning(Transform);
			}
		}

		void Box(const FVector& Center, const FVector& Size, const FColor& Color, float Roughness = 0.7f) const
		{
			Shape(AssemblyMaterials::CubeMesh(), Center, Size, Color, Roughness);
		}
	};

	const FColor Concrete(92, 92, 90);
	const FColor WallPaint(74, 88, 100);
	const FColor Pegboard(176, 160, 132);
	const FColor Wood(146, 116, 86);
	const FColor Steel(58, 64, 72);
	const FColor ToolSteel(120, 128, 138);
	const FColor Rubber(34, 38, 44);
	const FColor TrayFloor(44, 50, 58);
	const FColor TrayRim(96, 106, 118);
	const FColor SafetyYellow(245, 166, 35);

	void BuildWorkshop(const FSetBuilder& Set)
	{
		const double Floor = -Set.Origin.Z;

		// Floor, back wall and a skirting line.
		Set.Box({ 0.0, 0.0, Floor - 5.0 }, { 900.0, 900.0, 10.0 }, Concrete, 0.85f);
		Set.Box({ 45.0, 0.0, Floor + 150.0 }, { 10.0, 700.0, 300.0 }, WallPaint, 0.9f);
		Set.Box({ 39.5, 0.0, 1.5 }, { 1.0, 700.0, 3.0 }, Steel, 0.5f);

		// Workbench: wooden top on a steel frame with a lower shelf.
		Set.Box({ -10.0, 0.0, -3.0 }, { 100.0, 136.0, 6.0 }, Wood, 0.55f);
		Set.Box({ -58.5, 0.0, -8.0 }, { 3.0, 132.0, 4.0 }, Steel, 0.4f);
		for (const double X : { -54.0, 34.0 })
		{
			for (const double Y : { -62.0, 62.0 })
			{
				Set.Box({ X, Y, (Floor - 6.0) * 0.5 }, { 6.0, 6.0, -Floor - 6.0 }, Steel, 0.4f);
			}
		}
		Set.Box({ -10.0, 0.0, Floor + 25.0 }, { 92.0, 128.0, 3.0 }, Steel, 0.5f);

		// Pegboard with a few tools on it.
		Set.Box({ 39.0, 0.0, 19.0 }, { 2.0, 112.0, 30.0 }, Pegboard, 0.8f);
		Set.Box({ 37.6, 0.0, 34.5 }, { 1.0, 116.0, 2.0 }, Steel, 0.4f);
		const FRotator Flat(90.0, 0.0, 0.0);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			// Spanners, longest first.
			const double Y = -46.0 + Index * 6.0;
			const double Length = 15.0 - Index * 1.5;
			Set.Box({ 37.2, Y, 22.0 - Length * 0.5 }, { 1.2, 2.0, Length }, ToolSteel, 0.3f);
			Set.Shape(AssemblyMaterials::CylinderMesh(), { 37.2, Y, 23.0 }, { 4.6, 4.6, 1.2 }, ToolSteel, 0.3f, Flat);
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			// Screwdrivers.
			const double Y = 20.0 + Index * 7.0;
			Set.Shape(AssemblyMaterials::CylinderMesh(), { 37.0, Y, 20.0 }, { 3.2, 3.2, 8.0 }, SafetyYellow, 0.4f);
			Set.Shape(AssemblyMaterials::CylinderMesh(), { 37.0, Y, 12.0 }, { 1.0, 1.0, 9.0 }, ToolSteel, 0.3f);
		}
		// Parts bins on a short shelf.
		Set.Box({ 36.0, 50.0, 9.0 }, { 8.0, 18.0, 1.5 }, Steel, 0.4f);
		Set.Box({ 36.0, 45.5, 13.0 }, { 6.0, 7.0, 6.0 }, FColor(38, 110, 118), 0.5f);
		Set.Box({ 36.0, 54.0, 13.0 }, { 6.0, 7.0, 6.0 }, FColor(168, 70, 54), 0.5f);

		// Hazard strip along the front edge.
		for (int32 Index = 0; Index < 27; ++Index)
		{
			Set.Box({ -55.5, -65.0 + Index * 5.0, 0.0 }, { 2.5, 5.0, 0.2 }, Index % 2 ? Rubber : SafetyYellow, 0.6f);
		}

		// Assembly mat with yellow corner marks.
		Set.Box({ 0.0, 0.0, -0.35 }, { 40.0, 30.0, 0.9 }, Rubber, 0.8f);
		for (const double X : { -1.0, 1.0 })
		{
			for (const double Y : { -1.0, 1.0 })
			{
				Set.Box({ X * 18.0, Y * 14.0, 0.0 }, { 5.0, 1.0, 0.5 }, SafetyYellow, 0.5f);
				Set.Box({ X * 20.0, Y * 12.0, 0.0 }, { 1.0, 5.0, 0.5 }, SafetyYellow, 0.5f);
			}
		}
	}

	/** A shallow compartment for each part: a dark floor flush with the bench and a low rim. */
	void BuildTray(const FSetBuilder& Set, const TArray<FTrayEntry>& Entries)
	{
		for (const FTrayEntry& Entry : Entries)
		{
			const FTraySlot& Slot = Entry.Slot;
			const FVector2D Half = Slot.Size * 0.5;
			Set.Box({ Slot.Center.X, Slot.Center.Y, -0.35 }, { Slot.Size.X, Slot.Size.Y, 0.9 }, TrayFloor, 0.75f);
			for (const double Side : { -1.0, 1.0 })
			{
				Set.Box({ Slot.Center.X + Side * Half.X, Slot.Center.Y, 0.5 }, { 0.6, Slot.Size.Y + 0.6, 1.2 }, TrayRim, 0.45f);
				Set.Box({ Slot.Center.X, Slot.Center.Y + Side * Half.Y, 0.5 }, { Slot.Size.X + 0.6, 0.6, 1.2 }, TrayRim, 0.45f);
			}
		}
	}

	void SpawnDirectionalLight(UWorld& World, const FRotator& Rotation, const FColor& Color, float Lux, bool bKey)
	{
		const FTransform Transform(Rotation);
		ADirectionalLight* Light = World.SpawnActorDeferred<ADirectionalLight>(ADirectionalLight::StaticClass(), Transform);
		if (!Light)
		{
			return;
		}
		UDirectionalLightComponent* Component = CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetIntensity(Lux);
		Component->SetLightColor(FLinearColor::FromSRGBColor(Color));
		Component->SetCastShadows(bKey);
		// A wide source softens the shadow edges.
		Component->LightSourceAngle = 4.f;
		Component->SetAtmosphereSunLight(bKey);
		Component->ForwardShadingPriority = bKey ? 1 : 0;
		Light->FinishSpawning(Transform);
		// The light has a tilt of its own that the spawn transform adds to, so set the direction afterwards.
		Light->SetActorRotation(Rotation);
	}

	/** Warm key from the front left, cool fill from the right and a little sky for the shadows. */
	void SpawnLights(UWorld& World)
	{
		if (FindFirst<ADirectionalLight>(World))
		{
			return;
		}
		SpawnDirectionalLight(World, FRotator(-52.0, 35.0, 0.0), FColor(255, 222, 184), 3.8f, true);
		SpawnDirectionalLight(World, FRotator(-30.0, -55.0, 0.0), FColor(178, 205, 255), 1.0f, false);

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
				Sky->GetLightComponent()->SetIntensity(0.8f);
				Sky->FinishSpawning(FTransform::Identity);
			}
		}
	}

	ACameraActor* SpawnCamera(UWorld& World, const FTransform& StationTransform)
	{
		const FTransform Transform = FTransform(FRotator(-40.0, 0.0, 0.0), FVector(-144.0, 0.0, 114.0)) * StationTransform;
		ACameraActor* Camera = World.SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Transform);
		UCameraComponent* View = Camera->GetCameraComponent();
		View->SetFieldOfView(46.f);
		View->bConstrainAspectRatio = false;

		// Fixed exposure, so the picture does not drift as parts move.
		FPostProcessSettings& Settings = View->PostProcessSettings;
		Settings.bOverride_AutoExposureMethod = true;
		Settings.AutoExposureMethod = AEM_Manual;
		Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Settings.AutoExposureApplyPhysicalCameraExposure = false;
		Settings.bOverride_AutoExposureBias = true;
		Settings.AutoExposureBias = 0.f;
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = 0.3f;
		return Camera;
	}

	/** The planned parts, minus the ones already in the level. */
	void SpawnParts(UWorld& World, const UDataTable& PartTable, const TArray<FTrayEntry>& Entries,
		const FTransform& StationTransform)
	{
		TMap<FName, int32> Existing;
		for (TActorIterator<AAssemblyPart> It(&World); It; ++It)
		{
			++Existing.FindOrAdd(It->GetPartId());
		}

		for (const FTrayEntry& Entry : Entries)
		{
			if (int32* Count = Existing.Find(Entry.PartId); Count && *Count > 0)
			{
				--*Count;
				continue;
			}

			const FVector2D Home = Entry.Slot.Home;
			const FTransform Transform(StationTransform.TransformPosition(FVector(Home.X, Home.Y, 0.0)));
			if (AAssemblyPart* Part = World.SpawnActorDeferred<AAssemblyPart>(AAssemblyPart::StaticClass(), Transform))
			{
				Part->SetPartRow(PartTable, Entry.PartId);
				Part->FinishSpawning(Transform);
			}
		}
	}
}

ACameraActor* AssemblySceneSetup::SpawnMissing(UWorld& World, const UDataTable* PartTable)
{
	AAssemblyStation* Station = FindFirst<AAssemblyStation>(World);
	if (!Station)
	{
		Station = World.SpawnActor<AAssemblyStation>(FVector(0.0, 0.0, BenchHeight), FRotator::ZeroRotator);
	}
	const FTransform StationTransform = Station->GetActorTransform();
	const UAssemblyProcedureSubsystem* Procedure = World.GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	const TArray<FTrayEntry> Tray = Procedure && PartTable ? PlanTray(*Procedure, *PartTable) : TArray<FTrayEntry>();

	// A level with its own geometry keeps it. The set is built for an unrotated station.
	if (!FindFirst<AStaticMeshActor>(World))
	{
		const FSetBuilder Set{ World, StationTransform.GetLocation() };
		BuildWorkshop(Set);
		BuildTray(Set, Tray);
	}
	SpawnLights(World);

	if (PartTable)
	{
		SpawnParts(World, *PartTable, Tray, StationTransform);

		if (!FindFirst<AComponentTray>(World))
		{
			// Deferred, so the tray has its PartIds when its BeginPlay adopts the parts.
			if (AComponentTray* TrayActor = World.SpawnActorDeferred<AComponentTray>(AComponentTray::StaticClass(), FTransform::Identity))
			{
				TrayActor->SetPartIds(PartTable->GetRowNames());
				TrayActor->FinishSpawning(FTransform::Identity);
			}
		}
	}

	ACameraActor* Camera = FindFirst<ACameraActor>(World);
	return Camera ? Camera : SpawnCamera(World, StationTransform);
}
