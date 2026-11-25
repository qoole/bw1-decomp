#include "Data.h"

#include <stdio.h>  /* For fprintf */
#include <string.h> /* For memcpy */

#include <Lionhead/LHLib/ver5.0/LHRand.h>       /* For LHRand */
#include <Lionhead/LHLog/ver4.0/LHDebugStack.h> /* For GetCurrentStackString */

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For struct GGame */
#include "Global.h"          /* For struct GGlobal */
#include "ObjectInfo.h"      /* For struct GObjectInfo */
#include "RankInfo.h"        /* For struct GRankInfo */
#include "SquadInfo.h"       /* For struct GSquadInfo */

GData::GData()
{
	uint32_t i;
	long     rankInfos[NUM_RANK_INFOS][3] = {
		{0, 0x10000, 0x10000},     //
		{0x200, 0x10000, 0x10000}, //
		{0x600, 0x10000, 0x10000}, //
		{0x200, 0x20000, 0x10000}, //
		{0x600, 0x20000, 0x10000}, //
	};
	uint32_t squadInfos[NUM_SQUAD_INFOS][1 + MAX_RANKS_IN_SQUAD] = {
		{3, 0, 1, 2},       //
		{5, 0, 1, 2, 3, 4}, //
	};

	for (i = 0; i < NUM_RANK_INFOS; i++)
	{
		GRankInfo::Definitions[i].Angle = rankInfos[i][0];
		GRankInfo::Definitions[i].Distance = rankInfos[i][1];
		GRankInfo::Definitions[i].Spacing = rankInfos[i][2];
	}
	for (i = 0; i < NUM_SQUAD_INFOS; i++)
	{
		GSquadInfo* info = &GSquadInfo::Definitions[i];
		info->NumRanks = squadInfos[i][0];
		memcpy(info->Ranks, &squadInfos[i][1], sizeof(info->Ranks));
	}
	InteractDesire = 0.0f;
	WorldPopulation = 0;
}

void GGame::SetupDataTables()
{
	for (int i = 0; i < OBJECT_TYPE_LAST; i++)
	{
		GObjectInfo::Definitions[i].type = (OBJECT_TYPE)i;
	}
}

uint32_t GData::Rand(uint32_t max, const char* src_file, uint32_t src_line)
{
	if (GGlobal::Global.debug.LogRand)
	{
		fprintf(GGame::g_game->RandLogFile, "Rand(). Seed %d, GameTurn %d, (%s:%d)\nStack: %s\n", RandSeed, GameTurn,
		        src_file, src_line, GetCurrentStackString());
	}
	if (max == 0)
	{
		return 0;
	}
	return LHRand(max, RandSeed);
}

float GData::FloatRand(float scale, const char* src_file, uint32_t src_line)
{
	if (GGlobal::Global.debug.LogRand)
	{
		fprintf(GGame::g_game->RandLogFile, "FloatRand(). Seed %d, GameTurn %d, (%s:%d)\nStack:%s\n", RandSeed,
		        GameTurn, src_file, src_line, GetCurrentStackString());
	}
	if (scale == 0.0f)
	{
		return 0.0f;
	}
	return LHRand(0xffff, RandSeed) * scale / 0xffff;
}

void GData::Reset()
{
	RandSeed = 0;
	InitialRandSeed = 0;
	GameTurn = 0;
	RealGameTurn = 0;
	NumCreatedObjects = 0;
	FrameCount = 0;
	InteractDesire = 0.0f;
	WorldPopulation = 0;
}
