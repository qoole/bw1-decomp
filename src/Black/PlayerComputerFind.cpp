#include "MaxFloat.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CellSize.h"
#include "PlayerComputer.h"

#include "Abode.h"
#include "Citadel.h"
#include "Creature.h"
#include "Field.h"
#include "FishFarm.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "MapCoords.h"
#include "Player.h"
#include "SpellIcon.h"
#include "Town.h"
#include "Utils.h"
#include "WorshipSite.h"

float GComputerPlayer::CheatFindAnyOldTown(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		Town* town = player->towns.head;
		if (town != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			float             distance = GUtils::GetDistanceInMetres(town->Pos, MapCoords(status->ReportedHandPos));
			if (distance < bestDistance)
			{
				bestDistance = distance;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldTownToTakeOver(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			if (town->GetPlayer() != GetPlayer())
			{
				float distance = GUtils::GetDistanceInMetres(
					town->Pos, MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestTown = town;
				}
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldPlayer(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			node.RelevantObject = player;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindMyCreature(CPDesireNode& node)
{
	Creature* creature = GetCreature();
	if (creature != NULL)
	{
		node.RelevantObject = creature;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldWorshipSite(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		Citadel* citadel = player->GetCitadel();
		if (citadel != NULL)
		{
			for (int i = 0; i < MAX_WORSHIP_SITES; i++)
			{
				WorshipSite* site = citadel->WorshipSites[i];
				if (site != NULL)
				{
					float distance = GUtils::GetDistanceInMetres(
						site->Pos, MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
					if (distance < bestDistance)
					{
						bestDistance = distance;
						bestSite = site;
					}
				}
			}
		}
	}
	if (bestSite != NULL)
	{
		node.RelevantObject = bestSite;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldOtherCreature(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		Creature* creature = player->GetCreature();
		if (creature != NULL && creature != GetCreature())
		{
			node.RelevantObject = player->GetCreature();
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldSpellIcon(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		Citadel* citadel = player->GetCitadel();
		if (citadel != NULL)
		{
			for (uint32_t type = 0; type < MAGIC_TYPE_LAST; type++)
			{
				SpellIcon* icon = citadel->FindSpellIcon((MAGIC_TYPE)type);
				if (icon != NULL)
				{
					node.RelevantObject = icon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldField(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			LHLinkedNode<Field*>* fieldNode = town->FieldList.GetStart();
			if (fieldNode != NULL)
			{
				node.RelevantObject = fieldNode->payload;
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldFishFarm(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			LHLinkedNode<FishFarm*>* fishFarmNode = town->FishFarms.GetStart();
			if (fishFarmNode != NULL)
			{
				node.RelevantObject = fishFarmNode->payload;
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldFoodPotFromOtherTown(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldTree(CPDesireNode& node)
{
	MapCoords handPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   tree = handPos.FindNearType(OBJECT_TYPE_FOREST_TREE, 250.0f);
	if (tree != NULL)
	{
		node.RelevantObject = tree;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldWoodPotFromOtherTown(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldVillager(CPDesireNode& node)
{
	MapCoords handPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   villager = handPos.FindNearType(OBJECT_TYPE_VILLAGER, 250.0f);
	if (villager != NULL)
	{
		node.RelevantObject = villager;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldThingToThrow(CPDesireNode& node)
{
	MapCoords handPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   object = handPos.FindNearType(OBJECT_TYPE_FOREST_TREE, 250.0f);
	if (object != NULL)
	{
		node.RelevantObject = object;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldAggressiveSpellIcon(CPDesireNode& node)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		SpellIcon* icon = citadel->FindSpellIcon(MAGIC_TYPE_FIREBALL);
		if (icon != NULL)
		{
			icon->GetWorshipSite();
			node.RelevantObject = icon;
			return 1.0f;
		}
		icon = citadel->FindSpellIcon(MAGIC_TYPE_LIGHTNING_BOLT);
		if (icon != NULL)
		{
			icon->GetWorshipSite();
			node.RelevantObject = icon;
			return 1.0f;
		}
		for (uint32_t type = 0; type < MAGIC_TYPE_LAST; type++)
		{
			if (GMagicEffectInfo::Infos[type].PerceivedPlayerDesire == 2)
			{
				icon = citadel->FindSpellIcon((MAGIC_TYPE)type);
				if (icon != NULL)
				{
					icon->GetWorshipSite();
					node.RelevantObject = icon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldImpressiveSpellIcon(CPDesireNode& node)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (uint32_t type = 0; type < MAGIC_TYPE_LAST; type++)
		{
			if (GMagicEffectInfo::Infos[type].PerceivedPlayerDesire == 2 ||
			    GMagicEffectInfo::Infos[type].PerceivedPlayerDesire == 1)
			{
				SpellIcon* icon = citadel->FindSpellIcon((MAGIC_TYPE)type);
				if (icon != NULL)
				{
					icon->GetWorshipSite();
					node.RelevantObject = icon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyObjectToAttachLeashTo(CPDesireNode& node)
{
	return CheatFindAnyOldThingToThrow(node);
}

float GComputerPlayer::CheatFindAnyOldAbode(CPDesireNode& node)
{
	float  bestDistance = MaxFloat;
	Abode* bestAbode = NULL;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
			{
				float distance = abode->Pos.GetDistance(MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestAbode = abode;
				}
			}
		}
	}
	if (bestAbode != NULL)
	{
		node.RelevantObject = bestAbode;
		return 1.0f;
	}
	return 0.0f;
}
