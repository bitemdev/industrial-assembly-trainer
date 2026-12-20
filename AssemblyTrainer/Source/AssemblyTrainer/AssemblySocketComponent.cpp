#include "AssemblySocketComponent.h"

UAssemblySocketComponent::UAssemblySocketComponent()
{
	InitSphereRadius(3.f);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
}

bool UAssemblySocketComponent::Contains(const FVector& WorldLocation) const
{
	return FVector::DistSquared(GetComponentLocation(), WorldLocation) <= FMath::Square(GetScaledSphereRadius());
}
