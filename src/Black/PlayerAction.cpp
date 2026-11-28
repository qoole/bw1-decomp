#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strcpy */

#include "PlayerComputer.h"

#include "Game.h"
#include "MapCoords.h"
#include "GameOSFile.h"

PlayerActionState::PlayerActionState(GComputerPlayer* computer_player, uint32_t player_number, float hand_speed)
	: GameThingWithPos(MapCoords((unsigned short)0x80, (unsigned short)0x80))
{
	ComputerPlayer = computer_player;
	PlayerNumber = player_number;
	HandSpeed = hand_speed;
	field_0x48 = true;
	field_0x88 = false;
	strcpy(Description, "Undefined");
	strcpy(FailureText, "Undefined");
	SetToZero();
	Clear();
}

void PlayerActionState::SetToZero()
{
	NeedPreSubAction = false;
	PreSubActionInserted = false;
	SubActionPart = 0;
	StartTurn = 0;
	EstimatedTime = 0.0f;
	Timer = 0;
	HandPoint.x = HandPoint.y = HandPoint.z = 0.0f;
	TargetPoint.x = TargetPoint.y = TargetPoint.z = 0.0f;
	field_0x70 = 0;
	SpellTarget = NULL;
	GestureProgress = 0.0f;
	HandPointBeforeGesture.x = HandPointBeforeGesture.y = HandPointBeforeGesture.z = 0.0f;
}

void PlayerActionState::ToBeDeleted(int delete_now)
{
	SubActions.DeleteAll();
	GameThingWithPos::ToBeDeleted(delete_now);
}

void PlayerActionState::AddSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments)
{
	PlayerSubAction* action = NEW(152) PlayerSubAction(type, arguments);
	SubActions.AddToEnd(action);
}

void PlayerActionState::CodeCommonToClearAndClearMap()
{
	field_0x88 = false;
	SubActions.DeleteAll();
	NeedPreSubAction = true;
	PreSubActionInserted = false;
	SubActionPart = 0;
	StartTurn = 0;
	Timer = 0;
	SpellTarget = NULL;
	strcpy(Description, "Undefined");
	strcpy(FailureText, "Undefined");
}

void PlayerActionState::Clear()
{
	CodeCommonToClearAndClearMap();
	if (GetPlayer())
	{
		DropObjectInHand();
	}
}

void PlayerActionState::OnClearMap()
{
	CodeCommonToClearAndClearMap();
}

bool PlayerActionState::CheckForDeletedObjectsInAgenda()
{
	for (LHLinkedNode<PlayerSubAction*>* action = SubActions.GetStart(); action != NULL; action = action->next.Get())
	{
		for (LHLinkedNode<PlayerSubActionArgument*>* argument = action->payload->Arguments.GetStart(); argument != NULL;
		     argument = argument->next.Get())
		{
			if (argument->payload->Type == PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING)
			{
				GameThingWithPos* thing = argument->payload->Thing;
				if (thing == NULL || (thing->Flags & GAME_THING_FLAG_UNAVAILABLE))
				{
					Clear();
					return false;
				}
				dynamic_cast<GameThingWithPos*>(thing);
			}
		}
	}
	return true;
}

bool32_t PlayerActionState::IsBusy()
{
	return SubActions.count > 0;
}

GPlayer* PlayerActionState::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
}

bool32_t PlayerActionState::ValidateSetup(bool32_t valid, char* failure_text)
{
	if (!valid)
	{
		strcpy(FailureText, failure_text);
	}
	return valid;
}

PlayerSubAction::PlayerSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments)
{
	Type = type;
	for (LHLinkedNode<PlayerSubActionArgument*>* node = arguments->GetStart(); node != NULL; node = node->next.Get())
	{
		Arguments.AddToEnd(node->payload);
	}
	arguments->RemoveAll();
	delete arguments;
}

