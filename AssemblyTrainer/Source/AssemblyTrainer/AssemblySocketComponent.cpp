#include "AssemblySocketComponent.h"

UAssemblySocketComponent::UAssemblySocketComponent()
{
	InitSphereRadius(6.f);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
}

bool UAssemblySocketComponent::Contains(const FVector& WorldLocation) const
{
	return FVector::DistSquared2D(GetComponentLocation(), WorldLocation) <= FMath::Square(GetScaledSphereRadius());
}
