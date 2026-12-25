#pragma once

#include "CoreMinimal.h"

class ACameraActor;
class UDataTable;

/**
 * Builds the training scene at runtime, so the map can be an empty level. Anything already in the level is
 * kept and not spawned again, and a level with static meshes of its own gets no set dressing.
 * Must run before actors begin play, so the tray can adopt the parts.
 */
namespace AssemblySceneSetup
{
	/**
	 * Spawns the missing station, procedure parts, component tray, workshop, lights and camera.
	 * Returns the camera to view the station from.
	 */
	ACameraActor* SpawnMissing(UWorld& World, const UDataTable* PartTable);
}
