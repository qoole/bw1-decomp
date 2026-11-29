#include <string.h> /* For strcpy */

#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "AnimatedGesture.h"
#include "Creature.h"
#include "CreatureReceiveSpell.h"
#include "CreatureMental.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GestureSystemPacketData.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MapCoords.h"
#include "LeashStatus.h"
#include "Player.h"
#include "SpellIcon.h"
#include "WorshipSpellIcon.h"
#include "Rand.h"

#define PLAYER_ACTION_TIME_VERY_SHORT       0.1f
#define PLAYER_ACTION_TIME_GESTURE          8.0f
#define PLAYER_ACTION_SAY_TEXT_SECONDS      5.0f
#define PLAYER_ACTION_NEAR_DISTANCE         80.0f
#define PLAYER_ACTION_LEASH_ATTACH_DISTANCE 30.0f
#define PLAYER_ACTION_MAX_CHANT_SECONDS     60.0f
#define PLAYER_ACTION_MAX_WAIT_SECONDS      60.0f

static float GestureSpeedScale = 30.0f;

int PlayerActionState::SubStateInitiatePickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* thing = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->GetInteractPos(), TargetPoint);
	return 0;
}

int PlayerActionState::SubStateFinishPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TargetPoint = arguments.GetAtPosition(0)->PointValue;
	return 0;
}

int PlayerActionState::SubStateFinishMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformSetHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint& point = arguments.GetAtPosition(0)->PointValue;
	TargetPoint = point;
	HandPoint = point;
	UpdateHandPointAltitude();
	return 0;
}

int PlayerActionState::SubStatePerformSetHandToPosDirectY(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint& point = arguments.GetAtPosition(0)->PointValue;
	TargetPoint = point;
	HandPoint = point;
	return 0;
}

int PlayerActionState::SubStateInitiateMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* thing = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->GetInteractPos(), TargetPoint);
	return 0;
}

int PlayerActionState::SubStateFinishMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* thing = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->GetInteractPos(), TargetPoint);
	TargetPoint.y = thing->GetInteractPos().Altitude() + thing->GetHeight();
	return 0;
}

int PlayerActionState::SubStateFinishMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TargetPoint = arguments.GetAtPosition(0)->PointValue;
	return 0;
}

int PlayerActionState::SubStateFinishMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* thing = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->GetInteractPos(), TargetPoint);
	return 0;
}

int PlayerActionState::SubStateFinishMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateFinishThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	GInterfaceStatus* status = GetPlayer()->GetLeaderInterfaceStatus();
	status->HandPhysics.ThrowVelocity.x = 0.0f;
	status->HandPhysics.ThrowVelocity.y = 0.0f;
	status->HandPhysics.ThrowVelocity.z = 0.0f;
	status->HandPhysics.ThrowAngularVelocity.x = 0.0f;
	status->HandPhysics.ThrowAngularVelocity.y = 0.0f;
	status->HandPhysics.ThrowAngularVelocity.z = 0.0f;
	status->HandPhysics.HandPos = HandPoint;
	status->HandPhysics.HandAngles.x = 0.0f;
	status->HandPhysics.HandAngles.y = 0.0f;
	status->HandPhysics.HandAngles.z = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
	return 0;
}

int PlayerActionState::SubStateFinishDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformSayText(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GGlobal::Global.AddPlayerTextMessage(-1, arguments.GetAtPosition(0)->Text);
	Timer = GameInfo.ConvertRealWorldSecondsToGameTicks(PLAYER_ACTION_SAY_TEXT_SECONDS);
	return 0;
}

int PlayerActionState::SubStateFinishSayText(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return --Timer != 0 ? 2 : 0;
}

int PlayerActionState::SubStateInitiateGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateFinishGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL && creature->GetPlayer() != NULL)
	{
		GLeashStatus* leash = creature->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
		leash->SetType((LEASH_TYPE)arguments.GetAtPosition(1)->IntValue, creature->GetPlayer());
	}
	return 0;
}

int PlayerActionState::SubStateFinishSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateFinishAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* thing = arguments.GetAtPosition(1)->Thing;
	KeepHandOverObject(thing);
	if (Timer <= 0)
	{
		MapCoords handCoords(HandPoint);
		if (handCoords.GetDistance(thing->GetInteractPos()) < PLAYER_ACTION_LEASH_ATTACH_DISTANCE)
		{
			return 0;
		}
	}
	else
	{
		Timer--;
	}
	return 2;
}

int PlayerActionState::SubStateInitiateSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		creature->mind->RespondToPlayerFeedback(-1.0f);
	}
	Timer = GameInfo.ConvertRealWorldSecondsToGameTicks(GAME_FLOAT_RAND(663, 2.0f) + 3.0f);
	return 0;
}

int PlayerActionState::SubStateFinishSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	return --Timer != 0 ? 2 : 0;
}

int PlayerActionState::SubStateInitiateStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		creature->mind->RespondToPlayerFeedback(1.0f);
	}
	Timer = GameInfo.ConvertRealWorldSecondsToGameTicks(GAME_FLOAT_RAND(696, 2.0f) + 3.0f);
	return 0;
}

int PlayerActionState::SubStateFinishStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	return --Timer != 0 ? 2 : 0;
}

int PlayerActionState::SubStateInitiateCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	ComputerPlayer->ConsiderTeachingCreatureSpell((MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue);
	SpellTarget = arguments.GetAtPosition(0)->Thing;
	return 0;
}

