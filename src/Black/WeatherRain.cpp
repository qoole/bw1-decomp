#include "Climate.h"
#include "ClimateRainInfo.h"
#include "GameInfo.h"
#include "GameTimeConstants.h"
#include "Rand.h"

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For LH3DSky */

inline GBaseInfo* GClimateRainInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 1;
	return &Info;
}

GClimateRainInfo GClimateRainInfo::Info;

RainInfo::RainInfo()
{
	memset(this, 0, sizeof(*this));
}

void RainInfo::Init(float time_raining, float rain)
{
	TurnsRaining = (long)(time_raining * 100.0f);
	Rain = time_raining;
}

void RainInfo::Reset()
{
	TurnsSinceRain = 0;
	Rain = 0.0f;
}

void RainInfo::Process(float time_raining, float rain)
{
	if ((Raining & 1) == 1)
	{
		TurnsRaining++;
		return;
	}

	TurnsSinceRain++;
	TurnsRaining--;
	if (TurnsRaining < 0)
	{
		TurnsRaining = 0;
	}

	float monthRain = GClimateRainInfo::Info.MonthRain[(long)GGameInfo::Info.GetMonth() - 1];
	float hourRain =
		GClimateRainInfo::Info.HourRain[(long)LH3DSky::OldSkoolTime2Time((float)(long)GGameInfo::Info.GetVisualTime())];
	Rain = (GAME_FLOAT_RAND(61, time_raining * 0.02)) + (GAME_FLOAT_RAND(61, rain * 0.02)) +
	       (GClimateRainInfo::Info.field_0xa0 + 1.0f) * Rain + hourRain + monthRain;
	if (Rain > 1.0)
	{
		Rain = 1.0f;
	}
}
