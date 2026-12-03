#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "PlaytimeDance.h"
#include "Abode.h"
#include "AbodeInfo.h"
#include "Dance.h"
#include "DanceInfo.h"
#include "Game.h"
#include "Playtime.h"
#include "CellSize.h"
#include "PlaytimeInfo.h"
#include "MultiMapFixed.h"
#include "Town.h"
#include "Villager.h"

GPlaytimeInfo GPlaytimeInfo::Infos[PLAYTIME_INFO_LAST];

GBaseInfo* GPlaytimeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = PLAYTIME_INFO_LAST;
	return Infos;
}

Playtime::Playtime(Town* town)
{
	for (uint32_t i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].Init(town->Pos, &GPlaytimeInfo::Infos[i], town);
	}
}

Town* PlaytimeElement::GetTown()
{
	return town;
}

void Playtime::Process()
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		PlaytimeElement* element = &Elements[i];
		element->Process();
		if (element->IsFunctional() == true)
		{
			bool32_t found = false;
			for (OrderedNode<PlaytimeElement>* node = Sorted.GetHead(); node != NULL; node = node->next)
			{
				if (element == node->data)
				{
					found = true;
				}
			}
			if (!found)
			{
				Sorted.Insert(element);
			}
		}
	}
}

void Playtime::ConvertToPlanned()
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].ConvertToPlanned();
	}
}

void Playtime::AddStructure(MultiMapFixed* structure)
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].AddStructure(structure);
	}
}

void Playtime::RemoveStructure(MultiMapFixed* structure)
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].RemoveStructure(structure);
	}
}

bool32_t Playtime::AddPlaytimeVillager(Villager* villager)
{
	for (OrderedNode<PlaytimeElement>* node = Sorted.GetHead(); node != NULL; node = node->next)
	{
		if (node->data->AddPlaytimeVillager(villager) == true)
		{
			return true;
		}
	}
	return false;
}

void PlaytimeElement::Init(const MapCoords& pos, const GPlaytimeInfo* playtime_info, Town* owner)
{
	town = owner;
	info = playtime_info;
	CurrentDance = NULL;
	Structure = NULL;
	CreateDance(pos);
}

void PlaytimeElement::ToBeDeleted(bool32_t delete_now)
{
	if (CurrentDance.Get() != NULL)
	{
		CurrentDance->ToBeDeleted(false);
	}
	PlaytimeElement::ToBeDeleted(delete_now);
}

bool32_t PlaytimeElement::Process()
{
	if (GetStructure() != NULL)
	{
		if (GetStructure()->IsPlaytimeStructure())
		{
			Structure->Process();
		}
		if (GetStructure()->IsPlaytimeStarted())
		{
			if (!Playing)
			{
				StartTime = GGame::g_game->data.GameTurn;
				PlayCount++;
				Playing = true;
			}
		}
		else if (Playing)
		{
			EndTime = GGame::g_game->data.GameTurn;
			Playing = false;
		}
	}
	if (CurrentDance.Get() != NULL)
	{
		if (CurrentDance->HasDanceProperlyStarted())
		{
			if (!Playing)
			{
				StartTime = GGame::g_game->data.GameTurn;
				PlayCount++;
				Playing = true;
			}
		}
		else if (Playing)
		{
			Playing = false;
			EndTime = GGame::g_game->data.GameTurn;
		}
	}
	return true;
}

void PlaytimeElement::SetNumPlayers(uint32_t num_players)
{
	NumPlayersTime = GGame::g_game->data.GameTurn;
	NumPlayers = num_players;
}

void PlaytimeElement::SetStructure(MultiMapFixed* structure)
{
	if (CurrentDance.Get() != NULL && structure != NULL)
	{
		CurrentDance->SetPos(structure->Pos);
	}
	Structure = structure;
}

bool32_t PlaytimeElement::IsFunctional()
{
	if (info->StructureType != OBJECT_TYPE_INVALID)
	{
		if (GetStructure() == NULL)
		{
			return false;
		}
		if (GetStructure()->IsFunctional() == false)
		{
			return false;
		}
	}
	if (info->DanceInfo == DANCE_INFO_NONE || CurrentDance.Get() != NULL)
	{
		return true;
	}
	return false;
}

bool32_t PlaytimeElement::IsInProgress()
{
	return IsFunctional() && StartTime != 0 && EndTime == 0;
}

Dance* PlaytimeElement::CreateDance(const MapCoords& pos)
{
	CurrentDance = NULL;
	if (info->DanceInfo != DANCE_INFO_NONE)
	{
		CurrentDance = NEW(216) Dance(pos, &GDanceInfo::Infos[info->DanceInfo], GetTown(),
		                              GDanceInfo::Infos[info->DanceInfo].Duration, false, NULL);
	}
	return CurrentDance.Get();
}

bool32_t PlaytimeElement::AddPlaytimeVillager(Villager* villager)
{
	MultiMapFixed* structure = GetStructure();
	if (structure != NULL && structure->IsPlaytimeStructure() && structure->AddPlaytimeVillager(villager) == true)
	{
		return true;
	}
	if (CurrentDance.Get() != NULL && CurrentDance->FindDanceGroup(villager) == true)
	{
		MapCoords pos;
		villager->CalculateDancePosition(CurrentDance.Get()->Pos, &pos);
		villager->SetupMoveToPos(pos, VILLAGER_STATE_DANCE_BUT_NOT_WORSHIP);
		return true;
	}
	return false;
}

MultiMapFixed* PlaytimeElement::GetStructure()
{
	if (Structure != NULL && Structure->IsAvailable())
	{
		return Structure;
	}
	return NULL;
}

float PlaytimeElement::GetDesire()
{
	if (IsFunctional())
	{
		return info->Weight / (PlayCount + 1) / PLAYTIME_DESIRE_DIVISOR;
	}
	return 0.0f;
}

void PlaytimeElement::AddStructure(MultiMapFixed* structure)
{
	if (GetStructure() == NULL && info->StructureType == structure->GetInfo()->type)
	{
		Abode* abode = dynamic_cast<Abode*>(structure);
		if (abode == NULL || abode->GetInfo()->AbodeNumber == info->AbodeNumber)
		{
			SetStructure(structure);
		}
	}
}

void PlaytimeElement::RemoveStructure(MultiMapFixed* structure)
{
	if (GetStructure() == NULL || structure == GetStructure())
	{
		SetStructure(NULL);
	}
}

int PlaytimeElement::ConvertToPlanned()
{
	return 0;
}
