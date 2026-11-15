#include "StandardAtmosphere.h"

double FStandardAtmosphere::GetAirDensity(double AltitudeMeters)
{
	constexpr double StandardPressure = 101'325;
	constexpr double StandardTemperature = 288.15;
	constexpr double GasConstantDryAir = 287.058;

	AltitudeMeters = FMath::Clamp(AltitudeMeters, 0.0, 11'000.0);
	const double Temperature = StandardTemperature - 0.0065 * AltitudeMeters;
	const double Pressure = StandardPressure * FMath::Pow(Temperature / StandardTemperature, 5.25588);

	return Pressure / (GasConstantDryAir * Temperature);
}
