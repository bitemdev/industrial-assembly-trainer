#include "AssemblyScreens.h"

#include "AssemblyGameMode.h"
#include "AssemblyPlayerController.h"
#include "AssemblyProcedureSubsystem.h"
#include "AssemblyStation.h"
#include "AssemblyUIStyle.h"
#include "ComponentTray.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "AssemblyScreens"

using namespace AssemblyUI;

namespace
{
	/** Seconds the error message stays up, fading out at the end. */
	constexpr float ErrorToastSeconds = 2.4f;

	FText FormatClock(double Seconds)
	{
		const int32 Total = FMath::FloorToInt(Seconds);
		return FText::FromString(FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60));
	}

	FText ErrorTitle(EAssemblyPlacementResult Result)
	{
		switch (Result)
		{
		case EAssemblyPlacementResult::WrongPart: return LOCTEXT("WrongPart", "Wrong part");
		case EAssemblyPlacementResult::WrongOrder: return LOCTEXT("WrongOrder", "Wrong order");
		default: return LOCTEXT("WrongPosition", "Wrong position");
		}
	}

	FText ErrorAdvice(EAssemblyPlacementResult Result)
	{
		switch (Result)
		{
		case EAssemblyPlacementResult::WrongPart: return LOCTEXT("WrongPartAdvice", "Something else belongs there at this step.");
		case EAssemblyPlacementResult::WrongOrder: return LOCTEXT("WrongOrderAdvice", "That part is fitted later on.");
		default: return LOCTEXT("WrongPositionAdvice", "Release the part over its place on the station.");
		}
	}

	TSharedRef<STextBlock> Label(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(FSlateColor(Color));
	}

	/** Wraps at the width of the parent. */
	TSharedRef<STextBlock> Paragraph(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const FLinearColor& Color,
		ETextJustify::Type Justification = ETextJustify::Left)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(FSlateColor(Color)).AutoWrapText(true)
			.Justification(Justification);
	}

	TSharedRef<SWidget> Keycap(const FText& Key, const FLinearColor& TextColor = TextPrimary)
	{
		return SNew(SBorder)
			.BorderImage(KeycapBrush())
			.Padding(FMargin(Space, 2.f))
			.HAlign(HAlign_Center)
			[
				Label(Key, Font(10, true), TextColor)
			];
	}

	TSharedRef<SWidget> KeyHint(const FText& Key, const FText& Action)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Keycap(Key)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Space, 0.f, Space * 3, 0.f)
			[
				Label(Action, Font(12), TextMuted)
			];
	}

	TSharedRef<SWidget> Card(float Width, const TSharedRef<SWidget>& Content)
	{
		return SNew(SBox)
			.WidthOverride(Width)
			[
				SNew(SBorder).BorderImage(PanelBrush()).Padding(Space * 4)
				[
					Content
				]
			];
	}

	/** Full-screen layer that darkens the scene behind a menu. */
	TSharedRef<SWidget> Backdrop(float Alpha, const TSharedRef<SWidget>& Content)
	{
		return SNew(SBorder)
			.BorderImage(SolidBrush())
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, Alpha))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Padding(0.f)
			[
				Content
			];
	}

	/** Button with a caption and, optionally, the key that does the same. Never takes keyboard focus from the game. */
	TSharedRef<SWidget> ActionButton(const FText& Caption, const FText& Key, bool bPrimary, TFunction<void()> OnPressed)
	{
		const FLinearColor TextColor = bPrimary ? TextOnAccent : TextPrimary;
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				Label(Caption, Font(14, true), TextColor)
			];
		if (!Key.IsEmpty())
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Space * 2, 0.f, 0.f, 0.f)
			[
				Keycap(Key)
			];
		}

		return SNew(SButton)
			.ButtonStyle(bPrimary ? &PrimaryButton() : &SecondaryButton())
			.IsFocusable(false)
			.ContentPadding(FMargin(Space * 2, Space * 1.5f))
			.OnClicked_Lambda([OnPressed]() { OnPressed(); return FReply::Handled(); })
			[
				Row
			];
	}

	/** Small caption over a large value. */
	TSharedRef<SWidget> Stat(const FText& Caption, const TAttribute<FText>& Value, const FSlateFontInfo& ValueFont,
		const TAttribute<FSlateColor>& ValueColor = FSlateColor(TextPrimary))
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				Label(Caption, CaptionFont(), TextMuted)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(Value).Font(ValueFont).ColorAndOpacity(ValueColor)
			];
	}
}

