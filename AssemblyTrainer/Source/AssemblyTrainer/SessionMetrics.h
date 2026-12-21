#pragma once

#include "CoreMinimal.h"

class UAssemblyProcedureSubsystem;

namespace SessionMetrics
{
	/**
	 * Writes the finished session to Saved/Metrics/session_<yyyyMMdd-HHmmss>.json using the fixed schema in
	 * docs/metrics-schema.md. Returns the absolute file path, or an empty string if the write failed.
	 */
	ASSEMBLYTRAINER_API FString Write(const UAssemblyProcedureSubsystem& Procedure, float Score);
}
