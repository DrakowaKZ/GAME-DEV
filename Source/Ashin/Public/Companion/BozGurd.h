#pragma once

#include "CoreMinimal.h"
#include "Companion/BozGurdBrain.h"
#include "Companion/BozGurdRoute.h"
#include "GameFramework/Actor.h"
#include "BozGurd.generated.h"

class UAshinSoundEventComponent;
class USkeletalMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBozGurdOnStateChanged, EBozGurdState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBozGurdOnSignal, FGameplayTag, Signal);

/**
 * Boz Gurd, the guide wolf. Follows a hand-placed route and points at landmarks.
 * Has no collision: it cannot block Ashin, carry him, or be hit.
 * Console: Ashin.BozGurd.Debug 1 draws its state, route position and look target.
 */
UCLASS()
class ASHIN_API ABozGurd : public AActor
{
	GENERATED_BODY()

public:
	ABozGurd();

	virtual void Tick(float DeltaSeconds) override;

	/** Puts the wolf at the start of a route. Null leaves it where it stands. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Boz Gurd")
	void StartRoute(ABozGurdRoute* NewRoute);

	/** In assist mode the wolf repeats its signal sooner. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Boz Gurd")
	void SetAssistMode(bool bEnabled) { bAssistMode = bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Ashin|Boz Gurd")
	EBozGurdState GetState() const { return Brain.GetState(); }

	/** Speed for the locomotion animation, cm/s. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Boz Gurd")
	float GetMoveSpeed() const { return Brain.GetSpeed(); }

	/** Where the head should turn: the landmark while pointing, Ashin while waiting. False while leading. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Boz Gurd")
	bool GetLookTarget(FVector& OutWorldLocation) const;

	/** Fired on every state change. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Boz Gurd")
	FBozGurdOnStateChanged OnStateChanged;

	/** Fired each time the wolf starts pointing, including repeats. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Boz Gurd")
	FBozGurdOnSignal OnSignal;

protected:
	virtual void BeginPlay() override;

private:
	void PlaceOnRoute();
	void HandleStateChange();
	void DrawDebug() const;

	UPROPERTY(VisibleAnywhere, Category = "Boz Gurd")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	/** Voices every signal: the sound bank has an entry for each companion.signal tag. */
	UPROPERTY(VisibleAnywhere, Category = "Boz Gurd")
	TObjectPtr<UAshinSoundEventComponent> Voice;

	UPROPERTY(EditInstanceOnly, Category = "Boz Gurd")
	TObjectPtr<ABozGurdRoute> Route;

	UPROPERTY(EditAnywhere, Category = "Boz Gurd")
	FBozGurdTuning Tuning;

	/** How far behind Ashin's movement line the wolf walks, cm along -Y, away from the camera. */
	UPROPERTY(EditAnywhere, Category = "Boz Gurd")
	float DepthOffset = 60.f;

	/** Stops of the current route, in the order the brain counts them. */
	TArray<FBozGurdStop> Stops;

	FBozGurdBrain Brain;
	bool bAssistMode = false;
};