PlayerSubAction::~PlayerSubAction()
{
	Arguments.DeleteAll();
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::NullList()
{
	return NEW(466) LHLinkedList<PlayerSubActionArgument*>;
}

PlayerSubActionArgument::PlayerSubActionArgument(GameThingWithPos* thing)
{
	SetToZero();
	Thing = thing;
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING;
}

PlayerSubActionArgument::PlayerSubActionArgument(int value)
{
	SetToZero();
	IntValue = value;
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_INT;
}

PlayerSubActionArgument::PlayerSubActionArgument(float value)
{
	SetToZero();
	FloatValue = value;
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT;
}

void PlayerSubActionArgument::SetToZero()
{
	Thing = NULL;
	field_0x60 = NULL;
}

PlayerSubActionArgument::PlayerSubActionArgument(const LHPoint& point)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT;
	PointValue = point;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(432) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToEnd(first);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(439) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToEnd(first);
	list->AddToEnd(second);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second,
                                                                            PlayerSubActionArgument* third)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(447) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToEnd(first);
	list->AddToEnd(second);
	list->AddToEnd(third);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second,
                                                                            PlayerSubActionArgument* third,
                                                                            PlayerSubActionArgument* fourth)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(456) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToEnd(first);
	list->AddToEnd(second);
	list->AddToEnd(third);
	list->AddToEnd(fourth);
	return list;
}

bool32_t PlayerSubAction::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Type);
		file.WriteSafe(Arguments);
		return true;
	}
	return false;
}

bool32_t PlayerSubAction::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Type);
		file.ReadSafe(Arguments);
		return true;
	}
	return false;
}

bool32_t PlayerSubActionArgument::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Type);
		file.WritePtr(Thing);
		uint32_t length = sizeof(Text);
		if (GameOSFile::WriteEnabled)
		{
			file.WriteIt(length);
			for (uint32_t i = 0; i < length; ++i)
			{
				file.WriteIt(Text[i]);
				if (!GameOSFile::WriteEnabled)
				{
					break;
				}
			}
		}
		file.WriteIt(IntValue);
		file.WritePtr(field_0x60);
		file.WriteIt(FloatValue);
		file.WriteIt(PointValue);
		return true;
	}
	return false;
}

bool32_t PlayerSubActionArgument::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Type);
		file.ReadPtr((GameThing**)&Thing);
		if (GameOSFile::ReadEnabled)
		{
			uint32_t length;
			file.ReadIt(length);
			for (uint32_t i = 0; i < length; ++i)
			{
				file.ReadIt(Text[i]);
			}
		}
		file.ReadIt(IntValue);
		file.ReadPtr(&field_0x60);
		file.ReadIt(FloatValue);
		file.ReadIt(PointValue);
		return true;
	}
	return false;
}

void PlayerActionState::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t PlayerActionState::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr(ComputerPlayer);
		file.WriteSafe(SubActions);
		file.WriteIt(NeedPreSubAction);
		file.WriteIt(PreSubActionInserted);
		file.WriteIt(SubActionPart);
		file.WriteIt(StartTurn);
		file.WriteIt(EstimatedTime);
		file.WriteIt(Timer);
		file.WriteIt(field_0x48);
		file.WriteIt(PlayerNumber);
		file.WriteIt(HandPoint);
		file.WriteIt(TargetPoint);
		file.WriteIt(HandSpeed);
		file.WritePtr(SpellTarget);
		file.WriteIt(GestureProgress);
		file.WriteIt(HandPointBeforeGesture);
		return true;
	}
	return false;
}

bool32_t PlayerActionState::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadPtr((GameThing**)&ComputerPlayer);
		file.ReadSafe(SubActions);
		file.ReadIt(NeedPreSubAction);
		file.ReadIt(PreSubActionInserted);
		file.ReadIt(SubActionPart);
		file.ReadIt(StartTurn);
		file.ReadIt(EstimatedTime);
		file.ReadIt(Timer);
		file.ReadIt(field_0x48);
		file.ReadIt(PlayerNumber);
		file.ReadIt(HandPoint);
		file.ReadIt(TargetPoint);
		file.ReadIt(HandSpeed);
		file.ReadPtr((GameThing**)&SpellTarget);
		file.ReadIt(GestureProgress);
		file.ReadIt(HandPointBeforeGesture);
		return true;
	}
	return false;
}
