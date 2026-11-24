#pragma once

#include "CoreMinimal.h"
#include "MissileMath.generated.h"

USTRUCT(BlueprintType)
struct FMatrix3X3
{
	GENERATED_BODY()

	FMatrix3X3() = default;

	static FMatrix3X3 Identity() { return FMatrix3X3(); }

	double& operator()(const int32 Row, const int32 Col);

	double operator()(const int32 Row, const int32 Col) const;

	FVector operator*(const FVector& V) const;

	FMatrix3X3 operator*(const FMatrix3X3& Other) const;

	FMatrix3X3 GetTransposed() const;

	static FMatrix3X3 FromQuaternion(const double A, const double B, const double C, const double D);

private:
	double M[3 * 3] = {
		1.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		0.0, 0.0, 1.0
	};
};
