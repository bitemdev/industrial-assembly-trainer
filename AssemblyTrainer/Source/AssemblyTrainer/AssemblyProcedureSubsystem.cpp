#include "AssemblyProcedureSubsystem.h"

#include "AssemblyTrainer.h"
#include "Engine/DataTable.h"

void UAssemblyProcedureSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadProcedure();

	if (const FProcedureStepRow* Step = GetCurrentStep())
	{
		UE_LOG(LogAssemblyTrainer, Log, TEXT("Step %d of %d: %s"),
			Step->StepIndex, GetStepCount(), *Step->InstructionText.ToString());
	}
}

const FProcedureStepRow* UAssemblyProcedureSubsystem::GetCurrentStep() const
{
	return Steps.IsValidIndex(CurrentStepArrayIndex) ? &Steps[CurrentStepArrayIndex] : nullptr;
}

void UAssemblyProcedureSubsystem::LoadProcedure()
{
	Steps.Reset();
	CurrentStepArrayIndex = 0;

	const UDataTable* Table = ProcedureTable.LoadSynchronous();
	if (!Table || !Table->GetRowStruct() || !Table->GetRowStruct()->IsChildOf(FProcedureStepRow::StaticStruct()))
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Procedure table '%s' is missing or does not use FProcedureStepRow."),
			*ProcedureTable.ToString());
		return;
	}

	Table->ForeachRow<FProcedureStepRow>(TEXT("UAssemblyProcedureSubsystem"),
		[this](const FName&, const FProcedureStepRow& Row) { Steps.Add(Row); });

	Steps.Sort([](const FProcedureStepRow& A, const FProcedureStepRow& B) { return A.StepIndex < B.StepIndex; });

	// A gap or duplicate would silently change the procedure, so reject the whole table.
	for (int32 Index = 0; Index < Steps.Num(); ++Index)
	{
		if (Steps[Index].StepIndex != Index + 1)
		{
			UE_LOG(LogAssemblyTrainer, Error, TEXT("Procedure table '%s': StepIndex must run 1..%d without gaps or duplicates."),
				*ProcedureTable.ToString(), Steps.Num());
			Steps.Reset();
			return;
		}
	}
}
