#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/AshinCameraRig.h"
#include "AshinCharacter.generated.h"

class UAshinCombatComponent;
class UAshinHeroSoundComponent;
class UAshinMovementComponent;
class UCameraComponent;
class USkeletalMesh;
struct FInputActionValue;

/** The hero: gameplay input, movement, combat and the side camera. */
UCLASS()
class ASHIN_API AAshinCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AAshinCharacter(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Ashin|Movement")
	UAshinMovementComponent* GetAshinMovement() const;

	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	UAshinCombatComponent* GetCombat() const { return Combat; }

	/** Switches assist mode for the jump and for the roll protection. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void SetAssistMode(bool bEnabled);

	/** Puts the hero at a safe point and moves the camera there without a pan. Facing is 1 or -1. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void RestoreAt(FVector CapsuleLocation, int32 Facing);

	/** True when the player can see the point. Enemies check it before preparing an attack. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Camera")
	bool IsInView(FVector Point, float Margin = 0.f) const;

	/** The nearest object in reach that answers the Interact button, or null. The on-screen prompt uses it too. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Interaction")
	AActor* FindInteractable() const;

	virtual void Tick(float DeltaTime) override;
	/** Any TeleportTo stops the hero and cuts the camera to the new place. */
	virtual void TeleportSucceeded(bool bIsATest) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	/** Falling out of the level returns the hero to the last ground instead of destroying it. */
	virtual void FellOutOfWorld(const UDamageType& DamageType) override;

protected:
	virtual void BeginPlay() override;

private:
	void OnMove(const FInputActionValue& Value);
	void OnJumpPressed();
	void OnJumpReleased();
	void OnInteract();
	void OnRoll();
	void OnStaff();
	void OnPause();
	void OnJournal();
	UFUNCTION()
	void OnHurt(int32 KnockbackDirection);
	UFUNCTION()
	void OnDefeated();
	UFUNCTION()
	void OnHealthChanged(int32 Current, int32 Max);
	FVector GetFeetLocation() const;
	void PlaceCamera(const FVector& Center);
	void PlaceBody(float WorldYaw);

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UAshinCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UAshinHeroSoundComponent> Sounds;

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UCameraComponent> SideCamera;

	UPROPERTY(EditDefaultsOnly, Category = "Ashin")
	FAshinCameraSettings CameraSettings;

	/** Imported from art that is not in the repository, so it may be missing. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin")
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	FAshinCameraRig CameraRig;
	/** World yaw of the mesh, 0 along +X and 180 along -X. */
	float BodyYaw = 0.f;
};
