#include "Player/AshinCharacter.h"

#include "AshinLog.h"
#include "Audio/AshinHeroSoundComponent.h"
#include "Camera/CameraComponent.h"
#include "Combat/AshinCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Misc/PackageName.h"
#include "Player/AshinInputSubsystem.h"
#include "Player/AshinMovementComponent.h"
#include "UI/AshinJournalSubsystem.h"
#include "UI/AshinMenuSubsystem.h"
#include "UI/AshinUiSubsystem.h"
#include "World/AshinInteractable.h"

namespace
{
	/** The rig is 176 cm tall. */
	constexpr float CapsuleHalfHeight = 88.f;
	constexpr float CapsuleRadius = 30.f;
	/** Holds the player's control from a defeat until health returns. */
	const FName DefeatedLock(TEXT("Defeated"));
}

AAshinCharacter::AAshinCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UAshinMovementComponent>(ACharacter::CharacterMovementComponentName))
	, BodyMesh(FSoftObjectPath(TEXT("/Game/Ashin/Characters/Ashin/Imported/SK_Ashin.SK_Ashin")))
{
	PrimaryActorTick.bCanEverTick = true;
	// The camera reads the position the hero has after this frame's movement.
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);
	// Characters pass through each other: a roll must get past an enemy, and the wolf must not block the trail.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -CapsuleHalfHeight));

	Combat = CreateDefaultSubobject<UAshinCombatComponent>(TEXT("Combat"));
	Sounds = CreateDefaultSubobject<UAshinHeroSoundComponent>(TEXT("Sounds"));

	SideCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SideCamera"));
	SideCamera->SetupAttachment(GetRootComponent());
	SideCamera->SetUsingAbsoluteLocation(true);
	SideCamera->SetUsingAbsoluteRotation(true);
	SideCamera->bUsePawnControlRotation = false;
}

UAshinMovementComponent* AAshinCharacter::GetAshinMovement() const
{
	return CastChecked<UAshinMovementComponent>(GetCharacterMovement());
}

void AAshinCharacter::BeginPlay()
{
	Combat->RollElapsedSource.BindUObject(GetAshinMovement(), &UAshinMovementComponent::GetRollElapsed);
	Combat->OnHurt.AddUniqueDynamic(this, &AAshinCharacter::OnHurt);
	Combat->OnDefeated.AddUniqueDynamic(this, &AAshinCharacter::OnDefeated);
	Combat->OnHealthChanged.AddUniqueDynamic(this, &AAshinCharacter::OnHealthChanged);
	Super::BeginPlay();

	if (FPackageName::DoesPackageExist(BodyMesh.GetLongPackageName()))
	{
		GetMesh()->SetSkeletalMeshAsset(BodyMesh.LoadSynchronous());
	}
	else
	{
		UE_LOG(LogAshin, Warning, TEXT("%s is missing, the hero is invisible. Run tools/import/import_act1.py."), *BodyMesh.ToString());
	}

	PlaceBody(GetAshinMovement()->GetFacing() > 0 ? 0.f : 180.f);
	SideCamera->SetFieldOfView(CameraSettings.FieldOfView);
	CameraRig.Snap(GetFeetLocation(), GetAshinMovement()->GetFacing(), CameraSettings);
	PlaceCamera(CameraRig.GetCenter());
}

void AAshinCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UAshinMovementComponent* Movement = GetAshinMovement();

	// 0 to 180 passes through 90, so the hero turns facing the camera.
	const float TargetYaw = Movement->GetFacing() > 0 ? 0.f : 180.f;
	PlaceBody(FMath::FInterpConstantTo(BodyYaw, TargetYaw, DeltaTime, Movement->GetSettings().TurnRate));

	PlaceCamera(CameraRig.Tick(DeltaTime, GetFeetLocation(), Movement->GetFacing(), Movement->IsMovingOnGround(), CameraSettings));
}

void AAshinCharacter::PlaceBody(float WorldYaw)
{
	BodyYaw = WorldYaw;
	const float ActorYaw = GetAshinMovement()->GetFacing() > 0 ? 0.f : 180.f;
	GetMesh()->SetRelativeRotation(FRotator(0.f, BodyYaw - ActorYaw, 0.f));
}

void AAshinCharacter::PlaceCamera(const FVector& Center)
{
	// From +Y looking along -Y, +X is on the right of the screen.
	SideCamera->SetWorldLocationAndRotation(Center + FVector::YAxisVector * CameraSettings.Distance, FRotator(0.f, -90.f, 0.f));
}

void AAshinCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	UAshinInputSubsystem* Input = PlayerController ? ULocalPlayer::GetSubsystem<UAshinInputSubsystem>(PlayerController->GetLocalPlayer()) : nullptr;
	UEnhancedInputComponent* Bindings = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input || !Bindings)
	{
		UE_LOG(LogAshin, Error, TEXT("The hero has no input: Enhanced Input is not set up in DefaultInput.ini."));
		return;
	}

	const UAshinInputActions* Actions = Input->GetActions();
	Bindings->BindAction(Actions->Move.Get(), ETriggerEvent::Triggered, this, &AAshinCharacter::OnMove);
	Bindings->BindAction(Actions->Jump.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnJumpPressed);
	Bindings->BindAction(Actions->Jump.Get(), ETriggerEvent::Completed, this, &AAshinCharacter::OnJumpReleased);
	Bindings->BindAction(Actions->Interact.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnInteract);
	Bindings->BindAction(Actions->Roll.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnRoll);
	Bindings->BindAction(Actions->Staff.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnStaff);
	Bindings->BindAction(Actions->Journal.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnJournal);
	Bindings->BindAction(Actions->Pause.Get(), ETriggerEvent::Started, this, &AAshinCharacter::OnPause);
	Input->SetGameplayInputEnabled(true);
	PlayerController->GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->AttachHero(Combat);
	PlayerController->GetLocalPlayer()->GetSubsystem<UAshinMenuSubsystem>()->HandleHeroReady();
}

