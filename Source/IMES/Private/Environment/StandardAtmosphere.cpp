#include "StandardAtmosphere.h"

namespace
{
	struct FAtmosphereLayer
	{
		double BaseAltitude;    // m (geopotential)
		double BaseTemperature; // K
		double BasePressure;    // Pa
		double LapseRate;       // K/m
	};

	constexpr FAtmosphereLayer Layers[] =
	{
		{0.0, 288.15, 101'325.0, -0.0065},     // Troposphere
		{11'000.0, 216.65, 22'632.06, 0.0},    // Tropopause
		{20'000.0, 216.65, 5'474.889, 0.001},  // Lower stratosphere
		{32'000.0, 228.65, 868.0187, 0.0028},  // Upper stratosphere
		{47'000.0, 270.65, 110.9063, 0.0},     // Stratopause
		{51'000.0, 270.65, 66.93887, -0.0028}, // Lower mesosphere
		{71'000.0, 214.65, 3.95642, -0.002},   // Upper mesosphere
	};

	constexpr double MaxAltitude       = 84'852.0;
	constexpr double Gravity           = 9.80665;
	constexpr double GasConstantDryAir = 287.05287;
}

double FStandardAtmosphere::GetAirDensity(double AltitudeMeters)
{
	AltitudeMeters = FMath::Clamp(AltitudeMeters, 0.0, MaxAltitude);

	int32 Index = UE_ARRAY_COUNT(Layers) - 1;
	while (Index > 0 && AltitudeMeters < Layers[Index].BaseAltitude)
	{
		--Index;
	}

	const auto& [BaseAltitude, BaseTemperature, BasePressure, LapseRate] = Layers[Index];

	const double Height      = AltitudeMeters - BaseAltitude;
	const double Temperature = BaseTemperature + LapseRate * Height;

	const double PressureRatio =
		LapseRate == 0.0
			? FMath::Exp(-Gravity * Height / (GasConstantDryAir * Temperature))
			: FMath::Pow(Temperature / BaseTemperature, -Gravity / (GasConstantDryAir * LapseRate));

	return BasePressure * PressureRatio / (GasConstantDryAir * Temperature);
}
