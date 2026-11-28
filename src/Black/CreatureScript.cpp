#include "MapCellConstants.h"
#include "MaxFloat.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureScript.h"

#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For Creature */
#include "Creature3D.h"           /* For LH3DCreature */
#include "CreatureForcedAction.h" /* For CreatureForcedAction */
#include "CreatureInfo.h"         /* For CreatureInfo */
#include "CreatureMental.h"       /* For CreatureMental */
#include "CreatureMentalBelief.h" /* For CreatureBelief */
#include "CreaturePhysical.h"     /* For CreaturePhysical */
#include "Game.h"                 /* For GGame */
#include "Player.h"               /* For GPlayer */

const float        ScriptMoveToPosStandingHeightOffset = 22.0f;
const float        ScriptMoveToPosStandingHeightScale = 0.7f;
extern const float unused = 0.7f;

Creature* Creature::ScriptCreateCreatureRelativeToCreature(Creature* creature, float scale, const MapCoords& coords,
                                                           CREATURE_TYPE type)
{
	GPlayer* player = GGame::g_game->GetNextPlayer(NULL);
	while (player != NULL && player->creature.Get() != NULL)
	{
		player = GGame::g_game->GetNextPlayer(player);
	}
	Creature* newCreature = Create(coords, &CreatureInfo::Infos[type], player);
	newCreature->ReactionsEnabled = false;
	newCreature->LearningEnabled = false;
	float size = creature->physical->Size * scale;
	newCreature->physical->Creature3d->SetSize(size);
	newCreature->physical->Size = size;
	newCreature->physical->SetStrength(creature->physical->GetStrength() * scale);
	float weakStrong = creature->physical->Creature3d->GetWeakStrong();
	weakStrong = weakStrong < 0.0f ? weakStrong / scale : weakStrong * scale;
	weakStrong = weakStrong < 0.0f ? 0.0f : (weakStrong > 1.0f ? 1.0f : weakStrong);
	newCreature->physical->Creature3d->SetWeakStrong(weakStrong);
	return newCreature;
}

void Creature::SetFocus(const LHPoint& focus)
{
	mind->LookState.ScriptFocus = true;
	mind->LookState.field_0x38 = true;
	mind->LookState.field_0x40 = focus;
	PrepareCreatureForScriptedAction(true);
	LHPoint point = focus;
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_TO_FACE_POS,
	                                          NEW(40) SubArgumentPoint(point), &Creature::LookAtPosition, NULL);
}

void Creature::SetFocus(GameThingWithPos* thing)
{
	mind->LookState.ScriptFocus = true;
	mind->LookState.field_0x38 = false;
	mind->LookState.field_0x3c = thing;
	PrepareCreatureForScriptedAction(true);
	CreatureBelief* belief = mind->AddBeliefAboutObject(this, thing);
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_TO_FACE_OBJECT,
	                                          NEW(50) SubArgumentObjectAndFloat(belief, 2.0f), NULL, NULL);
}

void Creature::ScriptTurnOffAllDesires()
{
	for (unsigned long desire = 0; desire < NUM_CREATURE_DESIRES; desire++)
	{
		mind->desires.SetActivated((CREATURE_DESIRES)desire, false);
	}
}

void Creature::ScriptTurnOnDesireAndMakeItMaximum(CREATURE_DESIRES desire)
{
	mind->desires.SetActivated(desire, true);
	mind->desires.MakeDesireMax(desire);
}

void Creature::ScriptLearnDistinctionAboutActivityObject(CREATURE_DESIRES desire, ATTRIBUTE_TYPE attribute,
                                                         unsigned long amount)
{
	DecisionTreeAgenda*                    agenda = mind->decision_tree_collection.agendas[0].contents[desire];
	LHLinkedList<CreatureLearningEpisode*> examples;
	agenda->Initialise(examples);
	agenda->Root->field_0x80 = attribute;
	for (unsigned long i = 0; i < AttributeTest::AttributeArray[attribute]->Instance->ValueRange(); i++)
	{
		AttributeTest* test = NEW(75) AttributeTest(attribute, i, agenda->Root, agenda);
		if (i == amount)
		{
			test->field_0x90 = 10;
		}
		else
		{
			test->field_0x90 = 0;
		}
		agenda->Root->Children.AddToEnd(test);
	}
	agenda->trees[1].root.tests[0] = agenda->Root;
	agenda->trees[0].root.tests[0] = agenda->Root;
}

