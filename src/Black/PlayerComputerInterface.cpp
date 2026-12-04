#include "PlayerComputer.h"

#include <string.h> /* For strncpy, _strnicmp */

#include "Game.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "ScriptMarker.h"

bool32_t GComputerPlayer::QueueAction(char* name, GameThing* object, GameThing* target)
{
	return GComputerPlayerQueue::Create(*this, name, object, target) != NULL;
}

bool GComputerPlayer::ForceAction(char* name, GameThing* object, GameThing* target, float value)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(name, 0);
	if (node != NULL)
	{
		if (_strnicmp(name, "DIRECT", 6) == 0)
		{
			node->RelevantObject = object;
			node->Argument.Thing = dynamic_cast<GameThingWithPos*>(target);
			if (node->CallPerformAction(this) == true)
			{
				ActionForced = true;
				return true;
			}
		}
		ScriptMarker* marker = dynamic_cast<ScriptMarker*>(target);
		if (marker != NULL)
		{
			return node->ForceAction(this, object, marker->Pos.GetLHPoint(), value);
		}
		return node->ForceAction(this, object, target, value);
	}
	return false;
}

bool CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, GameThing* target, float value)
{
	Intensity = value;
	RelevantObject = object;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			if (target == NULL)
			{
				CallProcessIntensity(player);
			}
			else
			{
				Children.GetHead()->RelevantObject = target;
				Children.GetHead()->RelevantChild = Children.GetHead();
				RelevantChild = Children.GetHead();
			}
		}
		else if (Parent != NULL)
		{
			Parent->RelevantObject = object;
			RelevantObject = target;
		}
	}
	else
	{
		CallProcessIntensity(player);
		if (RelevantChild == this)
		{
			return false;
		}
	}
	if (PerformDecidedAction(player) == true)
	{
		player->ActionForced = true;
		return true;
	}
	return false;
}

bool CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, LHPoint point, float value)
{
	Argument.PointValue = point;
	RelevantObject = object;
	Intensity = value;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			Children.GetHead()->Argument.PointValue = point;
			RelevantChild = Children.GetHead();
		}
	}
	else
	{
		CallProcessIntensity(player);
	}
	if (PerformDecidedAction(player) == true)
	{
		player->ActionForced = true;
		return true;
	}
	return false;
}

bool GComputerPlayer::SetPersonality(char* name, float value)
{
	bool          found = false;
	CPDesireNode* node;
	for (uint32_t count = 0; (node = DecisionPlayer->FindDesireNode(name, count)) != NULL; count++)
	{
		found = true;
		node->Personality = value;
	}
	return found;
}

bool GComputerPlayer::SetSuppression(char* name, float value)
{
	bool          found = false;
	uint32_t      count = 0;
	CPDesireNode* node;
	while ((node = DecisionPlayer->FindDesireNode(name, count)) != NULL)
	{
		node->Suppression = value;
		count++;
		found = true;
	}
	return found;
}

CPDesireNode* CPDecisionPlayer::FindDesireNode(char* name, uint32_t count)
{
	return CPDesireNode::FindDesireNode(name, count);
}

bool GComputerPlayer::SavePersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return DecisionPlayer->SaveNode(file);
}

bool GComputerPlayer::LoadPersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_READ_WRITE) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return DecisionPlayer->LoadNode(file);
}

GComputerPlayerQueue::GComputerPlayerQueue(char* action_name, GameThing* object, GameThing* target)
{
	strncpy(ActionName, action_name, sizeof(ActionName));
	Object = object;
	Target = target;
	Turn = GGame::g_game->data.GameTurn;
}

GComputerPlayerQueue::~GComputerPlayerQueue() {}

void GComputerPlayerQueue::Add(GComputerPlayer& player)
{
	player.Queue.AddToLast(this);
}

void GComputerPlayerQueue::Remove(GComputerPlayer& player)
{
	player.Queue.Remove(this);
}

GComputerPlayerQueue* GComputerPlayerQueue::Create(GComputerPlayer& player, char* action_name, GameThing* object,
                                                   GameThing* target)
{
	GComputerPlayerQueue* queue = NEW(358) GComputerPlayerQueue(action_name, object, target);
	if (queue != NULL)
	{
		queue->Add(player);
	}
	return queue;
}

void GComputerPlayerQueue::Destroy(GComputerPlayer& player)
{
	Remove(player);
}

bool GComputerPlayerQueue::ForceNext(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	if (queue != NULL)
	{
		bool forced = player.ForceAction(queue->ActionName, queue->Object, queue->Target, 1.0f);
		queue->Destroy(player);
		return forced;
	}
	return false;
}

bool32_t GComputerPlayerQueue::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteArray(ActionName, sizeof(ActionName));
		file.WritePtr(Object);
		file.WritePtr(Target);
		file.WriteIt(Turn);
		return true;
	}
	return false;
}

bool32_t GComputerPlayerQueue::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadArray(ActionName);
		file.ReadPtr(&Object);
		file.ReadPtr(&Target);
		file.ReadIt(Turn);
		return true;
	}
	return false;
}

bool32_t GComputerPlayer::DirectPerformPickupAndDropObject(CPDesireNode& node)
{
	Object*       object = dynamic_cast<Object*>(node.GetRelevantObject());
	ScriptMarker* marker = dynamic_cast<ScriptMarker*>(node.Argument.Thing);
	if (ValidateObject(object != NULL, "No Pickup object") && ValidateObject(marker != NULL, "No Drop Pos") &&
	    ActionPickupObject(object))
	{
		PlayerSubActionArgument* speed = NEW(457) PlayerSubActionArgument(HandSpeed);
		PlayerSubActionArgument* position = NEW(456) PlayerSubActionArgument(marker->Pos.GetLHPoint());
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
		                          PlayerSubActionArgument::CreateList(position, speed));
		return true;
	}
	return false;
}

float GComputerPlayer::GetAttitudeToPlayer(GPlayer* player)
{
	return Attitudes[player->GetPlayerNumber()]->Attitude;
}

void GComputerPlayer::SetAttitudeToPlayer(GPlayer* player, float attitude)
{
	Attitudes[player->GetPlayerNumber()]->Attitude = attitude;
}
