#pragma once

#include "CoreMinimal.h"
#include "Math.generated.h"

static FVector UnrealToNed(const FVector& UnrealVec)
{
	return FVector(UnrealVec.X, UnrealVec.Y, -UnrealVec.Z) / 100.0;
}

static FVector NedToUnreal(const FVector& NedVec)
{
	return FVector(NedVec.X, NedVec.Y, -NedVec.Z) * 100.0;
}

USTRUCT(BlueprintType)
struct FMatrix3X3
{
	GENERATED_BODY()

	FMatrix3X3() = default;

	double& operator()(const int32 Row, const int32 Col);

	double operator()(const int32 Row, const int32 Col) const;

	FVector operator*(const FVector& V) const;

	FMatrix3X3 operator*(const FMatrix3X3& Other) const;

	FMatrix3X3 GetTransposed() const;

	static FMatrix3X3 WindToBody(double Alpha, double Beta);

private:
	double M[3 * 3] = {
		1.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		0.0, 0.0, 1.0
	};
};

USTRUCT(BlueprintType)
struct FQuaternion
{
	GENERATED_BODY()

	double X = 0.0;
	double Y = 0.0;
	double Z = 0.0;
	double W = 1.0;

	FQuaternion() = default;

	FQuaternion(const double X, const double Y, const double Z, const double W) : X(X), Y(Y), Z(Z), W(W)
	{
	}

	explicit operator FQuat() const { return FQuat(X, -Y, Z, W); }

	void Normalize();

	FMatrix3X3 ToDcm() const;

	FQuaternion operator*(const FQuaternion& Other) const;
};
