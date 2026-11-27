#include <windows.h> /* For min, max */

#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "CreatureAttitudeConstants.h"
#include "PlayerComputer.h"
#include "PlayerComputerDistance.h"

#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Game.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Town.h"
#include "WorshipSpellIcon.h"

static float unused = 0.0f;

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchStuffHeIsThrowingAtMe(CPDesireNode& node)
{
	Citadel* citadel = Player->GetCitadel();
	if (citadel)
	{
		CitadelHeart* heart = citadel->GetCitadelHeart();
		if (heart && heart->LastImpactTurn)
		{
			float time = GGame::g_game->data.GameTurn - heart->LastImpactTurn;
			if (time > 20.0f)
			{
				time *= 1.0f / 600.0f;
				float desire = 1.0f - min(time, 1.0f);
				node.RelevantObject = heart;
				return desire;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchAggressiveMagicHeIsChuckingAtMe(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindOtherCreatureAndReturnHowAggressiveAndNear(CPDesireNode& node)
{
	float     bestDesire = 0.0f;
	float     range = GetMaxDistance();
	Creature* bestCreature = NULL;
	for (LHLinkedNode<Creature*>* creatureNode = Creature::CreatureList.GetStart(); creatureNode != NULL;
	     creatureNode = creatureNode->next.Get())
	{
		Creature* creature = creatureNode->payload;
		if (creature != GetCreature() && creature->Pos.CalculateMostInfluentialPlayer() == Player &&
		    Player->GetCitadel() && !(creature->GetPlayer() && creature->GetPlayer()->IsAllied(GetPlayer()) == true))
		{
			float distance = creature->Pos.GetDistance(Player->GetCitadel()->Pos);
			float desire = GetDesireDistanceModifier(distance, range);
			for (Town* town = Player->towns.head; town != NULL; town = town->next)
			{
				float townDistance = creature->Pos.GetDistance(town->GetAreaCentre());
				if (town->GetRadius() * 1.2f > townDistance)
				{
					desire += 1.0f;
				}
				desire += GetDesireDistanceModifier(townDistance, town->influence);
			}
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestCreature = creature;
			}
		}
	}
	if (bestCreature)
	{
		node.RelevantObject = bestCreature;
		return min(bestDesire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForPhysicalShieldSpell(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetParentObject());
	if (object && !IsSpellAtPos(object->Pos, MAGIC_TYPE_PHYSICAL_SHIELD, 0.0f))
	{
		return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_PHYSICAL_SHIELD, object->Pos) * 2.0f, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindThingToThrowAtTownAndReturnNearnessAndSizeOfObject(CPDesireNode& node)
{
	MapCoords pos;
	Town*     town = dynamic_cast<Town*>(node.GetParentObject());
	if (town)
	{
		float desire = town->belief.BoredomMultiplier[REACTION_REACT_TO_FLYING_OBJECT];
		float villagers = min(town->GetPosWhereVillagersAre(GetHandPos(), pos), 1.0f);
		if (villagers > 0.01f)
		{
			MapCoords nearest;
			if (GetPlayer()->FindNearestPosInsideInfluence(pos, nearest))
			{
				desire = ThrowEffectivenessAtPos(nearest, pos) * (villagers * desire);
				MapCoords handPos = ActionState->Pos;
				Object*   object =
					handPos.FindObjectForComputerPlayer(*this, &GComputerPlayer::DesireToThrowObjectToImpress, 250.0f);
				if (object)
				{
					node.RelevantObject = object;
					node.Argument.PointValue = pos.GetLHPoint();
					return desire;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToDamageTown(Object* object)
{
	if (object->CanBeThrownByPlayer() && object->PhysicallyDestroysAbodes())
	{
		return object->GetWeight();
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToDamageCreature(Object* object)
{
	if (object->CanBeThrownByPlayer() && (object->PhysicallyDestroysAbodes() || object->IsTree()))
	{
		return object->GetWeight();
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToImpress(Object* object)
{
	if (object->CanBeThrownByPlayer() && !object->PhysicallyDestroysAbodes())
	{
		return object->GetImpressiveValue() + object->GetArtifactImpressiveModifier();
	}
	return 0.0f;
}

float GComputerPlayer::FindThingToThrowAndReturnNearnessAndSizeOfObject(CPDesireNode& node)
{
	float     effectiveness = 1.0f;
	Creature* creature = dynamic_cast<Creature*>(node.GetParentObject());
	Creature* myCreature = GetPlayer()->GetCreature();
	if (creature)
	{
		if (myCreature)
		{
			float distance = creature->Pos.GetDistance(myCreature->Pos);
			if (distance < max((GetHeightOfCreatureIgnoringShrinkingNearCitadel(*myCreature) +
			                    GetHeightOfCreatureIgnoringShrinkingNearCitadel(*creature)) *
			                       2.0f,
			                   30.0f))
			{
				return 0.0f;
			}
		}
		MapCoords nearest;
		if (!GetPlayer()->FindNearestPosInsideInfluence(creature->Pos, nearest))
		{
			return 0.0f;
		}
		effectiveness = ThrowEffectivenessAtPos(nearest, creature->Pos);
	}
	MapCoords handPos = GetHandPos();
	Object*   object =
		handPos.FindObjectForComputerPlayer(*this, &GComputerPlayer::DesireToThrowObjectToDamageCreature, 250.0f);
	if (object)
	{
		node.RelevantObject = object;
		return effectiveness;
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CastShieldToProtect(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Object Set") && ValidateObject(icon != NULL, "No Icon Set"))
	{
		float      radius = object->GetRadius() * 2.0f;
		MAGIC_TYPE type = icon->GetMagicType();
		if (ValidateObject(!IsSpellAtPos(object->GetInteractPos(), type, radius), "Spell Shield aready there"))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(236) PlayerSubActionArgument(icon)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
			                          PlayerSubActionArgument::CreateList(
										  NEW(238) PlayerSubActionArgument(object->GetInteractPos().GetLHPoint()),
										  NEW(239) PlayerSubActionArgument(type),
										  NEW(240) PlayerSubActionArgument(radius),
										  NEW(241) PlayerSubActionArgument(icon)));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::UseCreatureAsDiversionAgainstPlayer(CPDesireNode& node)
{
	return false;
}

bool32_t GComputerPlayer::ThrowRockAtCreature(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThing*        parent = node.GetParentObject();
	if (ValidateObject(object != NULL, "Nothing to throw") && ValidateObject(parent != NULL, "No town"))
	{
		Creature* creature = parent->CastCreature();
		ValidateObject(creature != NULL, "No creature");
		if (creature)
		{
			LHPoint pos = creature->Pos.GetLHPoint();
			if (ActionPickupObject(object))
			{
				ActionState->AddSubAction(PLAYER_SUB_ACTION_THROW_OBJECT_IN_HAND_AT_POS,
				                          PlayerSubActionArgument::CreateList(NEW(270) PlayerSubActionArgument(pos)));
				return true;
			}
		}
	}
	return false;
}