void SAssemblyScreens::Construct(const FArguments& InArgs)
{
	Player = InArgs._Player;
	SetVisibility(EVisibility::SelfHitTestInvisible);

	TSharedRef<SOverlay> Layers = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
	const TSharedRef<SWidget> Built[] = { MakeStartScreen(), MakeHudScreen(), MakePauseScreen(), MakeResultsScreen() };
	// The HUD is drawn first, so the menus cover it.
	for (const EScreen Screen : { EScreen::Hud, EScreen::Start, EScreen::Pause, EScreen::Results })
	{
		const int32 Index = static_cast<int32>(Screen);
		Screens[Index] = Built[Index];
		Screens[Index]->SetVisibility(EVisibility::Collapsed);
		Layers->AddSlot()[ Built[Index] ];
	}

	ChildSlot
	[
		SNew(SDPIScaler)
		.DPIScale_Lambda([this]() { return LayoutScale; })
		[
			Layers
		]
	];
}

const AAssemblyGameMode* SAssemblyScreens::GetGameMode() const
{
	const AAssemblyPlayerController* Controller = Player.Get();
	return Controller ? Controller->GetWorld()->GetAuthGameMode<AAssemblyGameMode>() : nullptr;
}

const UAssemblyProcedureSubsystem* SAssemblyScreens::GetProcedure() const
{
	const AAssemblyPlayerController* Controller = Player.Get();
	const UGameInstance* GameInstance = Controller ? Controller->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAssemblyProcedureSubsystem>() : nullptr;
}

bool SAssemblyScreens::IsExam() const
{
	const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
	return Procedure && Procedure->GetMode() == EAssemblySessionMode::Exam;
}

