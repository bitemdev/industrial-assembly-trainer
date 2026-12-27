#include "AssemblyProcedureSubsystem.h"

#include "AssemblyTrainer.h"
#include "Engine/DataTable.h"

UAssemblyProcedureSubsystem::UAssemblyProcedureSubsystem()
{
	ProcedureTable = TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(TEXT("/Game/Data/DT_Procedure_Motor.DT_Procedure_Motor")));
}

void UAssemblyProcedureSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadProcedure();
	LogCurrentStep();
}

const FProcedureStepRow* UAssemblyProcedureSubsystem::GetCurrentStep() const
{
	return Steps.IsValidIndex(CurrentStepArrayIndex) ? &Steps[CurrentStepArrayIndex] : nullptr;
}

EAssemblyPlacementResult UAssemblyProcedureSubsystem::EvaluatePlacement(FName PartId, FName SocketId) const
{
	return AssemblyValidation::ValidatePlacement(Steps, CurrentStepArrayIndex, PartId, SocketId);
}

EAssemblyPlacementResult UAssemblyProcedureSubsystem::SubmitPlacement(FName PartId, FName SocketId)
{
	const EAssemblyPlacementResult Result = EvaluatePlacement(PartId, SocketId);
	const FProcedureStepRow* Step = GetCurrentStep();
	const int32 StepIndex = Step ? Step->StepIndex : 0;

	UE_LOG(LogAssemblyTrainer, Log, TEXT("Step %d: %s in %s -> %s"),
		StepIndex, *PartId.ToString(), *SocketId.ToString(), *UEnum::GetValueAsString(Result));

	if (Result != EAssemblyPlacementResult::Ok)
	{
		RecordError(Result, PartId, SocketId);
		return Result;
	}

	const double Now = FPlatformTime::Seconds();
	if (bSessionRunning)
	{
		StepSeconds.Add(static_cast<float>(Now - StepStartSeconds));
		StepStartSeconds = Now;
	}

	// Ok implies an active step, so the index never runs past Steps.Num() and completion fires once.
	++CurrentStepArrayIndex;
	if (GetCurrentStep())
	{
		LogCurrentStep();
	}
	else
	{
		if (bSessionRunning)
		{
			SessionTotalSeconds = Now - SessionStartSeconds;
			bSessionRunning = false;
		}
		UE_LOG(LogAssemblyTrainer, Log, TEXT("Procedure complete."));
		OnProcedureComplete.Broadcast();
	}
	return Result;
}

void UAssemblyProcedureSubsystem::RejectPlacement(FName PartId)
{
	if (bSessionRunning && GetCurrentStep())
	{
		UE_LOG(LogAssemblyTrainer, Log, TEXT("Step %d: %s released away from every socket."),
			GetCurrentStep()->StepIndex, *PartId.ToString());
		RecordError(EAssemblyPlacementResult::WrongPosition, PartId, NAME_None);
	}
}

void UAssemblyProcedureSubsystem::RecordError(EAssemblyPlacementResult Result, FName PartId, FName SocketId)
{
	const FProcedureStepRow* Step = GetCurrentStep();
	SessionErrors.Add({ Step ? Step->StepIndex : 0, Result, PartId, SocketId, FDateTime::UtcNow() });
}

void UAssemblyProcedureSubsystem::ResetSession()
{
	CurrentStepArrayIndex = 0;
	SessionErrors.Reset();
	StepSeconds.Reset();
	bSessionRunning = false;
	bPaused = false;
	SessionTotalSeconds = 0.0;
}

void UAssemblyProcedureSubsystem::SetPaused(bool bPause)
{
	if (!bSessionRunning || bPause == bPaused)
	{
		return;
	}
	bPaused = bPause;

	const double Now = FPlatformTime::Seconds();
	if (bPaused)
	{
		PauseStartSeconds = Now;
	}
	else
	{
		SessionStartSeconds += Now - PauseStartSeconds;
		StepStartSeconds += Now - PauseStartSeconds;
	}
}

bool UAssemblyProcedureSubsystem::StartSession(EAssemblySessionMode Mode)
{
	ResetSession();
	SessionMode = Mode;
	if (Steps.IsEmpty())
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Cannot start a session: no procedure loaded."));
		return false;
	}

	SessionStartUtc = FDateTime::UtcNow();
	SessionStartSeconds = StepStartSeconds = FPlatformTime::Seconds();
	bSessionRunning = true;
	LogCurrentStep();
	return true;
}

double UAssemblyProcedureSubsystem::GetSessionSeconds() const
{
	if (!bSessionRunning)
	{
		return SessionTotalSeconds;
	}
	return (bPaused ? PauseStartSeconds : FPlatformTime::Seconds()) - SessionStartSeconds;
}

void UAssemblyProcedureSubsystem::LogCurrentStep() const
{
	if (const FProcedureStepRow* Step = GetCurrentStep())
	{
		UE_LOG(LogAssemblyTrainer, Log, TEXT("Step %d of %d: %s"),
			Step->StepIndex, GetStepCount(), *Step->InstructionText.ToString());
	}
}

void UAssemblyProcedureSubsystem::LoadProcedure()
{
	Steps.Reset();
	SessionErrors.Reset();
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
	UE_LOG(LogAssemblyTrainer, Log, TEXT("Procedure table '%s': %d steps."), *ProcedureTable.ToString(), Steps.Num());
}
