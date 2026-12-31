#include "Audio/AshinHeroSoundComponent.h"

#include "Audio/AshinSoundBank.h"
#include "Combat/AshinCombatComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/AshinCharacter.h"
#include "Player/AshinMovementComponent.h"
#include "Sound/SoundBase.h"

namespace AshinHeroSounds
{
	const TCHAR* const StepPrefix = TEXT("audio.ashin.step.");
}

UAshinHeroSoundComponent::UAshinHeroSoundComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the movement of this frame.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UAshinHeroSoundComponent::BeginPlay()
{
	Super::BeginPlay();

	const AAshinCharacter* Hero = CastChecked<AAshinCharacter>(GetOwner());
	UAshinCombatComponent* Combat = Hero->GetCombat();
	Combat->OnStaffStarted.AddUniqueDynamic(this, &UAshinHeroSoundComponent::OnStaffStarted);
	Combat->OnStrikeLanded.AddUniqueDynamic(this, &UAshinHeroSoundComponent::OnStrikeLanded);
	Combat->OnHurt.AddUniqueDynamic(this, &UAshinHeroSoundComponent::OnHurt);
	Hero->GetAshinMovement()->OnRollStarted.AddUObject(this, &UAshinHeroSoundComponent::OnRollStarted);

	// Loading a save restores facts without these events, so a loaded game does not replay old sounds.
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetWorld()->GetGameInstance()))
	{
		Progress->OnFactAdded.AddUniqueDynamic(this, &UAshinHeroSoundComponent::OnFactAdded);
		Progress->OnCheckpointReached.AddUniqueDynamic(this, &UAshinHeroSoundComponent::OnCheckpointReached);
	}
	StartAmbience();
}

void UAshinHeroSoundComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AAshinCharacter* Hero = CastChecked<AAshinCharacter>(GetOwner());
	const UAshinMovementComponent* Movement = Hero->GetAshinMovement();
	FAshinMotion Now;
	Now.bGrounded = Movement->IsMovingOnGround();
	Now.bRolling = Movement->GetRollElapsed() >= 0.f;
	Now.bOnLedge = Movement->IsOnLedge();
	Now.Speed = FMath::Abs(static_cast<float>(Movement->Velocity.X));
	Now.VerticalSpeed = static_cast<float>(Movement->Velocity.Z);

	switch (Motion.Tick(DeltaTime, Now))
	{
	case EAshinMotionSound::Step:
		PlayNamed(FindStep(*Hero));
		break;
	case EAshinMotionSound::Jump:
		PlayNamed(TEXT("audio.ashin.jump"));
		break;
	case EAshinMotionSound::Land:
		PlayNamed(TEXT("audio.ashin.land"));
		break;
	case EAshinMotionSound::LedgeGrab:
		PlayNamed(TEXT("audio.ashin.ledge_grab"));
		break;
	default:
		break;
	}
}

void UAshinHeroSoundComponent::OnStaffStarted()
{
	PlayNamed(TEXT("audio.staff.swing"));
}

void UAshinHeroSoundComponent::OnStrikeLanded(EAshinHitResult Result, FVector Location)
{
	PlayNamed(Result == EAshinHitResult::Blocked ? TEXT("audio.enemy.block") : TEXT("audio.staff.hit_stone"));
}

void UAshinHeroSoundComponent::OnHurt(int32 KnockbackDirection)
{
	PlayNamed(TEXT("audio.ashin.hurt"));
}

void UAshinHeroSoundComponent::OnRollStarted()
{
	PlayNamed(TEXT("audio.ashin.jump"));
}

void UAshinHeroSoundComponent::OnFactAdded(FGameplayTag Fact)
{
	if (Fact.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("act1.item"))))
	{
		PlayNamed(TEXT("audio.ashin.item_pickup"));
	}
}

void UAshinHeroSoundComponent::OnCheckpointReached(FGameplayTag Checkpoint)
{
	PlayNamed(TEXT("audio.ui.checkpoint"));
}

void UAshinHeroSoundComponent::PlayNamed(FName Event)
{
	PlayEvent(FGameplayTag::RequestGameplayTag(Event));
}

void UAshinHeroSoundComponent::StartAmbience() const
{
	for (const FName Event : Ambience)
	{
		const FAshinSoundEvent* Entry = Bank ? Bank->FindEvent(FGameplayTag::RequestGameplayTag(Event)) : nullptr;
		const int32 Take = Entry ? UAshinSoundBank::PickTake(Entry->Takes.Num(), INDEX_NONE, FMath::FRand()) : INDEX_NONE;
		if (Take != INDEX_NONE && Entry->Takes[Take])
		{
			// The import marks ambience as looping. It ends with the level and is silent during a pause.
			UGameplayStatics::PlaySound2D(this, Entry->Takes[Take], AmbienceVolume, 1.f, 0.f, nullptr, GetOwner(), /*bIsUISound=*/false);
		}
	}
}

FName UAshinHeroSoundComponent::FindStep(const AAshinCharacter& Hero) const
{
	const UPrimitiveComponent* Floor = Hero.GetMovementBase();
	const AActor* Ground = Floor ? Floor->GetOwner() : nullptr;
	if (Ground)
	{
		for (const FName Tag : Ground->Tags)
		{
			if (Tag.ToString().StartsWith(AshinHeroSounds::StepPrefix))
			{
				return Tag;
			}
		}
	}
	return DefaultStep;
}