TSharedRef<SWidget> SAssemblyScreens::MakeStartScreen()
{
	const bool bReady = GetProcedure() && GetProcedure()->GetStepCount() > 0;

	auto ModeCard = [this, bReady](EAssemblySessionMode Mode, const FText& Name, const FText& Key, const FText& Summary)
	{
		return SNew(SButton)
			.ButtonStyle(&SecondaryButton())
			.IsFocusable(false)
			.IsEnabled(bReady)
			.ContentPadding(FMargin(Space * 3))
			.OnClicked_Lambda([this, Mode]()
			{
				if (AAssemblyPlayerController* Controller = Player.Get())
				{
					Controller->StartMode(Mode);
				}
				return FReply::Handled();
			})
			[
				SNew(SBox).MinDesiredHeight(104.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							Label(Name, HeadingFont(), TextPrimary)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							Keycap(Key, Accent)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 1.5f, 0.f, 0.f)
					[
						Paragraph(Summary, BodyFont(), TextMuted)
					]
				]
			];
	};

	return Backdrop(0.5f, Card(720.f,
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			Label(LOCTEXT("Eyebrow", "ASSEMBLY TRAINING"), CaptionFont(), Accent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, 0.f)
		[
			Label(LOCTEXT("Title", "Small motor assembly"), TitleFont(), TextPrimary)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, Space * 4)
		[
			Paragraph(bReady
				? LOCTEXT("Intro", "Build the motor from the parts in the tray, in the right order. Choose how much help you would like.")
				: LOCTEXT("NoProcedure", "The assembly procedure could not be loaded, so a session cannot start. The log has the details."),
				BodyFont(), bReady ? TextMuted : Danger)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Space, 0.f)
			[
				ModeCard(EAssemblySessionMode::Training, LOCTEXT("Training", "Training"), LOCTEXT("Key1", "1"),
					LOCTEXT("TrainingSummary", "Step prompts, a highlighted target and feedback as soon as something is wrong."))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(Space, 0.f, 0.f, 0.f)
			[
				ModeCard(EAssemblySessionMode::Exam, LOCTEXT("Exam", "Exam"), LOCTEXT("Key2", "2"),
					LOCTEXT("ExamSummary", "No guidance. Your errors and score are shown once the motor is complete."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 4, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				KeyHint(LOCTEXT("MouseKey", "Left click"), LOCTEXT("DragHint", "Hold to move a part"))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				KeyHint(LOCTEXT("EscKey", "Esc"), LOCTEXT("PauseHint", "Pause"))
			]
		]));
}

TSharedRef<SWidget> SAssemblyScreens::MakeHudScreen()
{
	auto StepCaption = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		const FProcedureStepRow* Step = Procedure ? Procedure->GetCurrentStep() : nullptr;
		return Step ? FText::Format(LOCTEXT("StepOf", "STEP {0} OF {1}"), Step->StepIndex, Procedure->GetStepCount()) : FText::GetEmpty();
	};
	auto Instruction = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		const FProcedureStepRow* Step = Procedure ? Procedure->GetCurrentStep() : nullptr;
		return Step ? Step->InstructionText : FText::GetEmpty();
	};

	// One segment per step, filled as steps are completed.
	TSharedRef<SHorizontalBox> Progress = SNew(SHorizontalBox);
	const int32 StepCount = GetProcedure() ? GetProcedure()->GetStepCount() : 0;
	for (int32 Index = 0; Index < StepCount; ++Index)
	{
		Progress->AddSlot().FillWidth(1.f).Padding(Index ? 4.f : 0.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(4.f)
			[
				SNew(SImage)
				.Image(SolidBrush())
				.ColorAndOpacity_Lambda([this, Index]()
				{
					const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
					const int32 Done = Procedure ? Procedure->GetStepSeconds().Num() : 0;
					return FSlateColor(Index < Done ? Accent : Index == Done ? Srgb(245, 166, 35, 0.35f) : Hairline);
				})
			]
		];
	}

	auto Time = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return FormatClock(Procedure ? Procedure->GetSessionSeconds() : 0.0);
	};
	auto Errors = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return FText::AsNumber(Procedure ? Procedure->GetSessionErrors().Num() : 0);
	};
	auto ErrorColor = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return FSlateColor(Procedure && !Procedure->GetSessionErrors().IsEmpty() ? Danger : TextPrimary);
	};
	auto LastError = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return Procedure && !Procedure->GetSessionErrors().IsEmpty()
			? Procedure->GetSessionErrors().Last().Result : EAssemblyPlacementResult::WrongPosition;
	};

	static const FSlateRoundedBoxBrush ToastBrush(Panel, 6.f, Danger, 1.5f);

	TSharedRef<SWidget> Hud = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)

		// Step, prompt and progress.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Space * 4)
		[
			SNew(SBox).WidthOverride(500.f)
			[
				SNew(SBorder).BorderImage(PanelBrush()).Padding(Space * 2.5f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							Label(TAttribute<FText>::CreateLambda(StepCaption), CaptionFont(), Accent)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							Label(TAttribute<FText>::CreateLambda([this]()
							{
								return IsExam() ? LOCTEXT("ExamTag", "EXAM") : LOCTEXT("TrainingTag", "TRAINING");
							}), CaptionFont(), TextMuted)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 1.5f, 0.f, 0.f)
					[
						SNew(SBox)
						.Visibility_Lambda([this]() { return IsExam() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						[
							Paragraph(TAttribute<FText>::CreateLambda(Instruction), HeadingFont(), TextPrimary)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 1.5f, 0.f, 0.f)
					[
						Progress
					]
				]
			]
		]

		// Time and, in training, errors.
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Space * 4)
		[
			SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(Space * 2.5f, Space * 1.5f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).MinDesiredWidth(96.f)
					[
						Stat(LOCTEXT("TimeCaption", "TIME"), TAttribute<FText>::CreateLambda(Time), Font(24, true))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Space * 2, 0.f, 0.f, 0.f)
				[
					SNew(SBox)
					.MinDesiredWidth(72.f)
					.Visibility_Lambda([this]() { return IsExam() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
					[
						Stat(LOCTEXT("ErrorsCaption", "ERRORS"), TAttribute<FText>::CreateLambda(Errors), Font(24, true),
							TAttribute<FSlateColor>::CreateLambda(ErrorColor))
					]
				]
			]
		]

		// Error feedback, training only.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, Space * 11)
		[
			SAssignNew(ErrorToast, SBorder)
			.BorderImage(&ToastBrush)
			.Padding(FMargin(Space * 3, Space * 1.5f))
			.RenderOpacity(0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					Label(TAttribute<FText>::CreateLambda([LastError]() { return ErrorTitle(LastError()); }), Font(18, true), Danger)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
				[
					Label(TAttribute<FText>::CreateLambda([LastError]() { return ErrorAdvice(LastError()); }), BodyFont(), TextPrimary)
				]
			]
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Space * 4, Space * 3)
		[
			SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(Space * 1.5f, Space, 0.f, Space))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					KeyHint(LOCTEXT("MouseKey", "Left click"), LOCTEXT("DragHint", "Hold to move a part"))
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					KeyHint(LOCTEXT("EscKey", "Esc"), LOCTEXT("PauseHint", "Pause"))
				]
			]
		];
	return Hud;
}

