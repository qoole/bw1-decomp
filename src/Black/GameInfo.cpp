#include "GameInfo.h"

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DSky.h>

#include "Game.h"
#include "LandAlignement.h"

const float DefaultGameTurnsPerYear = 36000.0f;
const float DefaultTimeScale = 1500.0f;

#include "GameTimeConstants.h"

const float GGameInfo::DefaultVisualTimeCycle[3] = {1700.0f, 0.083f, 0.07f};

static uint16_t DaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 30, 30, 31};
static uint16_t SeasonStartDay[4] = {79, 171, 263, 354};

GGameInfo GameInfo;

// BW1W120 005575a0 BW1M119 010695d0
float GGameInfo::GetVisualTime()
{
	return GLandAlignement::VisualTime;
}

// BW1W120 005575b0 BW1M119 013018c0
void GGameInfo::SetVisualTime(float time, float duration)
{
	GLandAlignement::SetTime(time, duration);
}

// BW1W120 005575d0 BW1M119 01301870
void GGameInfo::ForceVisualTime(float time)
{
	GLandAlignement::ForceTime(time);
}

// BW1W120 005575e0 BW1M119 010711e0
bool32_t GGameInfo::IsVisualNight()
{
	return LH3DSky::Time2SkyType(GameInfo.GetVisualTime()) > 1.2;
}

// BW1W120 00557610 BW1M119 013017e0
void GGameInfo::SetVisualTimeScale(float scale)
{
	VisualTimeScale = scale;
}

// BW1W120 00557620 BW1M119 013016a0
void GGameInfo::SetVisualTimeCycle(float duration, float percentage_night, float percentage_dusk)
{
	VisualTimeCycleDuration = duration;
	VisualTimeCyclePercentageNight = percentage_night;
	VisualTimeCyclePercentageDusk = percentage_dusk;

	int32_t nightTurns = (int32_t)(duration * (5.0f / 12.0f));
	int32_t dayTurns = (int32_t)(duration * (5.0f / 12.0f));
	GLandAlignement::DaySpeed = dayTurns ? 10.0f / dayTurns : 0.0f;
	GLandAlignement::NightSpeed = nightTurns ? 10.0f / nightTurns : 0.0f;

	float night = percentage_night * 12.0f;
	float day = night + percentage_dusk * 12.0f;
	float dusk = (day - night) * 0.25f;
	if (dusk > night)
	{
		dusk = night;
	}
	LH3DSky::SetDayNightTimes(night - dusk, night + dusk, day - dusk, day + dusk);
}

// BW1W120 005576f0 BW1M119 01301600
void GGameInfo::Reset()
{
	ForceVisualTime(LH3DSky::OldSkoolTime2Time(12.0f));
	SetVisualTimeScale(1.0f);
	SetVisualTimeCycle(DefaultVisualTimeCycle[0], DefaultVisualTimeCycle[1], DefaultVisualTimeCycle[2]);
}

// BW1W120 00557730 BW1M119 01301460
GGameInfo::GGameInfo()
{
	GameTurnsPerYear = (uint32_t)DefaultGameTurnsPerYear;
	TimeScale = (uint32_t)DefaultTimeScale;
	for (int i = 1; i < 12; i++)
	{
		DaysInMonth[i] += DaysInMonth[i - 1];
	}
	SetStartDate(1998, 5, 5);
	SetStartTime(18, 5, 30);
	MillisecondsPerGameTurn = 100;
}

// BW1W120 005577d0 BW1M119 013012c0
void GGameInfo::SetStartDate(int year, int month, int day)
{
	StartYear = year;
	StartMonth = month;
	StartDay = day;
	SetStartGameTurn();
}

// BW1W120 005577f0 BW1M119 01301120
void GGameInfo::SetStartTime(int hour, int minute, int second)
{
	StartHour = hour;
	StartMinute = minute;
	StartSecond = second;
	SetStartGameTurn();
}

