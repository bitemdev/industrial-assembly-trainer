#include "AssemblyHUD.h"

#include "AssemblyGameMode.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblyStation.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"

namespace
{
	FString FormatSeconds(double Seconds)
	{
		const int32 Total = FMath::FloorToInt(Seconds);
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	}
}

void AAssemblyHUD::DrawHUD()
{
	Super::DrawHUD();

	const AAssemblyGameMode* GameMode = GetWorld()->GetAuthGameMode<AAssemblyGameMode>();
	const UAssemblyProcedureSubsystem* Procedure = GetGameInstance()->GetSubsystem<UAssemblyProcedureSubsystem>();
	if (!GameMode || !Procedure)
	{
		return;
	}

	switch (GameMode->GetSessionState())
	{
	case EAssemblySessionState::Start:
		DrawStartScreen(*Procedure);
		break;
	case EAssemblySessionState::Running:
		DrawRunning(*Procedure);
		DrawTargetArrow();
		break;
	case EAssemblySessionState::Results:
		DrawResults(*Procedure, GameMode->GetScore(), GameMode->GetMetricsPath());
		break;
	}

	UpdateErrorFlash(*Procedure);
}

void AAssemblyHUD::UpdateErrorFlash(const UAssemblyProcedureSubsystem& Procedure)
{
	const TArray<FAssemblyPlacementError>& Errors = Procedure.GetSessionErrors();
	const float Now = GetWorld()->GetTimeSeconds();

	// A count that did not grow is a session reset, not a new error.
	if (LastErrorCount != INDEX_NONE && Errors.Num() > LastErrorCount)
	{
		ErrorFlashStartTime = Now;
	}
	LastErrorCount = Errors.Num();

	if (Procedure.GetMode() == EAssemblySessionMode::Exam)
	{
		return;
	}

	const float Age = Now - ErrorFlashStartTime;
	if (Errors.IsEmpty() || Age >= ErrorFlashSeconds)
	{
		return;
	}

	const float Alpha = 1.f - Age / ErrorFlashSeconds;
	DrawRect(FLinearColor(1.f, 0.f, 0.f, 0.35f * Alpha), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);

	const FString ErrorName = StaticEnum<EAssemblyPlacementResult>()->GetNameStringByValue(static_cast<int64>(Errors.Last().Result));
	DrawCentered(ErrorName, Canvas->ClipY * 0.5f, FLinearColor(1.f, 1.f, 1.f, Alpha), 2.f);
}

void AAssemblyHUD::DrawStartScreen(const UAssemblyProcedureSubsystem& Procedure)
{
	DrawDim(0.7f);
	const float MidY = Canvas->ClipY * 0.4f;
	DrawCentered(TEXT("Industrial Assembly Trainer"), MidY, FLinearColor::White, 3.f);
	if (Procedure.GetStepCount() > 0)
	{
		DrawCentered(TEXT("Press 1 for Training or 2 for Exam"), MidY + 70.f, FLinearColor::Yellow, 2.f);
	}
	else
	{
		DrawCentered(TEXT("No procedure loaded. Check the procedure Data Table and the log."), MidY + 70.f, FLinearColor::Red, 1.5f);
	}
	DrawCentered(TEXT("Hold the mouse on the part to move it | Esc: put back | R: restart"), MidY + 120.f, FLinearColor::Gray);
}

void AAssemblyHUD::DrawRunning(const UAssemblyProcedureSubsystem& Procedure)
{
	const bool bExam = Procedure.GetMode() == EAssemblySessionMode::Exam;
	const FProcedureStepRow* Step = Procedure.GetCurrentStep();
	if (Step)
	{
		DrawCentered(FString::Printf(TEXT("Step %d of %d"), Step->StepIndex, Procedure.GetStepCount()), 30.f, FLinearColor::Yellow, 1.5f);
		if (!bExam)
		{
			DrawCentered(Step->InstructionText.ToString(), 70.f, FLinearColor::White, 1.5f);
		}
	}
	DrawText(FString::Printf(TEXT("Time %s"), *FormatSeconds(Procedure.GetSessionSeconds())), FLinearColor::White, 30.f, 30.f, nullptr, 1.5f);
	if (!bExam)
	{
		DrawText(FString::Printf(TEXT("Errors %d"), Procedure.GetSessionErrors().Num()), FLinearColor::White, 30.f, 60.f, nullptr, 1.5f);
	}
}

void AAssemblyHUD::DrawTargetArrow()
{
	// Drawn on the canvas so it stays visible when the target is inside another part.
	for (TActorIterator<AAssemblyStation> It(GetWorld()); It; ++It)
	{
		FVector Target;
		if (!It->GetTargetPoint(Target))
		{
			continue;
		}
		const FVector Screen = Project(Target);
		if (Screen.Z <= 0.0)
		{
			continue;
		}

		const float X = Screen.X;
		const float TipY = Screen.Y - 10.f;
		DrawLine(X, TipY - 70.f, X, TipY, FLinearColor::Yellow, 6.f);
		DrawLine(X - 18.f, TipY - 22.f, X, TipY, FLinearColor::Yellow, 6.f);
		DrawLine(X + 18.f, TipY - 22.f, X, TipY, FLinearColor::Yellow, 6.f);
	}
}

void AAssemblyHUD::DrawResults(const UAssemblyProcedureSubsystem& Procedure, float Score, const FString& MetricsPath)
{
	DrawDim(0.8f);

	float Y = Canvas->ClipY * 0.15f;
	DrawCentered(TEXT("Results"), Y, FLinearColor::White, 3.f);
	Y += 70.f;
	DrawCentered(FString::Printf(TEXT("Time %s   Errors %d   Score %.0f"),
		*FormatSeconds(Procedure.GetSessionSeconds()), Procedure.GetSessionErrors().Num(), Score), Y, FLinearColor::Yellow, 2.f);
	Y += 60.f;

	const TArray<FProcedureStepRow>& Steps = Procedure.GetSteps();
	const TArray<float>& StepSeconds = Procedure.GetStepSeconds();
	for (int32 Index = 0; Index < Steps.Num() && Index < StepSeconds.Num(); ++Index)
	{
		const int32 StepIndex = Steps[Index].StepIndex;
		const int32 Errors = Procedure.GetSessionErrors().FilterByPredicate(
			[StepIndex](const FAssemblyPlacementError& Error) { return Error.StepIndex == StepIndex; }).Num();
		DrawCentered(FString::Printf(TEXT("Step %d: %.1f s, %d errors"), StepIndex, StepSeconds[Index], Errors), Y, FLinearColor::White);
		Y += 28.f;
	}

	DrawCentered(TEXT("Press R to restart"), Y + 30.f, FLinearColor::Yellow, 1.5f);
	if (!MetricsPath.IsEmpty())
	{
		DrawCentered(MetricsPath, Y + 70.f, FLinearColor::Gray);
	}
}

void AAssemblyHUD::DrawCentered(const FString& Text, float Y, const FLinearColor& Color, float Scale)
{
	float Width = 0.f, Height = 0.f;
	GetTextSize(Text, Width, Height, nullptr, Scale);
	DrawText(Text, Color, (Canvas->ClipX - Width) * 0.5f, Y, nullptr, Scale);
}

void AAssemblyHUD::DrawDim(float Alpha)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, Alpha), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
}