TSharedRef<SWidget> SAssemblyScreens::MakePauseScreen()
{
	auto Act = [this](void (AAssemblyPlayerController::*Action)())
	{
		return [this, Action]()
		{
			if (AAssemblyPlayerController* Controller = Player.Get())
			{
				(Controller->*Action)();
			}
		};
	};

	return Backdrop(0.6f, Card(420.f,
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			Label(LOCTEXT("Paused", "Paused"), TitleFont(), TextPrimary)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, Space * 3)
		[
			Paragraph(LOCTEXT("ClockStopped", "The clock has stopped."), BodyFont(), TextMuted)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			ActionButton(LOCTEXT("Resume", "Resume"), LOCTEXT("EscKey", "Esc"), true, Act(&AAssemblyPlayerController::TogglePause))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, 0.f)
		[
			ActionButton(LOCTEXT("StartOver", "Start over"), LOCTEXT("RKey", "R"), false, Act(&AAssemblyPlayerController::RestartSession))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, 0.f)
		[
			ActionButton(LOCTEXT("MainMenu", "Main menu"), LOCTEXT("MKey", "M"), false, Act(&AAssemblyPlayerController::ReturnToMenu))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, 0.f)
		[
			ActionButton(LOCTEXT("Quit", "Quit to desktop"), FText::GetEmpty(), false, Act(&AAssemblyPlayerController::QuitGame))
		]));
}

TSharedRef<SWidget> SAssemblyScreens::MakeResultsScreen()
{
	auto Score = [this]()
	{
		const AAssemblyGameMode* GameMode = GetGameMode();
		return FText::AsNumber(GameMode ? FMath::RoundToInt(GameMode->GetScore()) : 0);
	};
	auto Time = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return FormatClock(Procedure ? Procedure->GetSessionSeconds() : 0.0);
	};
	auto Errors = [this]()
	{
		const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
		return FText::AsNumber(Procedure ? Procedure->GetSessionErrors().Num() : 0);
	};
	auto Report = [this]()
	{
		const AAssemblyGameMode* GameMode = GetGameMode();
		return GameMode && !GameMode->GetMetricsPath().IsEmpty()
			? FText::Format(LOCTEXT("ReportSaved", "Report saved as {0}"), FText::FromString(FPaths::GetCleanFilename(GameMode->GetMetricsPath())))
			: LOCTEXT("ReportFailed", "The report could not be saved. The log has the details.");
	};
	auto Act = [this](void (AAssemblyPlayerController::*Action)())
	{
		return [this, Action]()
		{
			if (AAssemblyPlayerController* Controller = Player.Get())
			{
				(Controller->*Action)();
			}
		};
	};

	return Backdrop(0.65f, Card(940.f,
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			Label(TAttribute<FText>::CreateLambda([this]()
			{
				return IsExam() ? LOCTEXT("ExamResults", "EXAM RESULTS") : LOCTEXT("TrainingResults", "TRAINING RESULTS");
			}), CaptionFont(), Accent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space, 0.f, Space * 3)
		[
			Label(LOCTEXT("Complete", "Motor assembled"), TitleFont(), TextPrimary)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				Stat(LOCTEXT("ScoreCaption", "SCORE OUT OF 100"), TAttribute<FText>::CreateLambda(Score), Font(40, true), FSlateColor(Accent))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				Stat(LOCTEXT("TimeCaption", "TIME"), TAttribute<FText>::CreateLambda(Time), Font(40, true))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				Stat(LOCTEXT("ErrorsCaption", "ERRORS"), TAttribute<FText>::CreateLambda(Errors), Font(40, true))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 3, 0.f, 0.f)
		[
			SAssignNew(ResultsTable, SVerticalBox)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Space * 3, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				Label(TAttribute<FText>::CreateLambda(Report), Font(11), TextMuted)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(Space, 0.f, 0.f, 0.f)
			[
				ActionButton(LOCTEXT("MainMenu", "Main menu"), LOCTEXT("MKey", "M"), false, Act(&AAssemblyPlayerController::ReturnToMenu))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(Space, 0.f, 0.f, 0.f)
			[
				ActionButton(LOCTEXT("TryAgain", "Try again"), LOCTEXT("RKey", "R"), true, Act(&AAssemblyPlayerController::RestartSession))
			]
		]));
}

