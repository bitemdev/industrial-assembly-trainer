#include "AssemblyStation.h"

#include "AssemblyPart.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblySocketComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"

AAssemblyStation::AAssemblyStation()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Starting offsets in cm for the placeholder sizes in the roadmap. Tune them in the Blueprint.
	AddDefaultSocket(TEXT("socket_housing"), FVector(0.f, 0.f, 0.f));
	AddDefaultSocket(TEXT("socket_shaft"), FVector(0.f, 0.f, 1.f));
	AddDefaultSocket(TEXT("socket_gasket"), FVector(0.f, 0.f, 10.f));
	AddDefaultSocket(TEXT("socket_cover"), FVector(0.f, 0.f, 10.2f));
	AddDefaultSocket(TEXT("socket_bolt_01"), FVector(5.5f, 5.5f, 9.2f));
	AddDefaultSocket(TEXT("socket_bolt_02"), FVector(-5.5f, -5.5f, 9.2f));
	AddDefaultSocket(TEXT("socket_bolt_03"), FVector(5.5f, -5.5f, 9.2f));
	AddDefaultSocket(TEXT("socket_bolt_04"), FVector(-5.5f, 5.5f, 9.2f));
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
	PlaceOverlappingParts();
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
	const FProcedureStepRow* Step = Procedure && Procedure->IsSessionRunning() ? Procedure->GetCurrentStep() : nullptr;

	ActiveSocket = nullptr;
	TInlineComponentArray<UAssemblySocketComponent*> Sockets(this);
	for (UAssemblySocketComponent* Socket : Sockets)
	{
		const bool bActive = Step && Socket->SocketId == Step->TargetSocketId;
		Socket->SetTraceable(bActive);
		if (bActive)
		{
			ActiveSocket = Socket;
		}
	}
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

	// Sockets can overlap (gasket and cover are 2 mm apart), so distance alone cannot pick one.
	// Prefer the socket the procedure expects for this part, now or later, then the nearest.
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
			: 2;
		const double Distance = FVector::DistSquared(Socket->GetComponentLocation(), PartLocation);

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
