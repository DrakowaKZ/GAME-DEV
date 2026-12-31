#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/AshinInteractable.h"
#include "AshinPlankSlot.generated.h"

class AAshinPlank;
class UBoxComponent;

/** A place on the bank from which Ashin sets the bridge section. */
UCLASS()
class ASHIN_API AAshinPlankSlot : public AActor, public IAshinInteractable
{
	GENERATED_BODY()

public:
	AAshinPlankSlot();

	virtual bool CanInteract(const APawn* Pawn) const override;
	virtual bool Interact(APawn* Pawn) override;

	/** World position of the section's centre when it stands here. */
	FVector GetPlankLocation() const;

protected:
	/** Ashin must stand here, on the bank and off the section. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	/** Centre of the section, relative to this actor. */
	UPROPERTY(EditInstanceOnly, Category = "Ashin", meta = (MakeEditWidget))
	FVector PlankOffset = FVector(230.f, 0.f, -100.f);

	UPROPERTY(EditInstanceOnly, Category = "Ashin")
	TObjectPtr<AAshinPlank> Plank;
};
