#pragma once

#include "Brushes/SlateRoundedBoxBrush.h"
#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

/**
 * The look shared by every screen: dark translucent panels and one amber accent. Sizes are in Slate units
 * of a 1920x1080 layout; the screens scale them to the viewport, so text is rasterised at its final size.
 */
namespace AssemblyUI
{
	inline FLinearColor Srgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	inline const FLinearColor Accent = Srgb(245, 166, 35);
	inline const FLinearColor TextPrimary = Srgb(236, 239, 243);
	inline const FLinearColor TextMuted = Srgb(148, 157, 169);
	inline const FLinearColor TextOnAccent = Srgb(20, 16, 8);
	inline const FLinearColor Danger = Srgb(236, 98, 84);
	inline const FLinearColor Panel = Srgb(14, 17, 21, 0.9f);
	inline const FLinearColor Raised = Srgb(34, 39, 46, 0.95f);
	inline const FLinearColor Hairline = Srgb(255, 255, 255, 0.1f);

	/** 8-unit spacing grid. */
	constexpr float Space = 8.f;

	inline FSlateFontInfo Font(int32 Size, bool bBold = false, int32 LetterSpacing = 0)
	{
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		Info.LetterSpacing = LetterSpacing;
		return Info;
	}

	inline FSlateFontInfo TitleFont() { return Font(34, true); }
	inline FSlateFontInfo HeadingFont() { return Font(20, true); }
	inline FSlateFontInfo BodyFont() { return Font(14); }
	inline FSlateFontInfo CaptionFont() { return Font(11, true, 140); }

	inline const FSlateBrush* PanelBrush()
	{
		static const FSlateRoundedBoxBrush Brush(Panel, 6.f, Hairline, 1.f);
		return &Brush;
	}

	inline const FSlateBrush* KeycapBrush()
	{
		static const FSlateRoundedBoxBrush Brush(Raised, 4.f, Srgb(255, 255, 255, 0.28f), 1.f);
		return &Brush;
	}

	/** White, to be tinted by the widget that uses it. */
	inline const FSlateBrush* SolidBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor::White, 2.f);
		return &Brush;
	}

	inline FButtonStyle MakeButtonStyle(const FLinearColor& Fill, const FLinearColor& Hover, const FLinearColor& Outline,
		const FLinearColor& HoverOutline)
	{
		return FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(Fill, 6.f, Outline, 1.f))
			.SetHovered(FSlateRoundedBoxBrush(Hover, 6.f, HoverOutline, 1.5f))
			.SetPressed(FSlateRoundedBoxBrush(Fill, 6.f, HoverOutline, 1.5f))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
	}

	inline const FButtonStyle& PrimaryButton()
	{
		static const FButtonStyle Style = MakeButtonStyle(Accent, Srgb(255, 189, 74), Accent, TextPrimary);
		return Style;
	}

	inline const FButtonStyle& SecondaryButton()
	{
		static const FButtonStyle Style = MakeButtonStyle(Raised, Srgb(48, 55, 64), Hairline, Accent);
		return Style;
	}
}
