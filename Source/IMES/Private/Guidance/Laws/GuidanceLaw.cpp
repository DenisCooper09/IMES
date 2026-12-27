#include "Guidance/Laws/GuidanceLaw.h"

#include "Missile/Missile.h"

FGuidanceCommand FGuidanceLaw::ComputeGuidance(
	const FMissileState& State,
	const FVector&       TargetPosition,
	const FVector&       TargetVelocity,
	const double         DeltaTime) const
{
	FEngagementGeometry Geometry;

	if (!ComputeEngagementGeometry(State, TargetPosition, TargetVelocity, Geometry))
		return FGuidanceCommand();

	return ComputeGuidanceCommand(State, Geometry, DeltaTime);
}

bool FGuidanceLaw::ComputeEngagementGeometry(
	const FMissileState& State,
	const FVector&       TargetPosition,
	const FVector&       TargetVelocity,
	FEngagementGeometry& Geometry)
{
	Geometry.TargetPosition = TargetPosition;
	Geometry.TargetVelocity = TargetVelocity;

	Geometry.RelativePosition = TargetPosition - State.Kinematics.Position;
	Geometry.RangeSquared     = Geometry.RelativePosition.SizeSquared();

	if (Geometry.RangeSquared < UE_DOUBLE_SMALL_NUMBER)
		return false;

	Geometry.Range            = FMath::Sqrt(Geometry.RangeSquared);
	Geometry.HorizontalRange  = FVector2D(Geometry.RelativePosition.X, Geometry.RelativePosition.Y).Size();
	Geometry.LosUnit          = Geometry.RelativePosition / Geometry.Range;
	Geometry.RelativeVelocity = TargetVelocity - State.Kinematics.Velocity;
	Geometry.ClosingVelocity  = -(Geometry.RelativePosition | Geometry.RelativeVelocity) / Geometry.Range;
	Geometry.LosRate          = (Geometry.RelativePosition ^ Geometry.RelativeVelocity) / Geometry.RangeSquared;

	return true;
}