void SAssemblyScreens::FillResultsTable()
{
	ResultsTable->ClearChildren();
	const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
	if (!Procedure)
	{
		return;
	}

	auto AddRow = [this](const FText& Number, const FText& Task, const FText& Time, const FText& Limit, const FText& Errors,
		const FSlateFontInfo& Font, const FLinearColor& Color, const FLinearColor& TimeColor, const FLinearColor& ErrorColor)
	{
		auto Cell = [&Font](float Width, const FText& Text, const FLinearColor& CellColor)
		{
			return SNew(SBox).WidthOverride(Width)[ Paragraph(Text, Font, CellColor) ];
		};

		ResultsTable->AddSlot().AutoHeight()
		[
			SNew(SBox).HeightOverride(1.f)[ SNew(SImage).Image(SolidBrush()).ColorAndOpacity(FSlateColor(Hairline)) ]
		];
		ResultsTable->AddSlot().AutoHeight().Padding(0.f, 7.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ Cell(48.f, Number, TextMuted) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Cell(420.f, Task, Color) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Cell(80.f, Time, TimeColor) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Cell(80.f, Limit, TextMuted) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ Paragraph(Errors, Font, ErrorColor) ]
		];
	};

	AddRow(LOCTEXT("ColStep", "STEP"), LOCTEXT("ColTask", "TASK"), LOCTEXT("ColTime", "TIME"), LOCTEXT("ColLimit", "TARGET"),
		LOCTEXT("ColErrors", "ERRORS"), CaptionFont(), TextMuted, TextMuted, TextMuted);

	const TArray<FProcedureStepRow>& Steps = Procedure->GetSteps();
	const TArray<float>& StepSeconds = Procedure->GetStepSeconds();
	const FNumberFormattingOptions OneDecimal = FNumberFormattingOptions().SetMinimumFractionalDigits(1).SetMaximumFractionalDigits(1);

	for (int32 Index = 0; Index < Steps.Num() && Index < StepSeconds.Num(); ++Index)
	{
		const FProcedureStepRow& Step = Steps[Index];

		// Count by kind, so the cell reads as "Wrong order x2, Wrong part".
		TMap<EAssemblyPlacementResult, int32> Kinds;
		for (const FAssemblyPlacementError& Error : Procedure->GetSessionErrors())
		{
			if (Error.StepIndex == Step.StepIndex)
			{
				++Kinds.FindOrAdd(Error.Result);
			}
		}
		TArray<FString> Parts;
		for (const TPair<EAssemblyPlacementResult, int32>& Kind : Kinds)
		{
			Parts.Add(Kind.Value > 1
				? FString::Printf(TEXT("%s \u00D7%d"), *ErrorTitle(Kind.Key).ToString(), Kind.Value)
				: ErrorTitle(Kind.Key).ToString());
		}

		const bool bOverTime = StepSeconds[Index] > Step.MaxSeconds;
		AddRow(FText::AsNumber(Step.StepIndex), Step.InstructionText,
			FText::Format(LOCTEXT("Seconds", "{0} s"), FText::AsNumber(StepSeconds[Index], &OneDecimal)),
			FText::Format(LOCTEXT("Seconds", "{0} s"), FText::AsNumber(FMath::RoundToInt(Step.MaxSeconds))),
			Parts.IsEmpty() ? LOCTEXT("NoErrors", "None") : FText::FromString(FString::Join(Parts, TEXT(", "))),
			Font(12), TextPrimary, bOverTime ? Accent : TextPrimary, Parts.IsEmpty() ? TextMuted : Danger);
	}
}

