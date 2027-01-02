#include "Companion/BozGurd.h"

#include "AshinLog.h"
#include "Audio/AshinSoundEventComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

#if ENABLE_DRAW_DEBUG
static TAutoConsoleVariable<bool> CVarBozGurdDebug(
	TEXT("Ashin.BozGurd.Debug"), false, TEXT("Draw Boz Gurd's state, route position and look target."));
#endif

ABozGurd::ABozGurd()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Voice = CreateDefaultSubobject<UAshinSoundEventComponent>(TEXT("Voice"));
}

void ABozGurd::BeginPlay()
{
	Super::BeginPlay();
	OnSignal.AddDynamic(Voice.Get(), &UAshinSoundEventComponent::PlayEvent);

	if (!Route)
	{
		UE_LOG(LogAshin, Warning, TEXT("%s has no route and will stand still."), *GetName());
	}
	StartRoute(Route);
}

void ABozGurd::StartRoute(ABozGurdRoute* NewRoute)
{
	Route = NewRoute;
	if (!Route)
	{
		return;
	}

	Stops = Route->GetSortedStops();
	TArray<float> StopDistances;
	for (const FBozGurdStop& Stop : Stops)
	{
		StopDistances.Add(Route->ProjectLocation(Route->ActorToWorld().TransformPosition(Stop.Location)));
	}
	Brain.Reset(Tuning, StopDistances, Route->GetLength());
	PlaceOnRoute();
	HandleStateChange();
}

void ABozGurd::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Route || !Hero)
	{
		return;
	}

	FBozGurdInput Input;
	Input.HeroDistance = Route->ProjectHero(Hero->GetActorLocation());
	Input.HeroSpeed = Hero->GetVelocity().Size();
	Input.bAssistMode = bAssistMode;
	Input.DeltaSeconds = DeltaSeconds;

	const EBozGurdState Previous = Brain.GetState();
	Brain.Advance(Input);
	PlaceOnRoute();
	if (Brain.GetState() != Previous)
	{
		HandleStateChange();
	}
	DrawDebug();
}

bool ABozGurd::GetLookTarget(FVector& OutWorldLocation) const
{
	if (!Route)
	{
		return false;
	}

	if (Brain.GetState() == EBozGurdState::Point && Stops.IsValidIndex(Brain.GetNextStop()))
	{
		OutWorldLocation = Route->ActorToWorld().TransformPosition(Stops[Brain.GetNextStop()].LookAt);
		return true;
	}

	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Brain.GetState() == EBozGurdState::Wait && Hero)
	{
		OutWorldLocation = Hero->GetPawnViewLocation();
		return true;
	}
	return false;
}

void ABozGurd::PlaceOnRoute()
{
	const FTransform OnRoute = Route->GetTransformAt(Brain.GetDistance());
	FRotator Rotation = OnRoute.Rotator();
	Rotation.Roll = 0.f;
	SetActorLocationAndRotation(OnRoute.GetLocation() - FVector(0.f, DepthOffset, 0.f), Rotation);
}

void ABozGurd::HandleStateChange()
{
	const EBozGurdState State = Brain.GetState();
	UE_LOG(LogAshin, Verbose, TEXT("%s: %s at %.0f cm"), *GetName(), *UEnum::GetValueAsString(State), Brain.GetDistance());

	OnStateChanged.Broadcast(State);
	if (State == EBozGurdState::Point && Stops.IsValidIndex(Brain.GetNextStop()))
	{
		OnSignal.Broadcast(Stops[Brain.GetNextStop()].Signal);
	}
}

void ABozGurd::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	if (!CVarBozGurdDebug.GetValueOnGameThread())
	{
		return;
	}

	// The wolf is about 100 cm tall and its eyes are at about 83 cm.
	const FVector Head = GetActorTransform().TransformPosition(FVector(60.f, 0.f, 83.f));
	const FString Label = FString::Printf(TEXT("%s %.0f / %.0f cm"),
		*UEnum::GetValueAsString(Brain.GetState()), Brain.GetDistance(), Route->GetLength());
	DrawDebugString(GetWorld(), Head + FVector(0.f, 0.f, 50.f), Label, nullptr, FColor::White, 0.f, true);

	FVector Target;
	if (GetLookTarget(Target))
	{
		DrawDebugLine(GetWorld(), Head, Target, FColor::Yellow, false, 0.f, 0, 2.f);
	}
#endif
}