void AAshinCharacter::OnMove(const FInputActionValue& Value)
{
	GetAshinMovement()->SetMoveInput(Value.Get<float>());
}

void AAshinCharacter::OnJumpPressed()
{
	GetAshinMovement()->PressJump();
}

void AAshinCharacter::OnJumpReleased()
{
	GetAshinMovement()->ReleaseJump();
}

void AAshinCharacter::OnRoll()
{
	// Learned in scene I.03. An unknown tag would be a broken Config/Tags/Act1.ini, so let it be reported.
	const FGameplayTag Ability = FGameplayTag::RequestGameplayTag(TEXT("act1.ability.roll"));
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance());
	if (Progress && Progress->HasFact(Ability) && !Combat->IsAttacking())
	{
		GetAshinMovement()->TryRoll();
	}
}

void AAshinCharacter::OnJournal()
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (UAshinJournalSubsystem* Journal = PlayerController ? ULocalPlayer::GetSubsystem<UAshinJournalSubsystem>(PlayerController->GetLocalPlayer()) : nullptr)
	{
		Journal->ToggleJournal();
	}
}

void AAshinCharacter::OnPause()
{
	// Bound only for a local player, see SetupPlayerInputComponent. The menu itself handles the button that closes it.
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (UAshinMenuSubsystem* Menus = PlayerController ? ULocalPlayer::GetSubsystem<UAshinMenuSubsystem>(PlayerController->GetLocalPlayer()) : nullptr)
	{
		Menus->TogglePause();
	}
}

void AAshinCharacter::OnStaff()
{
	// Combat checks the staff itself. A lock covers scenes, a push and hanging on a ledge.
	if (!GetAshinMovement()->IsMovementLocked())
	{
		Combat->TryStaffAttack();
	}
}

void AAshinCharacter::OnHurt(int32 KnockbackDirection)
{
	const FAshinHeroCombatTuning& Tuning = Combat->GetTuning();
	GetAshinMovement()->ApplyKnockback(KnockbackDirection, Tuning.KnockbackDistance, Tuning.KnockbackSeconds);
}

void AAshinCharacter::OnDefeated()
{
	GetAshinMovement()->AddMovementLock(DefeatedLock);
}

void AAshinCharacter::OnHealthChanged(int32 Current, int32 Max)
{
	if (Current > 0)
	{
		GetAshinMovement()->RemoveMovementLock(DefeatedLock);
	}
}

void AAshinCharacter::SetAssistMode(bool bEnabled)
{
	GetAshinMovement()->SetAssistMode(bEnabled);
	Combat->SetAssistMode(bEnabled);
}

void AAshinCharacter::OnInteract()
{
	if (GetAshinMovement()->IsMovementLocked())
	{
		return;
	}
	if (IAshinInteractable* Target = Cast<IAshinInteractable>(FindInteractable()))
	{
		Target->Interact(this);
	}
}

AActor* AAshinCharacter::FindInteractable() const
{
	TArray<AActor*> Reachable;
	GetCapsuleComponent()->GetOverlappingActors(Reachable);

	AActor* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (AActor* Actor : Reachable)
	{
		const IAshinInteractable* Interactable = Cast<IAshinInteractable>(Actor);
		const double Distance = FVector::DistSquared(GetActorLocation(), Actor->GetActorLocation());
		if (Interactable && Interactable->CanInteract(this) && Distance < NearestDistance)
		{
			Nearest = Actor;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

void AAshinCharacter::RestoreAt(FVector CapsuleLocation, int32 Facing)
{
	TeleportTo(CapsuleLocation, FRotator(0.f, Facing < 0 ? 180.f : 0.f, 0.f), /*bIsATest=*/false, /*bNoCheck=*/true);
}

void AAshinCharacter::TeleportSucceeded(bool bIsATest)
{
	Super::TeleportSucceeded(bIsATest);
	if (bIsATest)
	{
		return;
	}
	UAshinMovementComponent* Movement = GetAshinMovement();
	Movement->SetFacing(FMath::Abs(GetActorRotation().Yaw) > 90.f ? -1 : 1);
	Movement->ResetMotion();
	PlaceBody(Movement->GetFacing() > 0 ? 0.f : 180.f);
	CameraRig.Snap(GetFeetLocation(), Movement->GetFacing(), CameraSettings);
	PlaceCamera(CameraRig.GetCenter());
}

bool AAshinCharacter::IsInView(FVector Point, float Margin) const
{
	return CameraRig.IsInView(Point, Margin, SideCamera->AspectRatio, CameraSettings);
}

void AAshinCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	RestoreAt(GetAshinMovement()->GetLastGroundedLocation(), GetAshinMovement()->GetFacing());
}

FVector AAshinCharacter::GetFeetLocation() const
{
	return GetActorLocation() - FVector::ZAxisVector * GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}
