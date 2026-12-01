#include "MPFEStartGameData.h"

#include <io.h>     /* For _filelength, _fileno */
#include <stdio.h>  /* For fopen, fread, fclose, swprintf, swscanf */
#include <string.h> /* For memcpy, wcscat */

#include <Lionhead/LH3DLib/development/LH3DText.h>    /* For CHAR2WCHAR */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>          /* For LHSPrintfW */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h> /* For LHNetGetCurrentProfileDouble */

#include "FrontEnd.h"                      /* For WCHAR2CHAR */
#include "MPFEAskForTeamDetailsMessage.h"  /* For MPFEAskForTeamDetailsMessage */
#include "MPFEChangedTeamRequestMessage.h" /* For MPFEChangedTeamRequestMessage */
#include "MPFEChannelDetails.h"            /* For struct MPFEChannelDetails */
#include "MPFEData.h"                      /* For MPFEData::Data */
#include "MPFENumberCodec.h"               /* For MPFENumberCodec */
#include "MPFEPlayerDetails.h"             /* For struct MPFEPlayerDetails */
#include "MPFEResetClan.h"                 /* For MPFEResetClan */
#include "MPFEUserTeamList.h"              /* For MPFEUserTeamList */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>        /* For LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For LHOrderedLinkedListIterator */

#define MPFE_MESSAGE_LENGTH               10
#define MPFE_USER_TEAM_LIST_COUNT_LENGTH  9
#define MPFE_USER_TEAM_LIST_HEADER_LENGTH 10
#define MPFE_USER_TEAM_LIST_PLAYER_LENGTH 24

union MPFEUserTeamListDetails {
	unsigned long Number;
	struct
	{
		unsigned long Team : 5;
		unsigned long TeamNumber : 5;
		unsigned long PlayerNumber : 5;
		unsigned long HasCreature : 17;
	} Fields;
};

// BW1W120 00632b40 BW1M119 inlined
static float GetSavedAlignment();

// BW1W120 00632860 BW1M119 013b2ef0
MPFEStartGameData::MPFEStartGameData()
{
	MemoryData = NULL;
	CreatureData = NULL;
	ClanBitmapData = NULL;
	MemoryLength = 0;
	CreatureLength = 0;
	ClanBitmapLength = 0;
	Alignment = 0.0f;
	LocalCreature = false;
}

// BW1W120 00632880 BW1M119 013b2e00
MPFEStartGameData::~MPFEStartGameData()
{
	Clear();
}

// BW1W120 00632890 BW1M119 inlined
void MPFEStartGameData::Clear()
{
	if (CreatureData != NULL)
	{
		delete CreatureData;
		CreatureData = NULL;
	}
	if (MemoryData != NULL)
	{
		delete MemoryData;
		MemoryData = NULL;
	}
	if (ClanBitmapData != NULL)
	{
		delete ClanBitmapData;
		ClanBitmapData = NULL;
	}
	MemoryLength = 0;
	CreatureLength = 0;
	ClanBitmapLength = 0;
	Alignment = 0.0f;
}

// BW1W120 006328e0 BW1M119 013b2c80
void MPFEStartGameData::DecodeData(char* data)
{
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(uint32_t*)data;
	data += sizeof(uint32_t);
	MemoryLength = *(uint32_t*)data;
	data += sizeof(uint32_t);
	ClanBitmapLength = *(uint32_t*)data;
	data += sizeof(uint32_t);
	ClanBitmapData = new char[ClanBitmapLength];
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	MemoryData = new char[MemoryLength];
	memcpy(CreatureData, data, CreatureLength);
	data += CreatureLength;
	memcpy(MemoryData, data, MemoryLength);
	data += MemoryLength;
	memcpy(ClanBitmapData, data, ClanBitmapLength);
}

// BW1W120 006329a0 BW1M119 013b2af0
void MPFEStartGameData::DecodeDataWithoutCreature(char* data)
{
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(uint32_t*)data;
	data += sizeof(uint32_t);
	MemoryLength = *(uint32_t*)data;
	data += sizeof(uint32_t);
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	MemoryData = new char[MemoryLength];
	memcpy(CreatureData, data, CreatureLength);
	memcpy(MemoryData, data + CreatureLength, MemoryLength);
}

