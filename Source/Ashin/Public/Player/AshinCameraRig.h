#pragma once

#include "CoreMinimal.h"
#include "AshinCameraRig.generated.h"

/** Framing of the side camera. Lengths in cm at the depth where the hero walks. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinCameraSettings
{
	GENERATED_BODY()

	/** Horizontal. A narrow angle keeps the depth of the valley without bending the platforms. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "5", ClampMax = "120", Units = "deg"))
	float FieldOfView = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float Distance = 1400.f;

	/** How far the view is shifted in the direction the hero faces. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float LeadDistance = 150.f;

	/** Time to shift the view from one side to the other. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.01", Units = "s"))
	float LeadTime = 0.6f;

	/** The hero must face the new way this long before the view starts to shift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "s"))
	float TurnDelay = 0.25f;

	/** Height of the view centre above the ground the hero stands on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CenterHeight = 120.f;

	/** Share of the remaining height covered per second, higher is faster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float HeightFollowRate = 6.f;

	/** The feet may rise this far above the followed ground before the view goes up. Must exceed the jump height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float MaxFeetAbove = 185.f;

	/** The feet may drop this far below the followed ground before the view goes down with them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float MaxFeetBelow = 100.f;
};

/**
 * Decides which point of the XZ plane the side camera looks at. Knows nothing about the scene.
 * The height follows the ground, not every jump. Spec: section 4, "Камера".
 */
class ASHIN_API FAshinCameraRig
{
public:
	/** Jumps straight to the hero, for the first frame and after a teleport. */
	void Snap(const FVector& Feet, int32 Facing, const FAshinCameraSettings& Settings);

	/** Moves the view and returns its centre. */
	FVector Tick(float DeltaTime, const FVector& Feet, int32 Facing, bool bGrounded, const FAshinCameraSettings& Settings);

	FVector GetCenter() const { return Center; }

	/** True when the point is inside the frame, at least Margin cm from its edge. Exact at the hero's depth. */
	bool IsInView(const FVector& Point, float Margin, float AspectRatio, const FAshinCameraSettings& Settings) const;

private:
	FVector Center = FVector::ZeroVector;
	float GroundZ = 0.f;
	/** -1 is fully shifted along -X, 1 along +X. */
	float Lead = 1.f;
	int32 LeadDirection = 1;
	float TurnTime = 0.f;
};