// BW1W120 00557810
void GGameInfo::SetStartGameTurn()
{
	GameTurnsPerDay = GameTurnsPerYear / NumDaysInYear;
	SecondsPerGameTurn = SecondsInDay / GameTurnsPerDay;
	StartGameTurn = StartYear * SecondsPerYear / SecondsPerGameTurn;
	if (StartMonth > 1)
	{
		StartGameTurn += DaysInMonth[StartMonth - 2] * SecondsInDay / SecondsPerGameTurn;
	}
	StartGameTurn += StartDay * SecondsInDay / SecondsPerGameTurn;
	StartGameTurn += StartHour * (SecondsInDay * (1.0f / 24.0f)) / SecondsPerGameTurn;
	StartGameTurn += StartMinute * (SecondsInDay * (1.0f / 1440.0f)) / SecondsPerGameTurn;
	StartGameTurn += StartSecond * (SecondsInDay * (1.0f / 86400.0f)) / SecondsPerGameTurn;
}

// BW1W120 00557910
float GGameInfo::GetSecondsFromStart()
{
	return (GGame::g_game->data.GameTurn + StartGameTurn) * SecondsPerGameTurn;
}

// BW1W120 00557940 BW1M119 0107afc0
float GGameInfo::GetDaysFromStart()
{
	return GetSecondsFromStart() / SecondsInDay;
}

// BW1W120 00557950 BW1M119 0108e6d0
float GGameInfo::GetYear()
{
	return GetDaysFromStart() / NumDaysInYear;
}

// BW1W120 00557960 BW1M119 0107b040
float GGameInfo::GetMonth()
{
	float dayOfYear = fmod(GetDaysFromStart(), NumDaysInYear);
	int   month;
	for (month = 0; month < 12; month++)
	{
		if (DaysInMonth[month] > dayOfYear)
		{
			break;
		}
	}
	if (month < 12)
	{
		return month + 1;
	}
	return 12.0f;
}

// BW1W120 005579c0 BW1M119 0107eca0
float GGameInfo::GetDay()
{
	float    dayOfYear = fmod(GetDaysFromStart(), NumDaysInYear);
	uint32_t month;
	for (month = 0; month < 12; month++)
	{
		if (dayOfYear < DaysInMonth[month])
		{
			break;
		}
	}
	if (month != 0)
	{
		dayOfYear -= DaysInMonth[month - 1];
	}
	return dayOfYear;
}

// BW1W120 00557a20
float GGameInfo::GetSecond()
{
	double second = fmod(GetSecondsFromStart(), 60.0);
	return second;
}

// BW1W120 00557a40
float GGameInfo::GetMinute()
{
	return fmod(GetSecondsFromStart(), 3600.0) * (1.0 / 60.0);
}

// BW1W120 00557a60
float GGameInfo::GetHour()
{
	return fmod(GetSecondsFromStart(), 86400.0) * (1.0 / 3600.0);
}

// BW1W120 00557a80 BW1M119 0109bc90
uint32_t GGameInfo::GetSeason()
{
	float dayOfYear = fmod(GetDaysFromStart(), NumDaysInYear);
	int   season;
	for (season = 0; season <= 3; season++)
	{
		if (SeasonStartDay[season] > dayOfYear)
		{
			break;
		}
	}
	if (season != 0)
	{
		season--;
	}
	else
	{
		season = 3;
	}
	return season;
}

// BW1W120 00557ae0 BW1M119 01069510
float GGameInfo::GetIndexBeforeDusk(float duration, float offset)
{
	float time = 24.0f - GetVisualTime();
	float start = LH3DSky::DAY_FULL_TIME + offset;
	if (time < start)
	{
		return 1.0f;
	}
	if (LH3DSky::DAY_FULL_TIME + duration + offset > time)
	{
		return 1.0f - (time - start) / duration;
	}
	return 0.0f;
}

// BW1W120 00557b60 BW1M119 0108e730
void GGameInfo::Process()
{
	field_0x8 &= ~1;
	if (CurrentYear != (uint32_t)GetYear())
	{
		if (CurrentYear < (uint32_t)GetYear())
		{
			field_0x8 |= 1;
		}
		CurrentYear = (uint32_t)GetYear();
	}
}

// BW1W120 00557ba0 BW1M119 01090ca0
void GGameInfo::Debug() {}

// BW1W120 00557bb0 BW1M119 01300b40
void GGameInfo::SetVisualTimeCycleFromMapEditor(float duration, float percentage_night, float percentage_dusk)
{
	if (percentage_night >= 1.0f)
	{
		percentage_night = 1.0f;
	}
	float remaining = 1.0f - percentage_night;
	if (percentage_dusk >= remaining)
	{
		percentage_dusk = remaining;
	}
	SetVisualTimeCycle(duration, percentage_night, percentage_dusk);
}
