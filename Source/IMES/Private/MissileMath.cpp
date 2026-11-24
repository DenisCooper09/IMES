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

FMatrix3X3 FMatrix3X3::FromQuaternion(const double A, const double B, const double C, const double D)
{
	FMatrix3X3 R;

	const double Aa = A * A, Bb = B * B, Cc = C * C, Dd = D * D;

	R(0, 0) = Dd + Aa - Bb - Cc;
	R(0, 1) = 2.0 * (A * B - C * D);
	R(0, 2) = 2.0 * (A * C + B * D);

	R(1, 0) = 2.0 * (A * B + C * D);
	R(1, 1) = Dd - Aa + Bb - Cc;
	R(1, 2) = 2.0 * (B * C - A * D);

	R(2, 0) = 2.0 * (A * C - B * D);
	R(2, 1) = 2.0 * (B * C + A * D);
	R(2, 2) = Dd - Aa - Bb + Cc;

	return R;
}
