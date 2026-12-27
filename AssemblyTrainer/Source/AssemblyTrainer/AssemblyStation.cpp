#include "AssemblyStation.h"

#include "AssemblyMaterials.h"
#include "AssemblyPart.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblySocketComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Horizontal distance in cm within which the expected part snaps. Wider than a socket, so it helps the drop. */
	constexpr double SnapDistance = 10.0;
}

AAssemblyStation::AAssemblyStation()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Ghost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ghost"));
	Ghost->SetupAttachment(GetRootComponent());
	Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ghost->SetCastShadow(false);
	Ghost->SetVisibility(false);
	// Nanite cannot draw translucent materials.
	Ghost->bForceDisableNanite = true;

	// Base of each part in cm, from the slot table in roadmap.md (which lists the centres).
	AddDefaultSocket(TEXT("socket_housing"), FVector(0.f, 0.f, 0.f));
	AddDefaultSocket(TEXT("socket_shaft"), FVector(0.f, 0.f, 0.f));
	AddDefaultSocket(TEXT("socket_gasket"), FVector(0.f, 0.f, 12.f));
	AddDefaultSocket(TEXT("socket_cover"), FVector(0.f, 0.f, 13.f));
	AddDefaultSocket(TEXT("socket_bolt_01"), FVector(12.f, 7.f, 15.f));
	AddDefaultSocket(TEXT("socket_bolt_02"), FVector(-12.f, 7.f, 15.f));
	AddDefaultSocket(TEXT("socket_bolt_03"), FVector(-12.f, -7.f, 15.f));
	AddDefaultSocket(TEXT("socket_bolt_04"), FVector(12.f, -7.f, 15.f));
}

void AAssemblyStation::AddDefaultSocket(FName SocketId, const FVector& Location)
{
	UAssemblySocketComponent* Socket = CreateDefaultSubobject<UAssemblySocketComponent>(SocketId);
	Socket->SetupAttachment(GetRootComponent());
	Socket->SetRelativeLocation(Location);
	Socket->SocketId = SocketId;
}

void AAssemblyStation::BeginPlay()
{
	Super::BeginPlay();
	GhostMaterial = AssemblyMaterials::MakeGlow(this, FColor(245, 166, 35), 0.25f, 0.6f);
	PlaceOverlappingParts();
}

void AAssemblyStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (ActiveSocket && GhostMaterial)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.f);
		GhostMaterial->SetScalarParameterValue(TEXT("Alpha"), 0.18f + 0.27f * Pulse);
		GhostMaterial->SetScalarParameterValue(TEXT("Glow"), 0.4f + 0.6f * Pulse);
	}
}

void AAssemblyStation::PlaceOverlappingParts()
{
	// A part that starts inside a socket counts as a placement attempt.
	for (TActorIterator<AAssemblyPart> It(GetWorld()); It; ++It)
	{
		TryPlacePart(**It);
	}
	RefreshActiveSocket();
}

void AAssemblyStation::RefreshActiveSocket()
{
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	// Exam gives no guidance, so it has no active socket to highlight.
	const bool bGuided = Procedure && Procedure->IsSessionRunning() && Procedure->GetMode() == EAssemblySessionMode::Training;
	const FProcedureStepRow* Step = bGuided ? Procedure->GetCurrentStep() : nullptr;

	ActiveSocket = nullptr;
	TInlineComponentArray<UAssemblySocketComponent*> Sockets(this);
	for (UAssemblySocketComponent* Socket : Sockets)
	{
		const bool bActive = Step && Socket->SocketId == Step->TargetSocketId;
		if (bActive)
		{
			ActiveSocket = Socket;
		}
	}
	RefreshGhost(ActiveSocket ? Step->PartId : NAME_None);
}

