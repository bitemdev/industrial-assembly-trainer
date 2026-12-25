#include "AssemblySocketComponent.h"

UAssemblySocketComponent::UAssemblySocketComponent()
{
	InitSphereRadius(3.f);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
}

void UAssemblySocketComponent::SetTraceable(bool bTraceable)
{
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetCollisionEnabled(bTraceable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

bool UAssemblySocketComponent::Contains(const FVector& WorldLocation) const
{
	return FVector::DistSquared(GetComponentLocation(), WorldLocation) <= FMath::Square(GetScaledSphereRadius());
}