// BW1W120 00632a30 BW1M119 013b2870
char* MPFEStartGameData::EncodeDataCreatureFile(char* path, char* user_data, unsigned long user_data_size, char* bitmap,
                                                unsigned long bitmap_size, unsigned long* size)
{
	char*         creature = NULL;
	unsigned long creature_size = 0;
	FILE*         file = fopen(path, "rb");
	if (file != NULL)
	{
		creature_size = _filelength((_fileno)(file));
		creature = new char[creature_size];
		fread(creature, creature_size, 1, file);
		fclose(file);
	}
	unsigned long total = creature_size + user_data_size + bitmap_size + sizeof(float) + 3 * sizeof(unsigned long);
	char*         result = new char[total];
	float         alignment = GetSavedAlignment();
	char*         cursor = result;
	*(unsigned long*)cursor = *(unsigned long*)&alignment;
	cursor += sizeof(float);
	*(unsigned long*)cursor = creature_size;
	cursor += sizeof(unsigned long);
	*(unsigned long*)cursor = user_data_size;
	cursor += sizeof(unsigned long);
	*(unsigned long*)cursor = bitmap_size;
	cursor += sizeof(unsigned long);
	if (creature != NULL)
	{
		memcpy(cursor, creature, creature_size);
		cursor += creature_size;
	}
	memcpy(cursor, user_data, user_data_size);
	cursor += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(cursor, bitmap, bitmap_size);
	}
	*size = total;
	return result;
}

static float GetSavedAlignment()
{
	double value = 0.0;
	LHNetGetCurrentProfileDouble("LoveBuckets", &value);
	if (value > 1.0)
	{
		value = 1.0;
	}
	else if (value < -1.0)
	{
		value = -1.0;
	}
	return (float)value;
}

// BW1W120 00632ba0 BW1M119 013b26c0
char* MPFEStartGameData::EncodeDataCreatureMemory(float alignment, char* creature, unsigned long creature_size,
                                                  char* user_data, unsigned long user_data_size, char* bitmap,
                                                  unsigned long bitmap_size, unsigned long* size)
{
	unsigned long total = creature_size + user_data_size + bitmap_size + sizeof(float) + 3 * sizeof(unsigned long);
	char*         result = new char[total];
	char*         cursor = result;
	*(float*)cursor = alignment;
	cursor += sizeof(float);
	*(unsigned long*)cursor = creature_size;
	cursor += sizeof(unsigned long);
	*(unsigned long*)cursor = user_data_size;
	cursor += sizeof(unsigned long);
	*(unsigned long*)cursor = bitmap_size;
	cursor += sizeof(unsigned long);
	memcpy(cursor, creature, creature_size);
	cursor += creature_size;
	memcpy(cursor, user_data, user_data_size);
	cursor += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(cursor, bitmap, bitmap_size);
	}
	*size = total;
	return result;
}

// BW1W120 00632c40 BW1M119 013b2560
char* MPFEStartGameData::EncodeDataCreatureMemoryForUploading(char* creature, unsigned long creature_size,
                                                              char* user_data, unsigned long user_data_size,
                                                              float alignment, unsigned long* size)
{
	unsigned long total = creature_size + user_data_size + sizeof(float) + 2 * sizeof(unsigned long);
	char*         result = new char[total];
	char*         cursor = result;
	*(float*)cursor = alignment;
	cursor += sizeof(float);
	*(unsigned long*)cursor = creature_size;
	cursor += sizeof(unsigned long);
	*(unsigned long*)cursor = user_data_size;
	cursor += sizeof(unsigned long);
	memcpy(cursor, creature, creature_size);
	cursor += creature_size;
	memcpy(cursor, user_data, user_data_size);
	*size = total;
	return result;
}

// BW1W120 00632cd0 BW1M119 013b3810
MPFEChangedTeamRequestMessage::MPFEChangedTeamRequestMessage(TeamEnums team)
{
	Message = new wchar_t[MPFE_MESSAGE_LENGTH];
	swprintf(Message, L"%c%u", GetMessageCode(SPECIAL_MESSAGE_TYPE_CHANGED_TEAM_REQUEST), team);
}

// BW1W120 00632d50 BW1M119 013b36c0
void MPFEChangedTeamRequestMessage::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	unsigned long team;
	if (MPFEData::Data.GetLocalPlayer()->IsHost && !MPFEData::Data.StartGameRequested)
	{
		swscanf(message, L"%u", &team);
		if (MPFEData::Data.Teams[team].count <= MPFE_MAX_PLAYERS_PER_TEAM)
		{
			if (from->IsTeamLeader && from->Team != TEAM_UNASSIGNED)
			{
				MPFEResetClan resetClan(from->Team);
				resetClan.Send(NULL);
			}
			from->AssignToTeam((TeamEnums)team);
			MPFEData::Data.TeamsChanged = true;
			MPFEData::Data.D2A_RefreshTeams();
		}
	}
}

// BW1W120 00633260 BW1M119 013b3010
MPFEAskForTeamDetailsMessage::MPFEAskForTeamDetailsMessage()
{
	Message = new wchar_t[MPFE_MESSAGE_LENGTH];
	swprintf(Message, L"%c", GetMessageCode(SPECIAL_MESSAGE_TYPE_ASK_FOR_TEAM_DETAILS));
}

