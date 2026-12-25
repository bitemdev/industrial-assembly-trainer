#include "SessionMetrics.h"

#include "AssemblyProcedureSubsystem.h"
#include "AssemblyTrainer.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

FString SessionMetrics::Write(const UAssemblyProcedureSubsystem& Procedure, float Score)
{
	const TArray<FProcedureStepRow>& ProcedureSteps = Procedure.GetSteps();
	const TArray<float>& StepSeconds = Procedure.GetStepSeconds();
	const TArray<FAssemblyPlacementError>& SessionErrors = Procedure.GetSessionErrors();
	const FDateTime Started = Procedure.GetSessionStartUtc();

	TArray<TSharedPtr<FJsonValue>> StepsJson;
	for (int32 Index = 0; Index < ProcedureSteps.Num() && Index < StepSeconds.Num(); ++Index)
	{
		const int32 StepIndex = ProcedureSteps[Index].StepIndex;
		const int32 ErrorCount = SessionErrors.FilterByPredicate(
			[StepIndex](const FAssemblyPlacementError& Error) { return Error.StepIndex == StepIndex; }).Num();

		TSharedRef<FJsonObject> Step = MakeShared<FJsonObject>();
		Step->SetNumberField(TEXT("StepIndex"), StepIndex);
		Step->SetNumberField(TEXT("Errors"), ErrorCount);
		Step->SetNumberField(TEXT("Seconds"), StepSeconds[Index]);
		StepsJson.Add(MakeShared<FJsonValueObject>(Step));
	}

	const UEnum* ResultEnum = StaticEnum<EAssemblyPlacementResult>();
	TArray<TSharedPtr<FJsonValue>> ErrorsJson;
	for (const FAssemblyPlacementError& Error : SessionErrors)
	{
		TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetNumberField(TEXT("StepIndex"), Error.StepIndex);
		Entry->SetStringField(TEXT("Type"), ResultEnum->GetNameStringByValue(static_cast<int64>(Error.Result)));
		Entry->SetStringField(TEXT("Timestamp"), Error.Timestamp.ToIso8601());
		ErrorsJson.Add(MakeShared<FJsonValueObject>(Entry));
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("SessionId"), FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower));
	Root->SetStringField(TEXT("StartedUtc"), Started.ToIso8601());
	Root->SetStringField(TEXT("Mode"), StaticEnum<EAssemblySessionMode>()->GetNameStringByValue(static_cast<int64>(Procedure.GetMode())));
	Root->SetNumberField(TEXT("TotalSeconds"), Procedure.GetSessionSeconds());
	Root->SetNumberField(TEXT("Score"), Score);
	Root->SetArrayField(TEXT("Steps"), StepsJson);
	Root->SetArrayField(TEXT("Errors"), ErrorsJson);

	FString Json;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
	if (!FJsonSerializer::Serialize(Root, Writer))
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Failed to serialize session metrics."));
		return FString();
	}

	const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Metrics"));
	const FString Path = Directory / FString::Printf(TEXT("session_%s.json"), *Started.ToString(TEXT("%Y%m%d-%H%M%S")));
	IFileManager::Get().MakeDirectory(*Directory, true);
	if (!FFileHelper::SaveStringToFile(Json, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogAssemblyTrainer, Error, TEXT("Failed to write session metrics to '%s'."), *Path);
		return FString();
	}

	UE_LOG(LogAssemblyTrainer, Log, TEXT("Session metrics written to '%s'."), *Path);
	return Path;
}
