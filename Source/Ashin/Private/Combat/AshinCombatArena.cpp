#include "Combat/AshinCombatArena.h"

#include "AshinLog.h"
#include "Combat/AshinCombatComponent.h"
#include "Combat/AshinEnemy.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"

AAshinCombatArena::AAshinCombatArena()
{
	PrimaryActorTick.bCanEverTick = true;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(500.0f, 100.0f, 250.0f));
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetCollisionObjectType(ECC_WorldDynamic);
	Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = Zone;

	SafePoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SafePoint"));
	SafePoint->SetupAttachment(Zone);
	SafePoint->SetRelativeLocation(FVector(-700.0f, 0.0f, 0.0f));
}

void AAshinCombatArena::BeginPlay()
{
	Super::BeginPlay();

	if (Enemy)
	{
		Enemy->OnDefeated.AddDynamic(this, &AAshinCombatArena::HandleEnemyDefeated);
	}
	else
	{
		UE_LOG(LogAshin, Error, TEXT("%s: no enemy is assigned"), *GetName());
	}
	if (!EncounterTag.IsValid())
	{
		UE_LOG(LogAshin, Error, TEXT("%s: no encounter tag, the victory will not be saved"), *GetName());
	}
	if (UAshinProgressSubsystem* Progress = GetProgress())
	{
		Progress->OnProgressRestored.AddDynamic(this, &AAshinCombatArena::HandleProgressRestored);
		if (Progress->HasFact(EncounterTag))
		{
			HandleProgressRestored();
		}
	}

	EnterIfHeroInside();
}

void AAshinCombatArena::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAshinProgressSubsystem* Progress = GetProgress())
	{
		Progress->OnProgressRestored.RemoveDynamic(this, &AAshinCombatArena::HandleProgressRestored);
	}
	ReleaseHero();
	Super::EndPlay(EndPlayReason);
}

void AAshinCombatArena::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bRestartPending)
	{
		RestartLeft -= DeltaSeconds;
		if (RestartLeft <= 0.0f)
		{
			RestartAttempt();
		}
	}
}

void AAshinCombatArena::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	// Only the hero has this component, so companions and families never start a fight.
	if (UAshinCombatComponent* HeroCombat = OtherActor ? OtherActor->FindComponentByClass<UAshinCombatComponent>() : nullptr)
	{
		HeroEntered(HeroCombat);
	}
}

void AAshinCombatArena::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	const UAshinCombatComponent* HeroCombat = Hero.Get();
	// A defeated hero may be pushed out of the zone; the pending return still has to happen.
	if (!HeroCombat || HeroCombat->GetOwner() != OtherActor || bRestartPending)
	{
		return;
	}
	Encounter.Leave();
	if (Enemy)
	{
		Enemy->Disengage();
	}
	ReleaseHero();
	OnCombatEnded.Broadcast(false);
}

void AAshinCombatArena::RestartAttempt()
{
	UAshinCombatComponent* HeroCombat = Hero.Get();
	bRestartPending = false;
	if (!HeroCombat)
	{
		return;
	}

	Encounter.Restart();
	if (Enemy && !Encounter.IsCompleted())
	{
		Enemy->ResetToStart();
	}
	// Released first, so the end of the overlap caused by the teleport is not taken for walking out.
	ReleaseHero();

	// TeleportTo, because the hero stops, turns and cuts the camera only on a teleport.
	AActor* HeroActor = HeroCombat->GetOwner();
	HeroActor->TeleportTo(
		SafePoint->GetComponentLocation(), SafePoint->GetComponentRotation(), /*bIsATest=*/false, /*bNoCheck=*/true);
	HeroCombat->RefillHealth();
	OnCombatEnded.Broadcast(false);

	if (Zone->IsOverlappingActor(HeroActor))
	{
		UE_LOG(LogAshin, Warning, TEXT("%s: the safe point is inside the zone, the fight starts again at once"), *GetName());
		EnterIfHeroInside();
	}
}

void AAshinCombatArena::SetAssistMode(bool bInAssist)
{
	if (Enemy)
	{
		Enemy->SetAssistMode(bInAssist);
	}
}

void AAshinCombatArena::HandleHeroDefeated()
{
	bRestartPending = true;
	RestartLeft = DefeatReactionSeconds;
}

void AAshinCombatArena::HandleEnemyDefeated()
{
	if (!Encounter.Complete())
	{
		return;
	}
	if (UAshinProgressSubsystem* Progress = GetProgress())
	{
		Progress->AddFact(EncounterTag);
	}
	// If Ashin fell on the same frame, he still has to be brought back, so he is released later.
	if (!bRestartPending)
	{
		ReleaseHero();
	}
	OnCombatEnded.Broadcast(true);
}

void AAshinCombatArena::HandleProgressRestored()
{
	const UAshinProgressSubsystem* Progress = GetProgress();
	const bool bCompleted = Progress && Progress->HasFact(EncounterTag);
	bRestartPending = false;
	ReleaseHero();
	Encounter.RestoreCompleted(bCompleted);
	if (!Enemy)
	{
		return;
	}
	if (bCompleted)
	{
		Enemy->RemoveAsFinished();
	}
	else
	{
		Enemy->ResetToStart();
		EnterIfHeroInside();
	}
}

void AAshinCombatArena::EnterIfHeroInside()
{
	TArray<AActor*> Inside;
	GetOverlappingActors(Inside, APawn::StaticClass());
	for (AActor* Actor : Inside)
	{
		if (UAshinCombatComponent* HeroCombat = Actor->FindComponentByClass<UAshinCombatComponent>())
		{
			HeroEntered(HeroCombat);
		}
	}
}

void AAshinCombatArena::HeroEntered(UAshinCombatComponent* InHero)
{
	if (bRestartPending || Hero.IsValid() || !Enemy)
	{
		return;
	}
	const bool bRefill = Encounter.Enter();
	if (!Encounter.IsActive())
	{
		return;
	}

	Hero = InHero;
	InHero->OnDefeated.AddUniqueDynamic(this, &AAshinCombatArena::HandleHeroDefeated);
	if (bRefill)
	{
		InHero->RefillHealth();
	}
	InHero->SetInCombat(true);

	const FBox Bounds = Zone->Bounds.GetBox();
	Enemy->Engage(InHero, Bounds.Min.X, Bounds.Max.X);
	// Not an error when missing: the card tags come with the route book.
	const FGameplayTag Card = FGameplayTag::RequestGameplayTag(Enemy->GetCardFact(), /*ErrorIfNotFound=*/false);
	UAshinProgressSubsystem* Progress = GetProgress();
	if (Progress && Card.IsValid())
	{
		Progress->AddFact(Card);
	}
	OnCombatStarted.Broadcast();
}

void AAshinCombatArena::ReleaseHero()
{
	if (UAshinCombatComponent* HeroCombat = Hero.Get())
	{
		HeroCombat->OnDefeated.RemoveDynamic(this, &AAshinCombatArena::HandleHeroDefeated);
		HeroCombat->SetInCombat(false);
		// A loaded save or an unloaded level cancels the pending return; Ashin must not stay defeated after it.
		if (HeroCombat->GetHealth() <= 0)
		{
			HeroCombat->RefillHealth();
		}
	}
	Hero.Reset();
}

UAshinProgressSubsystem* AAshinCombatArena::GetProgress() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UAshinProgressSubsystem>() : nullptr;
}
