#pragma once

#include "CoreMinimal.h"

class ACameraActor;
class UDataTable;
class UStaticMesh;

/**
 * Builds the training scene at runtime, so the map can be an empty level. Anything already in the level is
 * kept and not spawned again. Must run before actors begin play, so the tray can adopt the parts.
 */
namespace AssemblySceneSetup
{
	/**
	 * Spawns the missing station, procedure parts, component tray, floor, workbench, lights and camera.
	 * Returns the camera to view the station from.
	 */
	ACameraActor* SpawnMissing(UWorld& World, const UDataTable* PartTable, UStaticMesh* BoxMesh);
}