void Creature::PrepareCreatureForScriptedAction(int stop_moving)
{
	if (!IsControlledByScript())
	{
		SetControlledByScript(true);
	}
	FinishActionUnsuccessfully(NULL, stop_moving, true);
	CreaturePlan plan(CREATURE_DESIRE_TO_OBEY_PLAYER, CREATURE_FOLLOW_PLAYER, NULL, mind->GetBeliefAboutObject(this),
	                  NULL, MaxFloat);
	mind->agenda.CurrentPlan = plan;
	mind->agenda.SubActionAgenda.ClearSubActionAgenda();
}

void Creature::ScriptMoveToPos(LHPoint* pos, float speed)
{
	PrepareCreatureForScriptedAction(false);
	float duration = pos->GetDistance2D(Pos.GetLHPoint()) * 0.16666667f;
	float standingHeight = GetCreature3D()->GetStandingHeight();
	float limit = ScriptMoveToPosStandingHeightScale * standingHeight + ScriptMoveToPosStandingHeightOffset;
	if (GetHeight() > duration)
	{
		duration = GetHeight();
	}
	else if (duration > limit)
	{
		duration = limit;
	}
	if (speed != 0.0f)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(111) SubArgumentPointAndFloat(*pos, speed),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(112) SubArgumentPointAndFloat(*pos, speed),
		                                          &Creature::LookAtPosition, NULL);
	}
	else
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(116) SubArgumentPointAndFloat(*pos, duration),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(117) SubArgumentPointAndFloat(*pos, GetHeight()),
		                                          &Creature::LookAtPosition, NULL);
	}
}

void Creature::ScriptPlayIndividualAnimation(unsigned long anim)
{
	PrepareCreatureForScriptedAction(true);
	for (uint32_t i = 0; i < ScriptAnimRepeats; i++)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_INDIVIDUAL_ACTION,
		                                          NEW(127) SubArgumentInteger(anim), NULL, NULL);
	}
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_WAIT_UNTIL_FREE, NULL, NULL, NULL);
}

void Creature::ScriptPlayStaticAnimation(unsigned long anim, float duration)
{
	PrepareCreatureForScriptedAction(true);
	for (uint32_t i = 0; i < ScriptAnimRepeats; i++)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_STATIC_ACTION,
		                                          NEW(137) SubArgumentIntegerAndFloat(anim, duration), NULL, NULL);
	}
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_WAIT_UNTIL_FREE, NULL, NULL, NULL);
}

void Creature::ScriptDoAction(CREATURE_ACTION action, GameThingWithPos* object, GameThingWithPos* second_object)
{
	CreatureForcedAction::InProgress = true;
	PrepareCreatureForScriptedAction(true);
	CreatureBelief* belief = mind->AddBeliefAboutObject(this, object);
	CreatureBelief* secondBelief = second_object != NULL ? mind->AddBeliefAboutObject(this, second_object) : NULL;
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, action, belief, secondBelief, true, true);
}

void Creature::ScriptReleaseFromScript()
{
	mind->LookState.ScriptFocus = false;
	FinishActionUnsuccessfully("finishing script", 1, 1);
}

void Creature::ScriptLearnEverything()
{
	CheatLearnEverything();
}

void Creature::ScriptSetKnowsAction(CREATURE_ACTION_LEARNING_TYPE type, unsigned long action, bool32_t knows)
{
	mind->ActionsKnownAbout.SetKnowsAction(this, type, action, knows);
	if (knows && type == CREATURE_ACTION_LEARNING_TYPE_MAGIC)
	{
		mind->learning.NumTimesMagicActionSeen[action] =
			(unsigned long)NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action);
	}
}

void Creature::ScriptSetAgendaPriority(float priority)
{
	mind->agenda.CurrentPlan.AgendaPriority = priority;
}
