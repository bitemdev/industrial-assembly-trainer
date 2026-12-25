#include "AssemblyMaterials.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	UMaterialInstanceDynamic* MakeInstance(UObject* Outer, const TCHAR* ParentPath, const FColor& Color)
	{
		UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, ParentPath);
		UMaterialInstanceDynamic* Instance = Parent ? UMaterialInstanceDynamic::Create(Parent, Outer) : nullptr;
		if (Instance)
		{
			Instance->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
		}
		return Instance;
	}
}

UMaterialInstanceDynamic* AssemblyMaterials::MakeSurface(UObject* Outer, const FColor& Color, float Roughness)
{
	UMaterialInstanceDynamic* Instance = MakeInstance(Outer, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), Color);
	if (Instance)
	{
		Instance->SetScalarParameterValue(TEXT("Roughness"), Roughness);
	}
	return Instance;
}

UMaterialInstanceDynamic* AssemblyMaterials::MakeGlow(UObject* Outer, const FColor& Color, float Alpha, float Glow)
{
	UMaterialInstanceDynamic* Instance = MakeInstance(Outer, TEXT("/Game/Materials/M_Ghost.M_Ghost"), Color);
	if (Instance)
	{
		Instance->SetScalarParameterValue(TEXT("Alpha"), Alpha);
		Instance->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
	return Instance;
}

UStaticMesh* AssemblyMaterials::CubeMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

UStaticMesh* AssemblyMaterials::CylinderMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
}
