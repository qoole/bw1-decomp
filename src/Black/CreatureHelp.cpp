#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureHelp.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "Game.h"
#include "GameInfo.h"
#include "HelpSystem.h"

CreatureHelpState::CreatureHelpState()
{
	field_0x0 = 0;
	field_0x4 = 0;
	field_0x8 = 0;
	field_0x8c = 0;
	field_0x88 = 0;
	field_0xc = 0;
	int i;
	for (i = 0; i < 0xc; i++)
	{
		LessonHelpShown[i] = 0;
		field_0x40[i] = 0;
	}
	for (i = 0; i < 6; i++)
	{
		field_0x70[i] = 0;
	}
	field_0x90 = 0;
	field_0x94 = 10;
}

void Creature::CheatClearHelpTimeDisplayed()
{
	for (int i = 0; i < CREATURE_HELP_TYPE_LAST; i++)
	{
		for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[i].head.Get(); node != NULL;
		     node = node->next.Get())
		{
			node->payload->field_0x14 = 0;
		}
	}
}

bool32_t Creature::HelpHasntBeenDisplayedRecently(CREATURE_HELP_TYPE type, unsigned long help)
{
	for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].head.Get(); node != NULL;
	     node = node->next.Get())
	{
		CreatureHelpStackEntry* entry = node->payload;
		if (entry->field_0x0 == help)
		{
			float seconds = (GGame::g_game->data.GameTurn - entry->field_0x14) / GameInfo.NumGameTicksPerSecond();
			float interval = type == CREATURE_HELP_TYPE_CURRENT_DESIRE ? 5.0f : 60.0f;
			if (entry->field_0x14 != 0 && seconds < interval)
			{
				return false;
			}
			return true;
		}
	}
	return true;
}

void Creature::InvalidateHelpStackEntry(CREATURE_HELP_TYPE type, unsigned long help)
{
	for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].head.Get(); node != NULL;
	     node = node->next.Get())
	{
		CreatureHelpStackEntry* entry = node->payload;
		if (entry->field_0x0 == help)
		{
			entry->field_0x14 = GGame::g_game->data.GameTurn;
			entry->field_0x18 = 0;
			return;
		}
	}
	CreatureHelpStackEntry* entry = NEW(428) CreatureHelpStackEntry(help, NULL, *(const MapCoords*)NULL);
	entry->field_0x14 = GGame::g_game->data.GameTurn;
	entry->field_0x18 = 0;
	HelpStack.Entries[type].AddToEnd(entry);
}

void Creature::ClearHelpStack(CREATURE_HELP_TYPE type)
{
	HelpStack.Entries[type].DeleteAll();
}

CreatureHelpStack::~CreatureHelpStack()
{
	for (int i = 0; i < CREATURE_HELP_TYPE_LAST; i++)
	{
		Entries[i].DeleteAll();
	}
}

void Creature::ProcessHelpStack()
{
	if (GGame::g_game->help_system->IsDialogueControlled())
	{
		return;
	}
	for (unsigned int i = 0; i < CREATURE_HELP_TYPE_LAST; i++)
	{
		for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[i].head.Get(); node != NULL;
		     node = node->next.Get())
		{
			CreatureHelpStackEntry* entry = node->payload;
			if (entry->field_0x18 == 0)
			{
				continue;
			}
			SendCandidateHelpScript((CREATURE_HELP_TYPE)i, entry->field_0x0, entry->thing, &entry->coords, 0);
			entry->field_0x14 = GGame::g_game->data.GameTurn;
			entry->field_0x18 = 0;
			return;
		}
	}
}

CreatureHelpStackEntry::CreatureHelpStackEntry(uint32_t param_2, GameThingWithPos* thing, const MapCoords& coord)
{
	field_0x0 = param_2;
	this->thing = thing;
	if (&coord != NULL)
	{
		coords = coord;
	}
	field_0x14 = 0;
	field_0x18 = 1;
}