int PlayerActionState::SubStateFinishCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	if (--Timer == 0)
	{
		return 0;
	}
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	return 2;
}

int PlayerActionState::SubStateInitiateCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	ComputerPlayer->ConsiderTeachingCreatureSpell((MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue);
	return 0;
}

int PlayerActionState::SubStateFinishCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return --Timer != 0 ? 2 : 0;
}

int PlayerActionState::SubStatePerformCloseDownCurrentSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateFinishRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateFinishLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	HandPointBeforeGesture = HandPoint;
	MAGIC_TYPE   magicType = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	GESTURE_TYPE gesture = GetGesture(magicType, arguments.GetAtPosition(1)->IntValue);
	GestureProgress = 0.0f;
	LHPoint point;
	GetGesturePoint(gesture, 0.0f, &point);
	HandPoint = point;
	return 0;
}

int PlayerActionState::SubStatePerformMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	MAGIC_TYPE   magicType = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	GESTURE_TYPE gesture = GetGesture(magicType, arguments.GetAtPosition(1)->IntValue);
	GestureProgress += 1.0f / (AnimatedGestures::RelativeTotalDistance(gesture) * GestureSpeedScale);
	if (GestureProgress >= 1.0f)
	{
		GestureProgress = 1.0f;
	}
	float progress = GestureProgress;
	if (progress >= 1.0f)
	{
		return 0;
	}
	LHPoint point;
	GetGesturePoint(gesture, progress, &point);
	HandPoint = point;
	return 2;
}

int PlayerActionState::SubStateInitiateWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer = GameInfo.ConvertRealWorldSecondsToGameTicks(arguments.GetAtPosition(0)->FloatValue);
	return 0;
}

int PlayerActionState::SubStatePerformWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return --Timer != 0 ? 2 : 0;
}

int PlayerActionState::SubStateInitiateDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	Object* object = dynamic_cast<Object*>(arguments.GetAtPosition(0)->Thing);
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyInterfaceObjectToHandObject(object, &data);
	return 0;
}

int PlayerActionState::SubStateFinishDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStatePerformForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		KeepHandOverObject(creature);
		if (creature->mind->agenda.CommandState.Commanded)
		{
			return 2;
		}
	}
	return 0;
}

int PlayerActionState::SubStateFinishForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature*        creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	CREATURE_DESIRES desire = (CREATURE_DESIRES)arguments.GetAtPosition(1)->IntValue;
	float            seconds = arguments.GetAtPosition(2)->FloatValue;
	creature->FinishActionUnsuccessfully("computer playing forcing dominant desire", 1, 1);
	creature->mind->SetCheatDominantDesire(desire, seconds, 0);
	Timer = 0;
	return 0;
}

int PlayerActionState::SubStatePerformForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return 0;
}

int PlayerActionState::SubStateInitiateWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer = 0;
	return 0;
}

int PlayerActionState::SubStatePerformWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer++;
	if (Timer > (int)(GameInfo.NumGameTicksPerSecond() * PLAYER_ACTION_MAX_WAIT_SECONDS))
	{
		strcpy(Description, "Waited too long");
		return 1;
	}
	LHPoint point = arguments.GetAtPosition(0)->Thing->GetInteractPos().ConvertToLHPoint();
	float   distance = (point - arguments.GetAtPosition(1)->PointValue).GetNorme();
	if (distance < arguments.GetAtPosition(1)->FloatValue)
	{
		return 0;
	}
	return 2;
}

int PlayerActionState::SubStatePerformWaitForSpellToWearOff(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL && creature->ReceiveSpell->IsAnySpellActive())
	{
		return 2;
	}
	return 0;
}

int PlayerActionState::SubStatePerformCreateFoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_FOOD);
}

int PlayerActionState::SubStatePerformCreateWoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_WOOD);
}

int PlayerActionState::SubStateInitiateMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	SpellIcon* icon = dynamic_cast<SpellIcon*>(arguments.GetAtPosition(1)->Thing);
	Timer = 0;
	return icon->GetWorshipSite() == NULL;
}

int PlayerActionState::SubStateFinishMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(arguments.GetAtPosition(1)->Thing);
	if (icon == NULL)
	{
		return 1;
	}
	if (icon->GetChantNeededForSpellSeed() > 0.0f)
	{
		Timer++;
		if ((float)(Timer / GameInfo.NumGameTicksPerSecond()) > PLAYER_ACTION_MAX_CHANT_SECONDS)
		{
			return 1;
		}
		return 2;
	}
	return 0;
}

float PlayerActionState::EstimateTimeForPickUp(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeForMoveToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint point = arguments.GetAtPosition(0)->PointValue;
	float   distance = (HandPoint - point).GetNorme();
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), point);
	float distance = (HandPoint - point).GetNorme();
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return EstimateTimeForMoveToObject(arguments);
}

float PlayerActionState::EstimateTimeForMoveNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint point = arguments.GetAtPosition(0)->PointValue;
	float   distance = (HandPoint - point).GetNorme() - PLAYER_ACTION_NEAR_DISTANCE;
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), point);
	float distance = (HandPoint - point).GetNorme() - PLAYER_ACTION_NEAR_DISTANCE;
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForThrowObjectAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeGiveObjectToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeForWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return arguments.GetAtPosition(0)->FloatValue;
}

float PlayerActionState::EstimateTimeForGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_TIME_GESTURE;
}

float PlayerActionState::EstimateTimeVeryShort(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_TIME_VERY_SHORT;
}
