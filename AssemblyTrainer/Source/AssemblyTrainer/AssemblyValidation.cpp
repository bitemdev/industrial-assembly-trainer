#include "AssemblyValidation.h"

#include "ProcedureStepRow.h"

EAssemblyPlacementResult AssemblyValidation::ValidatePlacement(
	TConstArrayView<FProcedureStepRow> Steps, int32 CurrentStep, FName PartId, FName SocketId)
{
	// Without an active step nothing can be accepted.
	if (!Steps.IsValidIndex(CurrentStep))
	{
		return EAssemblyPlacementResult::WrongOrder;
	}

	const FProcedureStepRow& Active = Steps[CurrentStep];
	if (PartId == Active.PartId && SocketId == Active.TargetSocketId)
	{
		return EAssemblyPlacementResult::Ok;
	}

	bool bPartInProcedure = false;
	for (int32 Index = 0; Index < Steps.Num(); ++Index)
	{
		if (Steps[Index].PartId != PartId)
		{
			continue;
		}
		bPartInProcedure = true;

		if (Index > CurrentStep && Steps[Index].TargetSocketId == SocketId)
		{
			return EAssemblyPlacementResult::WrongOrder;
		}
	}

	if (!bPartInProcedure || SocketId == Active.TargetSocketId)
	{
		return EAssemblyPlacementResult::WrongPart;
	}
	return EAssemblyPlacementResult::WrongPosition;
}