void AAssemblyStation::RefreshGhost(FName PartId)
{
	Ghost->SetVisibility(false);
	Ghost->SetStaticMesh(nullptr);
	if (PartId.IsNone())
	{
		return;
	}

	// Any part with this id has the mesh, scale and pivot offset the placed one will have.
	for (TActorIterator<AAssemblyPart> It(GetWorld()); It; ++It)
	{
		const UStaticMeshComponent* PartMesh = It->GetMeshComponent();
		if (It->GetPartId() != PartId || !PartMesh->GetStaticMesh())
		{
			continue;
		}

		Ghost->SetStaticMesh(PartMesh->GetStaticMesh());
		for (int32 Index = 0; Index < Ghost->GetNumMaterials(); ++Index)
		{
			Ghost->SetMaterial(Index, GhostMaterial);
		}
		Ghost->SetWorldLocation(ActiveSocket->GetComponentLocation() + PartMesh->GetRelativeLocation());
		// Slightly oversized, so it does not fight with surfaces it shares.
		Ghost->SetWorldScale3D(PartMesh->GetRelativeScale3D() * 1.03);
		Ghost->SetVisibility(true);
		return;
	}
}

bool AAssemblyStation::GetTargetPoint(FVector& OutPoint) const
{
	if (!ActiveSocket)
	{
		return false;
	}

	OutPoint = Ghost->GetStaticMesh()
		? Ghost->Bounds.Origin + FVector(0.0, 0.0, Ghost->Bounds.BoxExtent.Z)
		: ActiveSocket->GetComponentLocation();
	return true;
}

bool AAssemblyStation::GetSnapPoint(const AAssemblyPart& Part, const FVector& Location, FVector& OutPoint) const
{
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	const FProcedureStepRow* Step = Procedure ? Procedure->GetCurrentStep() : nullptr;
	if (!ActiveSocket || !Step || Part.GetPartId() != Step->PartId
		|| FVector::DistSquared2D(ActiveSocket->GetComponentLocation(), Location) > FMath::Square(SnapDistance))
	{
		return false;
	}

	OutPoint = ActiveSocket->GetComponentLocation();
	return true;
}

bool AAssemblyStation::TryPlacePart(AAssemblyPart& Part)
{
	UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	if (!Procedure || !Procedure->IsSessionRunning() || !Procedure->GetCurrentStep()
		|| Part.GetState() == EAssemblyPartState::Placed)
	{
		return false;
	}

	const FVector PartLocation = Part.GetActorLocation();
	const UAssemblySocketComponent* Target = nullptr;
	int32 TargetRank = MAX_int32;
	double TargetDistance = MAX_dbl;

	// Sockets stack on each other (housing, shaft, gasket and cover share one spot), so distance alone cannot
	// pick one. Prefer the pair the procedure expects, now or later, then the active socket, then the nearest.
	TInlineComponentArray<UAssemblySocketComponent*> Sockets(this);
	for (const UAssemblySocketComponent* Socket : Sockets)
	{
		if (!Socket->Contains(PartLocation))
		{
			continue;
		}

		const EAssemblyPlacementResult Result = Procedure->EvaluatePlacement(Part.GetPartId(), Socket->SocketId);
		const int32 Rank = Result == EAssemblyPlacementResult::Ok ? 0
			: Result == EAssemblyPlacementResult::WrongOrder ? 1
			: Result == EAssemblyPlacementResult::WrongPart ? 2
			: 3;
		const double Distance = FVector::DistSquared2D(Socket->GetComponentLocation(), PartLocation);

		if (Rank < TargetRank || (Rank == TargetRank && Distance < TargetDistance))
		{
			Target = Socket;
			TargetRank = Rank;
			TargetDistance = Distance;
		}
	}

	if (!Target)
	{
		return false;
	}

	if (Procedure->SubmitPlacement(Part.GetPartId(), Target->SocketId) == EAssemblyPlacementResult::Ok)
	{
		Part.SetState(EAssemblyPartState::Placed);
		Part.SetActorLocation(Target->GetComponentLocation());
		RefreshActiveSocket();
	}
	return true;
}
