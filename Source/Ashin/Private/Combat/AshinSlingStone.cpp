#include "Combat/AshinSlingStone.h"

#include "Combat/AshinCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The target may move away during the flight. */
	constexpr float ExtraDistanceScale = 1.25f;
	constexpr float StoneScale = 0.12f;
}

AAshinSlingStone::AAshinSlingStone()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(StoneScale));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Mesh->SetStaticMesh(Sphere.Object);
	RootComponent = Mesh;
}

void AAshinSlingStone::Launch(UAshinCombatComponent* InThrower, AActor* InTarget, int32 Facing, float InSpeed, float InRange)
{
	Thrower = InThrower;
	Target = InTarget;
	Direction = FVector::XAxisVector * (Facing < 0 ? -1.0 : 1.0);
	Speed = InSpeed;
	DistanceLeft = InRange * ExtraDistanceScale;
}

void AAshinSlingStone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector From = GetActorLocation();
	float Step = FMath::Min(Speed * DeltaSeconds, DistanceLeft);
	AActor* Aim = Target.Get();
	bool bArrived = false;
	if (Aim && !Aim->IsHidden())
	{
		const FVector ToAim = Aim->GetActorLocation() - From;
		const float Distance = ToAim.Size();
		Direction = ToAim.GetSafeNormal(UE_SMALL_NUMBER, Direction);
		bArrived = Distance <= Step;
		Step = FMath::Min(Step, Distance);
	}

	const FVector To = From + Direction * Step;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AshinSlingStone), /*bTraceComplex=*/false, this);
	Params.AddIgnoredActor(Aim);
	FHitResult Wall;
	if (GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		Destroy();
		return;
	}

	SetActorLocation(To);
	DistanceLeft -= Step;
	if (bArrived)
	{
		if (UAshinCombatComponent* Combat = Thrower.Get())
		{
			Combat->ResolveStone(Aim, To);
		}
		Destroy();
	}
	else if (DistanceLeft <= 0.0f)
	{
		Destroy();
	}
}
