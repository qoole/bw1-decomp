#include "CellSize.h" /* For CellSize */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "TimerConstants.h"    /* For MillisecondsPerSecond */
#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */

#include "MultiplayerDatabase.h"

#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For atof, atol */
#include <string.h> /* For memcpy, memset, strlen */

#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHDatabase.h> /* For struct DBInfo, db_get_result */
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>   /* For LHPlayer */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>  /* For LHSession */

#include "Alignment.h"         /* For GAlignment::GetValue */
#include "Game.h"              /* For GGame::g_game */
#include "GameStats.h"         /* For GameStats::GetDatabaseStatsString */
#include "Interface.h"         /* For GInterface */
#include "InterfaceStatus.h"   /* For GInterfaceStatus::GetInterface */
#include "LHNetBase.h"         /* For LHNetBase::Instance */
#include "MPFEStartGameData.h" /* For MPFEStartGameData::EncodeDataCreatureMemoryForUploading */
#include "Player.h"            /* For GPlayer::CreatureMindData */
#include "ZipData.h"           /* For ZipData */

MultiplayerDatabase::MultiplayerDatabase()
{
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	Transaction = NULL;
	Info = NEW(22) DBInfo;
}

MultiplayerDatabase::~MultiplayerDatabase()
{
	FreeTransaction();
	delete Info;
}

void MultiplayerDatabase::Stop()
{
	if (Status == MULTIPLAYER_DATABASE_RESULT_PENDING)
	{
		Info->Reset();
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		FreeTransaction();
	}
}

void MultiplayerDatabase::FreeTransaction()
{
	if (Transaction != NULL)
	{
		delete Transaction;
		Transaction = NULL;
	}
}

void MultiplayerDatabase::FreeResult(unsigned long num_columns)
{
	if (num_columns != -1)
	{
		unsigned long numRows = 0;
		char**        data;
		num_columns = 0;
		if (db_get_result(Info, &num_columns, &numRows, &data) == LH_OK && num_columns != 0)
		{
			db_free_data(data);
		}
	}
}

bool MultiplayerDatabase::DecodeCreditsString(float* credits, char** data, int count)
{
	for (int i = 0; i < count; i++)
	{
		unsigned long userId = atol(data[i * 2]);
		if (userId == 0 || LHNetBase::Instance.Session == NULL)
		{
			return false;
		}
		for (int team = 0; team < LH_MAX_TEAMS; team++)
		{
			for (int member = 0; member < LH_MAX_TEAM_MEMBERS; member++)
			{
				if (LHNetBase::Instance.Session->GamePlayerInfo[team][member].UserID == userId)
				{
					credits[team * LH_MAX_TEAM_MEMBERS + member] = atof(data[i * 2 + 1]);
				}
			}
		}
	}
	return true;
}

uint32_t MultiplayerDatabase::ReceiveReturnData()
{
	return 0;
}

uint32_t MultiplayerDatabase::Refresh()
{
	uint32_t result;
	if (Status == MULTIPLAYER_DATABASE_RESULT_IDLE)
	{
		result = MULTIPLAYER_DATABASE_RESULT_IDLE;
	}
	else
	{
		switch (db_get_status_async(Info))
		{
		case DBSTATUS_ERROR:
			Info->Reset();
			result = MULTIPLAYER_DATABASE_RESULT_ERROR;
			Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
			FreeTransaction();
			break;
		case DBSTATUS_COMPLETE:
			result = MULTIPLAYER_DATABASE_RESULT_COMPLETE;
			Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
			ReceiveReturnData();
			FreeResult(0);
			FreeTransaction();
			break;
		case DBSTATUS_PENDING:
			Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
			result = MULTIPLAYER_DATABASE_RESULT_PENDING;
			break;
		}
	}
	return result;
}

CreatureDatabase::CreatureDatabase() {}

uint32_t CreatureDatabase::Send()
{
	unsigned long clanId = GGame::g_game->MyInterface()->player->ClanID;
	bool          isLeader = GGame::g_game->GetMyLHPlayer() == GGame::g_game->GetTeamLeaderLHPlayer();
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	if (clanId != 0 && isLeader)
	{
		Stop();
		FreeTransaction();
		float         alignment = GGame::g_game->MyPlayer()->alignment->GetValue();
		unsigned long userDataLength =
			GGame::g_game->MyPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player->UserDataLen;
		char* userData = (char*)GGame::g_game->MyPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player->UserData;
		unsigned long length;
		char*         creature = MPFEStartGameData::EncodeDataCreatureMemoryForUploading(
			GPlayer::CreatureMindData, GPlayer::CreatureMindDataLength, userData, userDataLength, alignment, &length);
		ZipData zip;
		zip.SetUncompressedData(creature, length);
		char*         encoded;
		unsigned long encodedLength;
		LHWebEncode(zip.CompressedData, zip.CompressedSize, &encoded, &encodedLength);
		Transaction = NEW(184) char[encodedLength + 50];
		memset(Transaction, 0, encodedLength + 50);
		sprintf(Transaction, "!!CFILE:ENC_NO:CLAN_%d:DATA:", clanId);
		memcpy(Transaction + strlen(Transaction), encoded, encodedLength);
		LHWebEncodingFreePtr(encoded);
		delete creature;
		if (db_execute_transaction_async(Info, Transaction, LHNetBase::Instance.User, NULL) != DBSTATUS_ERROR)
		{
			Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
			return MULTIPLAYER_DATABASE_RESULT_PENDING;
		}
	}
	return MULTIPLAYER_DATABASE_RESULT_IDLE;
}

StatsDatabase::StatsDatabase() {}

uint32_t StatsDatabase::Send()
{
	Stop();
	if ((LHNetBase::Instance.Session != NULL && !LHNetBase::Instance.Session->MessageServerRunningHere()) ||
	    !GGame::g_game->GameOver)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		return MULTIPLAYER_DATABASE_RESULT_IDLE;
	}
	Transaction = GGame::g_game->MyPlayer()->GetStats()->GetDatabaseStatsString();
	if (db_execute_transaction_async(Info, Transaction, LHNetBase::Instance.User, NULL) != DBSTATUS_ERROR)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
		return MULTIPLAYER_DATABASE_RESULT_PENDING;
	}
	Info->Reset();
	return MULTIPLAYER_DATABASE_RESULT_ERROR;
}

uint32_t StatsDatabase::ReceiveReturnData()
{
	unsigned long numRows = 0;
	unsigned long numColumns = 0;
	char**        data = NULL;
	LH_RETURN     result = db_get_result(GGame::g_game->stats_database.Info, &numColumns, &numRows, &data);
	if (result == LH_OK)
	{
		float* credits = NEW(245) float[LH_MAX_TEAMS * LH_MAX_TEAM_MEMBERS];
		if (GGame::g_game->stats_database.DecodeCreditsString(credits, data, numRows) &&
		    LHNetBase::Instance.Session != NULL)
		{
			LHNetBase::Instance.Session->SendDataPacketToAllGamePlayers(
				result, credits, sizeof(float) * LH_MAX_TEAMS * LH_MAX_TEAM_MEMBERS);
		}
		delete credits;
	}
	return result;
}
