#pragma once

#include "CoreMinimal.h"
#include "Player/AshinKeyBindings.h"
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

	/** Maps the actions to these keys, in place of the former ones. */
	void MapKeys(const FAshinKeyBindings& Bindings);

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
UCLASS(Config = GameUserSettings)
class ASHIN_API UAshinInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Ashin|Input")
	const UAshinInputActions* GetActions() const { return Actions; }

	UFUNCTION(BlueprintCallable, Category = "Ashin|Input")
	void SetGameplayInputEnabled(bool bEnabled);

	const FAshinKeyBindings& GetBindings() const { return Bindings; }

	/** Gives a key to an action and keeps it in the user settings. An action that had the key gets the former one. */
	void SetKey(FName Id, const FKey& Key);

	/** Returns one device to the keys of the spec. */
	void ResetKeys(bool bGamepad);

private:
	/** Saves the keys and puts them to work at once. */
	void KeepKeys();

	/** Keys that differ from the spec, see FAshinKeyBindings::Save. */
	UPROPERTY(Config)
	TArray<FString> ChangedKeys;

	FAshinKeyBindings Bindings;

	UPROPERTY()
	TObjectPtr<UAshinInputActions> Actions;
};