void SAssemblyScreens::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	if (GEngine && GEngine->GameViewport)
	{
		FVector2D ViewportSize;
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		PixelScale = FMath::Max(0.5f, FMath::Min(ViewportSize.X / 1920.0, ViewportSize.Y / 1080.0));
		// The window may already be scaled for the display, which must not be applied twice.
		LayoutScale = PixelScale / FMath::Max(AllottedGeometry.GetAccumulatedLayoutTransform().GetScale(), 0.01f);
	}

	const AAssemblyGameMode* GameMode = GetGameMode();
	const UAssemblyProcedureSubsystem* Procedure = GetProcedure();
	if (!GameMode || !Procedure)
	{
		return;
	}

	const EAssemblySessionState State = GameMode->GetSessionState();
	const bool bRunning = State == EAssemblySessionState::Running;
	const bool bWanted[] = {
		State == EAssemblySessionState::Start,
		bRunning,
		bRunning && Procedure->IsPaused(),
		State == EAssemblySessionState::Results
	};

	if (State == EAssemblySessionState::Results && !bResultsFilled)
	{
		FillResultsTable();
	}
	bResultsFilled = State == EAssemblySessionState::Results;

	// Screens fade and rise into place.
	for (int32 Index = 0; Index < static_cast<int32>(EScreen::Count); ++Index)
	{
		float& Alpha = ScreenAlpha[Index];
		Alpha = FMath::FInterpConstantTo(Alpha, bWanted[Index] ? 1.f : 0.f, InDeltaTime, 6.f);

		const bool bHud = Index == static_cast<int32>(EScreen::Hud);
		Screens[Index]->SetVisibility(Alpha <= 0.f ? EVisibility::Collapsed
			: bHud || !bWanted[Index] ? EVisibility::HitTestInvisible : EVisibility::SelfHitTestInvisible);
		Screens[Index]->SetRenderOpacity(Alpha);
		Screens[Index]->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0, (1.f - Alpha) * 14.f)));
	}

	const int32 ErrorCount = Procedure->GetSessionErrors().Num();
	ErrorAge += InDeltaTime;
	if (ErrorCount > SeenErrorCount && !IsExam())
	{
		ErrorAge = 0.f;
	}
	else if (ErrorCount < SeenErrorCount || !bRunning)
	{
		ErrorAge = ErrorToastSeconds;
	}
	SeenErrorCount = ErrorCount;
	const float ToastAlpha = FMath::Clamp((ErrorToastSeconds - ErrorAge) / 0.4f, 0.f, 1.f) * FMath::Clamp(ErrorAge / 0.12f, 0.f, 1.f);
	ErrorToast->SetRenderOpacity(ToastAlpha);
	// The outline of a rounded box ignores opacity, so hide the box outright once it has faded.
	ErrorToast->SetVisibility(ToastAlpha > 0.f ? EVisibility::HitTestInvisible : EVisibility::Hidden);
}

int32 SAssemblyScreens::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const AAssemblyGameMode* GameMode = GetGameMode();
	const UAssemblyProcedureSubsystem* Procedure = GetProcedure();

	// World marks go under the panels, painted in the same 1080p units as the widgets.
	if (GameMode && Procedure && GameMode->GetSessionState() == EAssemblySessionState::Running && !Procedure->IsPaused())
	{
		const FGeometry Scaled = AllottedGeometry.MakeChild(
			FVector2f(AllottedGeometry.GetLocalSize()) / LayoutScale, FSlateLayoutTransform(LayoutScale));
		LayerId = PaintSlotLabels(Scaled, OutDrawElements, LayerId, PixelScale);
		LayerId = PaintTargetArrow(Scaled, OutDrawElements, LayerId, PixelScale);

		// A brief red frame around the view marks an error. It is never triggered in an exam.
		const float Flash = FMath::Clamp(1.f - ErrorAge / 0.6f, 0.f, 1.f);
		if (Flash > 0.f)
		{
			const FVector2f Size = FVector2f(Scaled.GetLocalSize());
			const float Edge = 10.f;
			// Position and size of the top, bottom, left and right bars.
			const TPair<FVector2f, FVector2f> Bars[] = {
				{ FVector2f(0.f, 0.f), FVector2f(Size.X, Edge) },
				{ FVector2f(0.f, Size.Y - Edge), FVector2f(Size.X, Edge) },
				{ FVector2f(0.f, Edge), FVector2f(Edge, Size.Y - 2.f * Edge) },
				{ FVector2f(Size.X - Edge, Edge), FVector2f(Edge, Size.Y - 2.f * Edge) } };
			FLinearColor Color = Danger;
			Color.A = 0.8f * Flash;
			++LayerId;
			for (const TPair<FVector2f, FVector2f>& Bar : Bars)
			{
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
					Scaled.ToPaintGeometry(Bar.Value, FSlateLayoutTransform(Bar.Key)),
					SolidBrush(), ESlateDrawEffect::None, Color);
			}
		}
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 1, InWidgetStyle, bParentEnabled);
}