// BW1W120 006332d0 BW1M119 013b2f50
void MPFEAskForTeamDetailsMessage::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	if (MPFEData::Data.IsHost)
	{
		MPFEUserTeamList teamList;
		teamList.Send(from);
	}
}

// BW1W120 00632e10 BW1M119 013b33d0
MPFEUserTeamList::MPFEUserTeamList()
{
	MPFEData::Data.TeamListSequence++;
	Message = new wchar_t[MPFEData::Data.CurrentChannel->NumPlayers * MPFE_USER_TEAM_LIST_PLAYER_LENGTH +
	                      MPFE_USER_TEAM_LIST_HEADER_LENGTH];
	LHLinkedList<MPFEPlayerDetails*> players;
	for (int team = 0; team < MPFEData::MAX_TEAMS; team++)
	{
		for (OrderedNode<MPFEPlayerDetails>* node = MPFEData::Data.Teams[team].GetHead(); node != NULL;
		     node = node->next)
		{
			players.AddToEnd(node->GetData());
		}
	}
	MPFENumberCodec playerCount(players.count);
	swprintf(Message, L"%c%u:%s:", GetMessageCode(SPECIAL_MESSAGE_TYPE_USER_TEAM_LIST), MPFEData::Data.TeamListSequence,
	         CHAR2WCHAR(playerCount.GetString()));
	for (LHLinkedNode<MPFEPlayerDetails*>* node = players.GetStart(); node != NULL; node = node->next.Get())
	{
		MPFEPlayerDetails*      player = node->payload;
		MPFENumberCodec         databaseID(player->DatabaseID);
		MPFEUserTeamListDetails packed;
		packed.Fields.HasCreature = player->HasCreature;
		packed.Fields.PlayerNumber = player->PlayerNumber;
		packed.Fields.TeamNumber = player->TeamNumber;
		packed.Fields.Team = player->Team;
		MPFENumberCodec details(packed.Number);
		wchar_t*        detailsText = LHSPrintfW(L"%s", CHAR2WCHAR(details.GetString()));
		wchar_t*        idText = LHSPrintfW(L"%s", CHAR2WCHAR(databaseID.GetString()));
		wcscat(Message, LHSPrintfW(L"%s:%s:", idText, detailsText));
	}
	players.RemoveAll();
}

// BW1W120 00633080 BW1M119 013b30c0
void MPFEUserTeamList::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	wchar_t       text[MPFE_USER_TEAM_LIST_COUNT_LENGTH] = {0};
	unsigned long sequence;
	int           index = 0;
	int           length = 0;
	while (message[index] != L':')
	{
		text[index] = message[index];
		index++;
	}
	swscanf(message, L"%u:", &sequence);
	if (sequence > MPFEData::Data.TeamListSequence)
	{
		MPFEData::Data.TeamListSequence = sequence;
		index++;
		while (message[index] != L':')
		{
			text[length] = message[index];
			index++;
			length++;
		}
		text[length] = L'\0';
		MPFENumberCodec playerCount(WCHAR2CHAR(text));
		MPFEData::Data.HaveTeamList = true;
		if (from->IsHost)
		{
			if (playerCount.Number != 0)
			{
				index++;
				for (unsigned long i = 0; i < playerCount.Number; i++)
				{
					int idEnd = index;
					while (message[idEnd] != L':')
					{
						idEnd++;
					}
					message[idEnd] = L'\0';
					idEnd++;
					int detailsEnd = idEnd;
					while (message[detailsEnd] != L':')
					{
						detailsEnd++;
					}
					message[detailsEnd] = L'\0';
					MPFENumberCodec    databaseIDCodec(WCHAR2CHAR(&message[index]));
					MPFENumberCodec    detailsCodec(WCHAR2CHAR(&message[idEnd]));
					unsigned long      databaseID = databaseIDCodec.Number;
					unsigned long      details = detailsCodec.Number;
					MPFEPlayerDetails* player = MPFEData::Data.GetPlayerDetailsFromDatabaseID(databaseID);
					if (player != NULL)
					{
						MPFEUserTeamListDetails unpacked;
						unpacked.Number = details;
						player->FillDetails((TeamEnums)unpacked.Fields.Team, unpacked.Fields.TeamNumber,
						                    unpacked.Fields.PlayerNumber);
						player->HasCreature = unpacked.Fields.HasCreature != 0;
					}
					index = detailsEnd + 1;
				}
				MPFEData::Data.D2A_RefreshTeams();
			}
		}
	}
}
