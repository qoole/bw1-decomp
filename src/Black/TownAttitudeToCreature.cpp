#include "GameTimeConstants.h"

#include "CreatureAttitudeConstants.h"
#include "TownCreatureInfo.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureAgenda.h"
#include "CreatureBeliefType.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreaturePhysical.h"
#include "CreaturePlan.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameThingWithPos.h"
#include "MapCoords.h"
#include "Town.h"

uint32_t Town::GetTownAttitudeToCreature(Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->AboutCreature == creature)
		{
			return node->payload->Attitude;
		}
	}
	return TOWN_ATTITUDE_TO_CREATURE_NEVER_SEEN;
}

void Town::CreateCreatureInfo(Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->AboutCreature == creature)
		{
			return;
		}
	}

	TownCreatureInfo* info = NEW(39) TownCreatureInfo(creature, GGame::g_game->data.GameTurn);
	CreatureInfoList.Add(info);
}

void Town::UpdateAttitudeToCreature()
{
	LHLinkedNode<TownCreatureInfo*>* next;
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		TownCreatureInfo* info = node->payload;
		Creature*         creature = info->AboutCreature;
		if (creature->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
		{
			CreatureInfoList.Remove(info);
			delete info;
			continue;
		}

		Town* nearestTown = Pos.GetNearestTown(10.0f);
		if (creature->mind->agenda.CurrentPlan.IsValid() && nearestTown == this)
		{
			CREATURE_ACTION           action = creature->CalculatePerceivedCurrentAction();
			TOWN_ATTITUDE_TO_CREATURE attitude =
				(TOWN_ATTITUDE_TO_CREATURE)(creature->mind->agenda.CurrentPlan.ObjectToActOn->Pointer
			                                    ->*CreatureAgenda::ActionTable[action]
			                                    .AttitudeToCreature)();
			if (creature->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_HUNGER &&
			    creature->mind->agenda.CurrentPlan.ObjectToActOn != NULL &&
			    creature->mind->agenda.CurrentPlan.ObjectToActOn->GetType() == CREATURE_BELIEF_TYPE_VILLAGER &&
			    creature->physical->ObjectCarried == creature->mind->agenda.CurrentPlan.ObjectToActOn->Pointer)
			{
				attitude = TOWN_ATTITUDE_TO_CREATURE_FEAR;
			}

			if (attitude != TOWN_ATTITUDE_TO_CREATURE_NONE)
			{
				bool32_t changed = attitude != info->Attitude;
				if (changed || attitude == TOWN_ATTITUDE_TO_CREATURE_FEAR)
				{
					info->Attitude = attitude;
					info->GameTurnAttitudeSet = GGame::g_game->data.GameTurn;
					if (changed)
					{
						creature->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_TOWN_ATTITUDE_TO_CREATURE, attitude,
						                                  NULL, NULL, 0);
					}
				}
			}
		}

		float attitudeDurations[NUM_TOWN_ATTITUDES_TO_CREATURE] = {15.0f, 0.0f, 10.0f, 30.0f, 10.0f};
		switch (info->Attitude)
		{
		case TOWN_ATTITUDE_TO_CREATURE_NONE:
			break;
		default: {
			float seconds = (float)((GGame::g_game->data.GameTurn - info->GameTurnAttitudeSet) /
			                        GGameInfo::Info.NumGameTicksPerSecond());
			float duration = 0.0f;
			if (info->Attitude < NUM_TOWN_ATTITUDES_TO_CREATURE)
			{
				duration = attitudeDurations[info->Attitude];
			}
			if (seconds > duration)
			{
				info->Attitude = TOWN_ATTITUDE_TO_CREATURE_NONE;
				info->GameTurnAttitudeEnded = GGame::g_game->data.GameTurn;
			}
			break;
		}
		}
	}
}
