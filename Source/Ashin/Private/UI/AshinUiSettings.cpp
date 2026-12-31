#include "UI/AshinUiSettings.h"

namespace AshinUiSettingsLimits
{
	// Spec, section 4, "Доступность": text size 100-150%.
	constexpr float MinTextScale = 1.0f;
	constexpr float MaxTextScale = 1.5f;
	constexpr float TextScaleStep = 0.25f;
}

UAshinUiSettings& UAshinUiSettings::Get()
{
	return *GetMutableDefault<UAshinUiSettings>();
}

float UAshinUiSettings::GetTextScale() const
{
	return FMath::Clamp(TextScale, AshinUiSettingsLimits::MinTextScale, AshinUiSettingsLimits::MaxTextScale);
}

void UAshinUiSettings::SetTextScale(float NewScale)
{
	TextScale = FMath::Clamp(NewScale, AshinUiSettingsLimits::MinTextScale, AshinUiSettingsLimits::MaxTextScale);
}

void UAshinUiSettings::StepTextScale()
{
	const bool bLargest = GetTextScale() >= AshinUiSettingsLimits::MaxTextScale;
	SetTextScale(bLargest ? AshinUiSettingsLimits::MinTextScale : GetTextScale() + AshinUiSettingsLimits::TextScaleStep);
}
