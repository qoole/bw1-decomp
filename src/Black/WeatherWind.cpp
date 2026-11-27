#include "GameTimeConstants.h"
#include "Climate.h"

#include <math.h>   /* For cos, exp, sin */
#include <string.h> /* For memset */

WindInfo::WindInfo()
{
	memset(this, 0, sizeof(*this));
}

void WindInfo::Init() {}

void WindInfo::Process(float min_wind, float max_wind, float strength)
{
	float low = cos(Angle) * min_wind;
	float high = cos(Angle) * max_wind;
	float gust = (strength - WIND_GUST_CENTRE) * WIND_GUST_SHARPNESS;
	float calm = (long)exp(-(gust * gust));
	X = high - (high - low) * calm + low;
	low = sin(Angle) * min_wind;
	high = sin(Angle) * max_wind;
	Z = high - (high - low) * calm + low;
}
