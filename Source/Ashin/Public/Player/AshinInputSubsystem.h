#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "AshinInputSubsystem.generated.h"

class UInputAction;
class UInputMappingContext;

/** Every gameplay action of the spec's control table. Actions are bound by the system that performs them. */
UCLASS()
class ASHIN_API UAshinInputActions : public UObject
{
	GENERATED_BODY()

public:
	/** Creates the actions and maps the default keyboard and gamepad keys. */
	void Build();

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Move;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Jump;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Interact;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Staff;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Sling;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Roll;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> TrailEcho;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> LookAhead;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Journal;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputAction> Pause;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Input")
	TObjectPtr<UInputMappingContext> Gameplay;
};

/**
 * Owns the gameplay input of the local player and turns it on and off.
 * Menus have their own input, so B rolls in the game and goes back in a menu.
 */
UCLASS()
class ASHIN_API UAshinInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Ashin|Input")
	const UAshinInputActions* GetActions() const { return Actions; }

	UFUNCTION(BlueprintCallable, Category = "Ashin|Input")
	void SetGameplayInputEnabled(bool bEnabled);

private:
	UPROPERTY()
	TObjectPtr<UAshinInputActions> Actions;
};
