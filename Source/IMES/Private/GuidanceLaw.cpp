#include "GuidanceLaw.h"

FGuidanceCommand UGuidanceLaw::ComputeGuidance(
	const FMissileState&,
	const FVector&,
	const FVector&,
	const double,
	const double) const
{
	return FGuidanceCommand();
}
