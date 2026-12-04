#include "Rand.h"

#include <Lionhead/LHLib/ver5.0/LHRand.h> /* For LHRand */

#include "Data.h" /* For GDATA_FLOAT_RAND_RANGE */
#include "Game.h" /* For GGame::g_game */

uint32_t GRand::GameRand(uint32_t max, const char* src_file, uint32_t src_line)
{
	return GGame::g_game->data.Rand(max, src_file, src_line);
}

float GRand::GameFloatRand(float scale, const char* src_file, uint32_t src_line)
{
	if (scale == 0.0f)
	{
		return 0.0f;
	}
	return GGame::g_game->data.FloatRand(scale, src_file, src_line);
}

uint32_t GRand::LocalRand(long max)
{
	if (max == 0)
	{
		return 0;
	}
	return LHRand(max, GGame::g_game->data.InitialRandSeed);
}

float GRand::LocalFloatRand(float scale)
{
	if (scale == 0.0f)
	{
		return 0.0f;
	}
	return LHRand(GDATA_FLOAT_RAND_RANGE, GGame::g_game->data.InitialRandSeed) * scale *
	       (1.0f / GDATA_FLOAT_RAND_RANGE);
}
