#include "MissileMath.h"

double& FMatrix3X3::operator()(const int32 Row, const int32 Col)
{
	check(Row >= 0 && Row < 3 && Col >= 0 && Col < 3);
	return M[Row * 3 + Col];
}

double FMatrix3X3::operator()(const int32 Row, const int32 Col) const
{
	check(Row >= 0 && Row < 3 && Col >= 0 && Col < 3);
	return M[Row * 3 + Col];
}

FVector FMatrix3X3::operator*(const FVector& V) const
{
	return FVector(
		(*this)(0, 0) * V.X + (*this)(0, 1) * V.Y + (*this)(0, 2) * V.Z,
		(*this)(1, 0) * V.X + (*this)(1, 1) * V.Y + (*this)(1, 2) * V.Z,
		(*this)(2, 0) * V.X + (*this)(2, 1) * V.Y + (*this)(2, 2) * V.Z
	);
}

FMatrix3X3 FMatrix3X3::operator*(const FMatrix3X3& Other) const
{
	FMatrix3X3 Result;

	for (int32 i = 0; i < 3; ++i)
		for (int32 j = 0; j < 3; ++j)
			for (int32 k = 0; k < 3; ++k)
				Result(i, j) += (*this)(i, k) * Other(k, j);

	return Result;
}

FMatrix3X3 FMatrix3X3::GetTransposed() const
{
	FMatrix3X3 Result;

	for (int32 i = 0; i < 3; ++i)
		for (int32 j = 0; j < 3; ++j)
			Result(i, j) = (*this)(j, i);

	return Result;
}

void FQuaternion::Normalize()
{
	if (const double Scale = 1 / FMath::Sqrt(X * X + Y * Y + Z * Z + W * W); Scale > UE_DOUBLE_SMALL_NUMBER)
	{
		X *= Scale;
		Y *= Scale;
		Z *= Scale;
		W *= Scale;
	}
}

FMatrix3X3 FQuaternion::ToDcm() const
{
	FMatrix3X3 R;

	const double Xx = X * X, Yy = Y * Y, Zz = Z * Z, Ww = W * W;

	R(0, 0) = Ww + Xx - Yy - Zz;
	R(0, 1) = 2.0 * (X * Y - Z * W);
	R(0, 2) = 2.0 * (X * Z + Y * W);

	R(1, 0) = 2.0 * (X * Y + Z * W);
	R(1, 1) = Ww - Xx + Yy - Zz;
	R(1, 2) = 2.0 * (Y * Z - X * W);

	R(2, 0) = 2.0 * (X * Z - Y * W);
	R(2, 1) = 2.0 * (Y * Z + X * W);
	R(2, 2) = Ww - Xx - Yy + Zz;

	return R;
}

FQuaternion FQuaternion::operator*(const FQuaternion& Other) const
{
	return FQuaternion(
		W * Other.X + X * Other.W + Y * Other.Z - Z * Other.Y,
		W * Other.Y - X * Other.Z + Y * Other.W + Z * Other.X,
		W * Other.Z + X * Other.Y - Y * Other.X + Z * Other.W,
		W * Other.W - X * Other.X - Y * Other.Y - Z * Other.Z
	);
}
