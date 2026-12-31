#pragma once

#include "CoreMinimal.h"
#include "World/AshinFactActor.h"
#include "World/AshinInteractable.h"
#include "World/AshinPlankState.h"
#include "AshinPlank.generated.h"

class AAshinPlankSlot;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnPlankPlaced, bool, bCorrect);

/**
 * Bridge section of scene I.03. Ashin takes it on the shore and sets it at one of two slots.
 * From then on either slot can call it over, until it stands at the correct one. Falling does not move it.
 */
UCLASS()
class ASHIN_API AAshinPlank : public AAshinFactActor, public IAshinInteractable
{
	GENERATED_BODY()

public:
	AAshinPlank();

	virtual bool CanInteract(const APawn* Pawn) const override;
	virtual bool Interact(APawn* Pawn) override;

	bool CanPlaceAt(const AAshinPlankSlot& Slot) const;
	bool PlaceAt(const AAshinPlankSlot& Slot);

	/** For the hint: a wrong place says that the gap is too wide. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|World")
	FAshinOnPlankPlaced OnPlaced;

protected:
	virtual void BeginPlay() override;
	virtual void ApplyState(bool bDone, bool bInstant) override;

	/** Area in which the Interact button takes the section; the section itself is solid. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Reach;

	/** The slot that solves the crossing. */
	UPROPERTY(EditInstanceOnly, Category = "Ashin")
	TObjectPtr<AAshinPlankSlot> CorrectSlot;

private:
	EAshinPlankPlace PlaceOf(const AAshinPlankSlot& Slot) const;
	void ShowAt(const FVector& Location);

	FAshinPlankState State;
	FVector HomeLocation = FVector::ZeroVector;
};