int32 SAssemblyScreens::PaintSlotLabels(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	float PixelsPerUnit) const
{
	const AAssemblyPlayerController* Controller = Player.Get();
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FSlateFontInfo LabelFont = Font(10, true, 40);
	static const FSlateRoundedBoxBrush Pill(Panel, 4.f, Hairline, 1.f);

	TArray<TPair<FVector, FText>> Labels;
	for (TActorIterator<AComponentTray> It(Controller->GetWorld()); It; ++It)
	{
		It->GetSlotLabels(Labels);
	}

	const int32 BoxLayer = ++LayerId;
	const int32 TextLayer = ++LayerId;
	for (const TPair<FVector, FText>& SlotLabel : Labels)
	{
		FVector2D Screen;
		if (!Controller->ProjectWorldLocationToScreen(SlotLabel.Key, Screen, true))
		{
			continue;
		}

		const FVector2f TextSize = FVector2f(Measure->Measure(SlotLabel.Value, LabelFont));
		const FVector2f Padding(Space, 2.f);
		const FVector2f Size = TextSize + Padding * 2.f;
		const FVector2f Position = FVector2f(Screen) / PixelsPerUnit - FVector2f(Size.X * 0.5f, 0.f);

		FSlateDrawElement::MakeBox(OutDrawElements, BoxLayer,
			Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)), &Pill, ESlateDrawEffect::None, Panel);
		FSlateDrawElement::MakeText(OutDrawElements, TextLayer,
			Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(Position + Padding)), SlotLabel.Value, LabelFont,
			ESlateDrawEffect::None, TextPrimary);
	}
	return LayerId;
}

int32 SAssemblyScreens::PaintTargetArrow(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	float PixelsPerUnit) const
{
	const AAssemblyPlayerController* Controller = Player.Get();
	for (TActorIterator<AAssemblyStation> It(Controller->GetWorld()); It; ++It)
	{
		FVector Target;
		FVector2D Screen;
		if (!It->GetTargetPoint(Target) || !Controller->ProjectWorldLocationToScreen(Target, Screen, true))
		{
			continue;
		}

		const FVector2f Point = FVector2f(Screen) / PixelsPerUnit;
		const float Bob = 6.f * FMath::Sin(Controller->GetWorld()->GetRealTimeSeconds() * 4.f);
		const FVector2f Tip(Point.X, Point.Y - 22.f + Bob);

		const TArray<FVector2f> Stem = { Tip + FVector2f(0.f, -62.f), Tip + FVector2f(0.f, -4.f) };
		const TArray<FVector2f> Head = { Tip + FVector2f(-18.f, -22.f), Tip, Tip + FVector2f(18.f, -22.f) };

		// A dark pass under the accent keeps the arrow readable on any part.
		const TPair<float, FLinearColor> Passes[] = { { 11.f, FLinearColor(0.f, 0.f, 0.f, 0.75f) }, { 6.f, Accent } };
		for (const TPair<float, FLinearColor>& Pass : Passes)
		{
			++LayerId;
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), Stem,
				ESlateDrawEffect::None, Pass.Value, true, Pass.Key);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), Head,
				ESlateDrawEffect::None, Pass.Value, true, Pass.Key);
		}
	}
	return LayerId;
}

#undef LOCTEXT_NAMESPACE
