#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "SpecialVillager.h"

#include <string.h> /* For strncpy */
#include <wchar.h>  /* For wcsncpy */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DText.h>  /* For CHAR2WCHAR, struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For class LHLinkedList */
#include <Lionhead/LHMultiplayer/ver4.0/LHMail.h>   /* For class LHMail */

#include "Bubble.h"              /* For struct Bubble */
#include "Game.h"                /* For class GGame */
#include "Game3DObject.h"        /* For class Game3DObject */
#include "GameOSFile.h"          /* For class GameOSFile */
#include "GameThing.h"           /* For GAME_THING_FLAG_NAME_HIDDEN */
#include "Landscape.h"           /* For class GLandscape */
#include "Player.h"              /* For class GPlayer */
#include "Rand.h"                /* For GAME_RAND */
#include "SpecialVillagerInfo.h" /* For class GSpecialVillagerInfo */
#include "Town.h"                /* For class Town */
#include "VillagerInfo.h"        /* For class GVillagerInfo */
#include "VillagerNames.h"       /* For struct VillagerName */

SpecialVillager*      SpecialVillager::Speaker;
Bubble*               SpecialVillager::SpeechBubble;
GSpecialVillagerInfo  GSpecialVillagerInfo::Infos[SPECIAL_VILLAGER_INFO_LAST];
uint32_t              GSpecialVillagerInfo::NumInfos;
GSpecialVillagerInfo* GSpecialVillagerInfo::InfoList;
wchar_t               SpecialVillager::SpeechText[SPECIAL_VILLAGER_SPEECH_LENGTH];

bool32_t SpecialVillager::BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale,
                                         GatheringText** font)
{
	*colour = LH3DColor(0xff, 0xff, 0xff, 0xff);
	*font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	*scale = 1.0f;
	if (index == 0)
	{
		*text = SpeechText;
		return true;
	}
	return false;
}

bool32_t __stdcall SpecialVillager::BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                                       float* scale, GatheringText** font)
{
	SpecialVillager* villager = (SpecialVillager*)user;
	if (villager != NULL)
	{
		return villager->BubbleCallBack(index, colour, text, scale, font);
	}
	return false;
}

void SpecialVillager::MakeHimSpeak(wchar_t* text)
{
	if (text != NULL)
	{
		Speaker = this;
		wcsncpy(SpeechText, text, SPECIAL_VILLAGER_SPEECH_LENGTH - 1);
		if (SpeechBubble == NULL)
		{
			SpeechBubble = NEW(50) Bubble();
		}
		SpeechBubble->Font = GatheringText::gamefont[GAME_FONT_DEFAULT];
		SpeechBubble->SetDefaultSizes(250.0f, 175.0f, 19.0f);
		SpeechBubble->ScrollPos = 1000.0f;
		SpeechBubble->TextHeight = 0.0f;
		SpeechBubble->DisplayTime = 6.0f;
		SpeechBubble->DistanceAlpha = 1.0f;
		SpeechBubble->Near.FadeDistance = 1.0f;
	}
	else if (Speaker == this)
	{
		Speaker = NULL;
		if (SpeechBubble != NULL)
		{
			delete SpeechBubble;
			SpeechBubble = NULL;
		}
	}
}

void SpecialVillager::VillagerDead(DEATH_REASON reason, GPlayer* player, float damage)
{
	MakeHimSpeak(NULL);
	Villager::VillagerDead(reason, player, damage, true);
}

void SpecialVillager::ToBeDeleted(int param_1)
{
	MakeHimSpeak(NULL);
	Villager::ToBeDeleted(param_1);
}

SpecialVillager::SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                 bool32_t skeleton, GSpecialVillagerInfo* info)
	: Villager(coords, villager_info, age, skeleton)
{
	InfoIndex = info - GSpecialVillagerInfo::InfoList;
	GSpecialVillagerInfo* specialInfo = GetSpecialInfo();
	specialInfo->field_0x5c++;
	if (age != 1)
	{
		age = GetSpecialInfo()->field_0x40;
	}
	SetAge(age);
}

SpecialVillager::~SpecialVillager()
{
	if (GetSpecialInfo() != NULL)
	{
		GetSpecialInfo()->field_0x5c--;
	}
}

SpecialVillager* SpecialVillager::Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                         bool32_t skeleton, GSpecialVillagerInfo* info)
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return NULL;
	}
	if (info == NULL)
	{
		info = GSpecialVillagerInfo::GetRandomName(villager_info->sex, VILLAGER_JOB_NONE, true);
		if (info == NULL)
		{
			return NULL;
		}
	}
	SpecialVillager* villager = NEW(137) SpecialVillager(coords, villager_info, age, skeleton, info);
	if (villager != NULL)
	{
		villager->CallVirtualFunctionsForCreation(coords);
		info->field_0x5c++;
	}
	return villager;
}

bool SpecialVillager::DrawVillagerInfo()
{
	if (SpeechBubble == NULL || Speaker != this || Game3dObject == NULL)
	{
		if (!Villager::DrawVillagerInfo())
		{
			if ((GGame::g_game->field_0x59b0 > 0.01f || (status & SPECIAL_VILLAGER_STATUS_SHOW_NAME)) &&
			    !(GGame::g_game->GameFlags & GAME_FLAG_SHOW_VILLAGER_INFO) && !(status & LIVING_STATUS_SHOW_INFO) &&
			    CanShowName())
			{
				wchar_t* text = CHAR2WCHAR(GetVillagerName());
				float    alpha = GGame::g_game->field_0x59b0;
				LHPoint  point;
				GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
				if (Game3dObject != NULL)
				{
					point = Game3dObject->matrix.GetPos();
				}
				point.y += SPECIAL_VILLAGER_NAME_HEIGHT;
				LH3DColor color(0xff, 0xff, 0xff, 0xff);
				if (GetTown() != NULL && GetTown()->GetPlayer() != NULL)
				{
					color = GetTown()->GetPlayer()->GetPlayer3DColor();
				}
				VillagerName::Add(alpha, point, text, color);
				return true;
			}
		}
	}
	return false;
}

