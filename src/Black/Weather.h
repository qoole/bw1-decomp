#ifndef BW1_DECOMP_WEATHER_INCLUDED_H
#define BW1_DECOMP_WEATHER_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/LH3DStorm.h> /* For struct LH3DStorm */

#define WEATHER_STORM_HEIGHT     500.0f
#define WEATHER_WIND_DRIFT_SCALE 0.125f

// Forward Declares

class GWeatherInfo;

class GWeather : public LH3DStorm
{
public:
	// BW1W120 00c24758
	static bool StormCreationActive;
	// BW1W120 00c24759
	static bool ClimateActive;

	bool32_t ControlledByScript;
	uint32_t field_0x3c4;

	// BW1W120 00770ea0 BW1M119 015aa040
	static GWeather* CreateWeather(LHPoint pos, float inner_radius, float outer_radius, float time,
	                               const GWeatherInfo* info);
	// BW1W120 00770f10 BW1M119 015a9f90
	static GWeather* CreateWeather(StormInfo& info);

	// BW1W120 inlined BW1M119 inlined
	GWeather() {}
	// BW1W120 00770e50 BW1M119 inlined
	GWeather(StormInfo& info);
};

#endif /* BW1_DECOMP_WEATHER_INCLUDED_H */
