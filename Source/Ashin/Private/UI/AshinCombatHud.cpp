#include "UI/AshinCombatHud.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Combat/AshinCombatComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "Player/AshinInputSubsystem.h"
#include "UI/AshinInputPrompt.h"
#include "UI/AshinUiSettings.h"
#include "UI/AshinUiStyle.h"
#include "UI/AshinUiText.h"

namespace AshinCombatHudLayout
{
	const FVector2D DivisionSize(72.0, 28.0);
	constexpr float Gap = 10.0f;
	constexpr double Margin = 48.0;

	/** The three marks differ by filling and outline, not by colour alone. */
	FSlateRoundedBoxBrush Brush(EAshinHealthMark Mark)
	{
		switch (Mark)
		{
		case EAshinHealthMark::Full:
			return FSlateRoundedBoxBrush(FLinearColor::White, 6.0f, FLinearColor::White, 2.0f);
		case EAshinHealthMark::JustLost:
			return FSlateRoundedBoxBrush(AshinUiStyle::Accent().CopyWithNewOpacity(0.5f), 6.0f, FLinearColor::White, 6.0f);
		default:
			return FSlateRoundedBoxBrush(FLinearColor::Transparent, 6.0f, FLinearColor::White, 2.0f);
		}
	}
}

EAshinHealthMark UAshinCombatHud::MarkFor(int32 Division, int32 Current, int32 Previous, bool bFresh)
{
	if (Division < Current)
	{
		return EAshinHealthMark::Full;
	}
	return bFresh && Division < Previous ? EAshinHealthMark::JustLost : EAshinHealthMark::Empty;
}

void UAshinCombatHud::Setup(UAshinCombatComponent& InHero)
{
	Hero = &InHero;

	UCanvasPanel* Screen = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Screen;

	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	Plate->SetBrush(FSlateRoundedBoxBrush(AshinUiStyle::Plate(), 12.0f));
	Plate->SetPadding(FMargin(16.0f, 14.0f, 16.0f - AshinCombatHudLayout::Gap, 14.0f));
	UCanvasPanelSlot* PlateSlot = Screen->AddChildToCanvas(Plate);
	PlateSlot->SetAutoSize(true);
	PlateSlot->SetPosition(FVector2D(AshinCombatHudLayout::Margin));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Plate->SetContent(Row);
	for (int32 Index = 0; Index < InHero.GetMaxHealth(); ++Index)
	{
		UImage* Division = WidgetTree->ConstructWidget<UImage>();
		Row->AddChildToHorizontalBox(Division)->SetPadding(FMargin(0.0f, 0.0f, AshinCombatHudLayout::Gap, 0.0f));
		Divisions.Add(Division);
	}

	UHorizontalBox* Prompts = WidgetTree->ConstructWidget<UHorizontalBox>();
	UCanvasPanelSlot* PromptsSlot = Screen->AddChildToCanvas(Prompts);
	PromptsSlot->SetAutoSize(true);
	PromptsSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	PromptsSlot->SetAlignment(FVector2D(0.0, 1.0));
	PromptsSlot->SetPosition(FVector2D(AshinCombatHudLayout::Margin, -AshinCombatHudLayout::Margin));
	StaffPrompt = WidgetTree->ConstructWidget<UAshinInputPrompt>();
	RollPrompt = WidgetTree->ConstructWidget<UAshinInputPrompt>();
	Prompts->AddChildToHorizontalBox(StaffPrompt)->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
	Prompts->AddChildToHorizontalBox(RollPrompt);

	ShownHealth = PreviousHealth = InHero.GetHealth();
	InHero.OnHealthChanged.AddUniqueDynamic(this, &UAshinCombatHud::HandleHealthChanged);
	InHero.OnInCombatChanged.AddUniqueDynamic(this, &UAshinCombatHud::HandleInCombatChanged);
	HandleInCombatChanged(InHero.IsInCombat());
}

void UAshinCombatHud::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bHit && !IsHitFresh())
	{
		bHit = false;
		DrawHealth();
	}
}

void UAshinCombatHud::HandleHealthChanged(int32 Current, int32 Max)
{
	bHit = Current < ShownHealth;
	PreviousHealth = ShownHealth;
	ShownHealth = Current;
	HitTime = GetWorld()->GetTimeSeconds();
	DrawHealth();
}

void UAshinCombatHud::HandleInCombatChanged(bool bInCombat)
{
	SetVisibility(bInCombat ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bInCombat && Hero.IsValid())
	{
		// Outside a fight nobody watched the marks: begin from the real health.
		ShownHealth = PreviousHealth = Hero->GetHealth();
		bHit = false;
		DrawHealth();
		ShowPrompts();
	}
}

void UAshinCombatHud::DrawHealth()
{
	const FVector2D Size = AshinCombatHudLayout::DivisionSize * static_cast<double>(UAshinUiSettings::Get().GetTextScale());
	for (int32 Index = 0; Index < Divisions.Num(); ++Index)
	{
		FSlateBrush Brush = AshinCombatHudLayout::Brush(MarkFor(Index, ShownHealth, PreviousHealth, bHit));
		// In the brush, because UImage::SetDesiredSizeOverride is lost before the widget is on the screen.
		Brush.SetImageSize(Size);
		Divisions[Index]->SetBrush(Brush);
	}
}

void UAshinCombatHud::ShowPrompts()
{
	const UAshinInputSubsystem* Input = ULocalPlayer::GetSubsystem<UAshinInputSubsystem>(GetOwningLocalPlayer());
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance());
	if (!Input || !Progress)
	{
		return;
	}
	// A prompt without an action hides itself.
	const bool bCanRoll = Progress->HasFact(FGameplayTag::RequestGameplayTag(TEXT("act1.ability.roll")));
	StaffPrompt->SetAction(Hero->HasStaff() ? Input->GetActions()->Staff.Get() : nullptr, AshinUiText::Get(TEXT("prompt.staff")));
	RollPrompt->SetAction(bCanRoll ? Input->GetActions()->Roll.Get() : nullptr, AshinUiText::Get(TEXT("prompt.roll")));
}

bool UAshinCombatHud::IsHitFresh() const
{
	return Hero.IsValid() && GetWorld()->GetTimeSeconds() - HitTime < Hero->GetTuning().HurtProtectionSeconds;
}
