#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UStaticMesh;

/** Surfaces built at runtime from engine and project materials, so the scene needs no new assets. */
namespace AssemblyMaterials
{
	/** Plain lit colour, an instance of the engine's BasicShapeMaterial. */
	UMaterialInstanceDynamic* MakeSurface(UObject* Outer, const FColor& Color, float Roughness);

	/** Translucent glow, an instance of M_Ghost. Null if the material is missing. */
	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FColor& Color, float Alpha, float Glow);

	/** Engine basic shapes, 100 cm across with a centred pivot. */
	UStaticMesh* CubeMesh();
	UStaticMesh* CylinderMesh();
}
