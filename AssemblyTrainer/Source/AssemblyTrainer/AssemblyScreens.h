#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AAssemblyGameMode;
class AAssemblyPlayerController;
class SVerticalBox;
class UAssemblyProcedureSubsystem;

/**
 * The whole interface: start, in-game HUD, pause and results, plus the marks drawn over the 3D view.
 * It only reads game state; every action goes through the player controller.
 */
class SAssemblyScreens : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssemblyScreens) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AAssemblyPlayerController>, Player)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	enum class EScreen : uint8 { Start, Hud, Pause, Results, Count };

	TSharedRef<SWidget> MakeStartScreen();
	TSharedRef<SWidget> MakeHudScreen();
	TSharedRef<SWidget> MakePauseScreen();
	TSharedRef<SWidget> MakeResultsScreen();
	void FillResultsTable();

	const AAssemblyGameMode* GetGameMode() const;
	const UAssemblyProcedureSubsystem* GetProcedure() const;
	bool IsExam() const;

	int32 PaintSlotLabels(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, float PixelsPerUnit) const;
	int32 PaintTargetArrow(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, float PixelsPerUnit) const;

	TWeakObjectPtr<AAssemblyPlayerController> Player;

	TSharedPtr<SWidget> Screens[static_cast<int32>(EScreen::Count)];
	float ScreenAlpha[static_cast<int32>(EScreen::Count)] = {};
	TSharedPtr<SWidget> ErrorToast;
	TSharedPtr<SVerticalBox> ResultsTable;

	/** Viewport pixels per layout unit, and the same relative to this widget's own scale. */
	float PixelScale = 1.f;
	float LayoutScale = 1.f;

	int32 SeenErrorCount = 0;
	float ErrorAge = 1000.f;
	bool bResultsFilled = false;
};
