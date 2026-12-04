#include "Weather.h"
#include "Climate.h"
#include "ClimateInfo.h"
#include "Game.h"
#include "WeatherInfo.h"

#define NO_OFFSET (*(const MapCoords*)NULL)

GWeatherInfo GWeatherInfo::Infos[WEATHER_INFO_LAST];
GClimateInfo GClimateInfo::Infos[CLIMATE_INFO_LAST];

GBaseInfo* GWeatherInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = WEATHER_INFO_LAST;
	return Infos;
}

GWeather::GWeather(StormInfo& info) : LH3DStorm(info)
{
	ControlledByScript = false;
}

GWeather* GWeather::CreateWeather(LHPoint pos, float inner_radius, float outer_radius, float time,
                                  const GWeatherInfo* info)
{
	StormInfo storm_info(pos, inner_radius, outer_radius);
	storm_info.Weather.Cloud = info->Cloud;
	storm_info.Weather.Temperature = info->Temperature;
	storm_info.Weather.Rain = info->Rain;
	storm_info.Weather.Snow = info->Snow;
	storm_info.Weather.WindX = info->WindX;
	storm_info.Weather.WindZ = info->WindZ;
	storm_info.Height = WEATHER_STORM_HEIGHT;
	storm_info.Time = time;
	return CreateWeather(storm_info);
}

GWeather* GWeather::CreateWeather(StormInfo& info)
{
	GWeather* weather = NEW(63) GWeather(info);
	if (weather == NULL)
	{
		return NULL;
	}
	return weather;
}

GBaseInfo* GClimateInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = CLIMATE_INFO_LAST;
	return Infos;
}

GClimate::~GClimate() {}

void GClimate::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.climates.Remove(this);
	Storms.DeleteAll();
	GameThing::ToBeDeleted(delete_now);
}

WeatherInfo GClimate::GetWeather(const LHPoint& point, bool recalc)
{
	return ComputeWeather(point, recalc);
}

bool GClimate::IsRaining(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return false;
	}
	return GetWeather(point, false).Rain > 0;
}

bool GClimate::IsSnowing(const LHPoint& pos)
{
	if (GGame::g_game->climate == NULL)
	{
		return false;
	}
	return GetWeather(pos, false).Snow > 0;
}

float GClimate::GetRain(const LHPoint& pos)
{
	if (GGame::g_game->climate == NULL)
	{
		return 0.0f;
	}
	return GetWeather(pos, false).Rain;
}

float GClimate::GetSnow(const LHPoint& pos)
{
	if (GGame::g_game->climate == NULL)
	{
		return 0.0f;
	}
	return GetWeather(pos, false).SnowDepth;
}

float GClimate::GetMaxRainingOrSnowing(const LHPoint& point)
{
	WeatherInfo weather = GetWeather(point, false);
	return max(weather.SnowDepth, weather.Rain);
}

void GClimate::MoveStormByWind(LH3DStorm* storm, float time)
{
	WeatherInfo weather = ComputeWeather(storm->Info.Pos, false);
	storm->Info.Pos.x += weather.WindX * time;
	storm->Info.Pos.z += weather.WindZ * time;
}

float GClimate::GetTemp(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).Temperature;
}

float GClimate::GetWindX(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).WindX;
}

float GClimate::GetWindZ(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).WindZ;
}

LHPoint GClimate::GetWindAtPoint(const LHPoint* point, bool recalc)
{
	WeatherInfo weather = GetWeather(*point, recalc);
	return LHPoint(weather.WindX * WEATHER_WIND_DRIFT_SCALE, 0.0f, weather.WindZ * WEATHER_WIND_DRIFT_SCALE);
}

void GClimate::AttachRainInfo(RainInfo& info, long id)
{
	if (id == 0)
	{
		if (GGame::g_game->climate == NULL)
		{
			GGame::g_game->climate = Create(NO_OFFSET, NULL, 0.0f, 0.0f, 0.0f, 0);
		}
		GGame::g_game->climate->Rain = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Rain = info;
		}
	}
}

void GClimate::AttachTempInfo(TempInfo& info, long id)
{
	if (id == 0)
	{
		GGame::g_game->climate->Temp = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Temp = info;
		}
	}
}

void GClimate::AttachWindInfo(WindInfo& info, long id)
{
	if (id == 0)
	{
		GGame::g_game->climate->Wind = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Wind = info;
		}
	}
}