void SpecialVillager::Draw()
{
	Villager::Draw();
	if (SpeechBubble != NULL && Speaker == this && Game3dObject != NULL)
	{
		LHPoint pos = Game3dObject->matrix.GetPos();
		pos.y += SPECIAL_VILLAGER_BUBBLE_HEIGHT;
		SpeechBubble->UpdateAndDraw(BubbleCallBackStub, (unsigned long)this, pos, NULL, 0);
		if (SpeechBubble->DisplayTime <= 0.0f || (Flags & VILLAGER_FLAG_AT_HOME))
		{
			MakeHimSpeak(NULL);
		}
	}
}

bool SpecialVillager::CanShowName()
{
	if (IsInScript())
	{
		return false;
	}
	if (GameThing::Flags & GAME_THING_FLAG_NAME_HIDDEN)
	{
		return false;
	}
	return true;
}

const char* SpecialVillager::GetVillagerName()
{
	return GetSpecialInfo()->name;
}

GSpecialVillagerInfo* GSpecialVillagerInfo::GetRandomName(SEX_TYPE sex, VILLAGER_JOB job, bool32_t unused)
{
	uint32_t numInfos = GetNumInfos();
	if (numInfos != 0)
	{
		uint32_t index = GAME_RAND(249, numInfos);
		uint32_t remaining = numInfos;
		while (remaining != 0)
		{
			GSpecialVillagerInfo* info = &InfoList[index];
			if ((sex == -1 || sex == info->field_0x44) &&
			    (job == 0 || job == info->field_0x48 || info->field_0x48 == 0) && info->field_0x5c == 0 &&
			    info->name[0] != '\0')
			{
				return info;
			}
			remaining--;
			index = (index + 1) % numInfos;
		}
	}
	return NULL;
}

bool32_t GSpecialVillagerInfo::AreAllNamesUsed()
{
	GSpecialVillagerInfo* info = InfoList;
	for (uint32_t i = GetNumInfos(); i != 0; i--, info++)
	{
		if (info->field_0x5c == 0)
		{
			return false;
		}
	}
	return true;
}

bool32_t SpecialVillager::Save(GameOSFile& file)
{
	if (Villager::Save(file))
	{
		file.WriteIt(InfoIndex);
		return true;
	}
	return false;
}

bool32_t SpecialVillager::Load(GameOSFile& file)
{
	if (Villager::Load(file))
	{
		file.ReadIt(InfoIndex);
		return true;
	}
	return false;
}

void GSpecialVillagerInfo::InitOnStartup()
{
	LHLinkedList<LHMailContacts*>* contacts = NULL;
	uint32_t                       numInfos = 0;
	NumInfos = SPECIAL_VILLAGER_INFO_LIST_SIZE;
	unsigned long numContacts = SPECIAL_VILLAGER_INFO_LIST_SIZE;
	if (GGame::Mail != NULL)
	{
		if (GGame::Mail->GetContactNames(&numContacts))
		{
			contacts = GGame::Mail->GetContactList();
			numContacts = 0;
			if (contacts != NULL)
			{
				numContacts = contacts->count;
			}
		}
	}
	else
	{
		numContacts = 0;
	}
	NumInfos = numContacts + SPECIAL_VILLAGER_INFO_LAST;
	InfoList = NEW(388) GSpecialVillagerInfo[SPECIAL_VILLAGER_INFO_LIST_SIZE];
	if (contacts != NULL)
	{
		for (LHLinkedNode<LHMailContacts*>* node = contacts->GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload != NULL)
			{
				strncpy(InfoList[numInfos].name, node->payload->Name, sizeof(InfoList[numInfos].name) - 1);
				InfoList[numInfos].field_0x5c = 0;
				InfoList[numInfos].field_0x40 = GRand::LocalRand(40) + 11;
				InfoList[numInfos].field_0x44 = numInfos & 1;
				InfoList[numInfos].field_0x48 = 0;
				InfoList[numInfos].field_0x4c = GRand::LocalRand(2);
				InfoList[numInfos].field_0x50 = -1;
				InfoList[numInfos].field_0x54 = GRand::LocalRand(31);
				InfoList[numInfos].field_0x58 = 0;
				numInfos++;
			}
		}
	}
	uint32_t end = NumInfos - numInfos;
	for (uint32_t i = 0; numInfos < end; i++)
	{
		InfoList[numInfos] = Infos[i];
		numInfos++;
	}
	NumInfos = numInfos;
}

void SpecialVillager::InitOnStartup()
{
	GSpecialVillagerInfo::InitOnStartup();
}

uint32_t GSpecialVillagerInfo::GetNumInfos()
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return SPECIAL_VILLAGER_INFO_LAST;
	}
	return NumInfos;
}

GSpecialVillagerInfo::~GSpecialVillagerInfo() {}

void GSpecialVillagerInfo::OnClearMap()
{
	GSpecialVillagerInfo* info = InfoList;
	for (uint32_t i = GetNumInfos(); i != 0; i--)
	{
		info->field_0x5c = 0;
		info++;
	}
}
