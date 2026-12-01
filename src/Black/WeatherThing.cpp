#include "WeatherThing.h"
#include "Climate.h"
#include "Game.h"
#include "GameOSFile.h"
#include "LHInetWeather.h"
#include "Rand.h"
#include "Weather.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

#include <limits.h> /* For SCHAR_MAX */

WeatherThing::WeatherThing(const MapCoords& coords, float inner_radius, float outer_radius, float height,
                           const GWeatherInfo* info)
{
	LHPoint point;
	point.y = LH3DIsland::GetAltitude(coords) + coords.Altitude();
	point.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	point.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	GGame::g_game->GameLists.WeatherThings.AddToFirst(this);
	Storm = GWeather::CreateWeather(point, inner_radius, outer_radius, height, info);
	if (Storm != NULL)
	{
		Info = Storm->Info;
	}
}

void WeatherThing::KillStorm()
{
	if (Storm != NULL)
	{
		LH3DStorm::KillStorm(Storm);
		Storm = NULL;
	}
}

void WeatherThing::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.WeatherThings.Remove(this);
	KillStorm();
	GameThingWithPos::ToBeDeleted(delete_now);
}

void WeatherThing::ProcessWeatherThings()
{
	bool32_t active = false;
	FOREACH_LH_LIST_HEAD_SAFE(WeatherThing, thing, GGame::g_game->GameLists.WeatherThings)
	{
		if (thing->IsAvailable())
		{
			active |= thing->Process();
		}
	}
	if (active != LHInetWeather::Weather.IsPaused())
	{
		LHInetWeather::Weather.SetCommand(active ? LH_INETWEATHER_COMMAND_PAUSE : LH_INETWEATHER_COMMAND_RESUME);
	}
}

WeatherThing* WeatherThing::Create(const MapCoords& coords, const GWeatherInfo* info, float inner_radius,
                                   float outer_radius, float height)
{
	return NEW(71) WeatherThing(coords, inner_radius, outer_radius, height, info);
}

bool32_t WeatherThing::Process()
{
	if (Storm != NULL)
	{
		if (LH3DStorm::ValidateStormPointer(Storm) == NULL)
		{
			Storm = NULL;
		}
		else
		{
			if (AffectedByWind)
			{
				GClimate::MoveStormByWind(Storm, 0.01f);
			}
			LHPoint& point = Storm->Info.Pos;
			Pos.SetWholeX((long)(point.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
			Pos.SetWholeZ((long)(point.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
			Pos.SetAltitude(0.0f);
			Storm->ControlledByScript = IsControlledByScript();
			Info = Storm->Info;
			return true;
		}
	}
	if (!IsInScript())
	{
		ToBeDeleted(false);
	}
	return false;
}

void WeatherThing::SetPos(const MapCoords& coords)
{
	GWeather* storm = Storm;
	if (storm != NULL)
	{
		storm->Info.Pos.y = LH3DIsland::GetAltitude(coords) + coords.Altitude();
		storm->Info.Pos.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		storm->Info.Pos.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	}
	Pos = coords;
}

void WeatherThing::SetSize(float inner_radius, float outer_radius)
{
	Info.InnerRadius = inner_radius;
	Info.OuterRadius = outer_radius;
	UpdateStats();
}

SCRIPT_OBJECT_TYPE WeatherThing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_WEATHER_THING;
}

void WeatherThing::UpdateStats()
{
	if (Storm != NULL)
	{
		Storm->Info = Info;
	}
	else
	{
		Storm = GWeather::CreateWeather(Info);
	}
	Storm->ForkTimer = GAME_FLOAT_RAND(153, Storm->Info.ForkLightningMax - Storm->Info.ForkLightningMin) +
	                   Storm->Info.ForkLightningMin;
	Storm->SheetTimer = GAME_FLOAT_RAND(154, Storm->Info.SheetLightningMax - Storm->Info.SheetLightningMin) +
	                    Storm->Info.SheetLightningMin;
}

void WeatherThing::SetProperties(float temperature, float rainfall, float snowfall, float overcast, float fall_speed)
{
	Info.Weather.Temperature = (int8_t)temperature;
	Info.Weather.Rain = (int8_t)(rainfall * WEATHER_PERCENT_SCALE);
	Info.Weather.Snow = (int8_t)(snowfall * WEATHER_PERCENT_SCALE);
	Info.Weather.Cloud = (int8_t)(overcast * WEATHER_PERCENT_SCALE);
	Info.FallSpeed = fall_speed;
	UpdateStats();
}

void WeatherThing::SetTimes(float time, float fade)
{
	Info.Time = time;
	Info.Fade = fade;
	UpdateStats();
}

void WeatherThing::SetMovement(const LHPoint& velocity)
{
	long x = (long)(velocity.x * WEATHER_WIND_SCALE);
	long z = (long)(velocity.z * WEATHER_WIND_SCALE);
	if (x < -SCHAR_MAX)
	{
		x = -SCHAR_MAX;
	}
	else if (x > SCHAR_MAX)
	{
		x = SCHAR_MAX;
	}
	if (z < -SCHAR_MAX)
	{
		z = -SCHAR_MAX;
	}
	else if (z > SCHAR_MAX)
	{
		z = SCHAR_MAX;
	}
	Info.Weather.WindX = x;
	Info.Weather.WindZ = z;
	UpdateStats();
}

void WeatherThing::SetClouds(float shade, int clouds, float height)
{
	Info.Shade = shade;
	Info.Clouds = clouds;
	Info.Height = height;
	UpdateStats();
}

void WeatherThing::SetLightning(float sheet_min, float sheet_max, float fork_min, float fork_max)
{
	Info.SheetLightningMin = sheet_min;
	Info.SheetLightningMax = sheet_max;
	Info.ForkLightningMin = fork_min;
	Info.ForkLightningMax = fork_max;
	UpdateStats();
}

void WeatherThing::SetMoveTo(const LHPoint& point)
{
	if (Storm != NULL)
	{
		Storm->Destination = point;
	}
}

void WeatherThing::SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed)
{
	if (Storm != NULL)
	{
		Storm->Speed = speed_in_metres;
	}
}

float WeatherThing::GetSpeed()
{
	if (Storm != NULL)
	{
		return Storm->Speed;
	}
	return 0.0f;
}

bool32_t WeatherThing::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Info);
		bool32_t hasStorm = false;
		if (Storm != NULL)
		{
			hasStorm = true;
		}
		file.WriteSafe(hasStorm);
		if (Storm != NULL)
		{
			file.WriteSafe(Storm->Info.Pos);
			file.WriteIt(Storm->Info);
			file.WriteIt(Storm->Lifetime);
			file.WriteIt(Storm->Speed);
			file.WriteSafe(Storm->Destination);
		}
		file.WriteSafe(AffectedByWind);
		return true;
	}
	return false;
}

bool32_t WeatherThing::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(Info);
		bool32_t hasStorm = false;
		file.ReadSafe(hasStorm);
		if (hasStorm)
		{
			GWeather* storm = NEW(280) GWeather;
			file.ReadSafe(storm->Info.Pos);
			file.ReadIt(storm->Info);
			file.ReadIt(storm->Lifetime);
			file.ReadIt(storm->Speed);
			file.ReadSafe(storm->Destination);
			Storm = storm;
		}
		file.ReadSafe(AffectedByWind);
		return true;
	}
	return false;
}
