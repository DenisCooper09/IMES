#pragma once

#include "CoreMinimal.h"

struct FMissileConfig;
struct FMissileState;

/**
 * Computes 6-DOF aerodynamic forces and moments in the NED body frame using a linearized stability-derivative model.
 */
class IMES_API FMissileAerodynamics6DOF
{
public:
	static void ComputeForcesAndMoments(
		const FMissileConfig& Config,
		const FMissileState&  State,
		FVector&              OutNetBodyForce,
		FVector&              OutNetBodyMoment
	);
};
