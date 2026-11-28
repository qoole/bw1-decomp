#ifndef BW1_DECOMP_WEATHER_INCLUDED_H
#define BW1_DECOMP_WEATHER_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/LH3DStorm.h> /* For struct LH3DStorm */

// Forward Declares

struct LHPoint;
struct WeatherInfo;

class GWeather : public LH3DStorm
{
public:
	// BW1W120 00c24758
	static bool StormCreationActive;
	// BW1W120 00c24759
	static bool ClimateActive;

	// Override methods

	// BW1W120 00770e80 BW1M119 015aa3f0
	virtual ~GWeather();
};

#endif /* BW1_DECOMP_WEATHER_INCLUDED_H */
