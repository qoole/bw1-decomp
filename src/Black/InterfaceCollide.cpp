#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "InterfaceCollide.h"

#include "ColourConstants.h" /* For White */

#include "Game.h"
#include "Interface.h"
#include "Object.h"

void GInterfaceCollide::SetObject(Object* new_object, float distance)
{
	if (new_object != NULL && new_object->IsInteractable() == 1)
	{
		object = new_object;
		ObjectDistance = distance;
	}
	else
	{
		object = NULL;
		ObjectDistance = FLT_MAX;
	}
}

void GInterfaceCollide::Validate()
{
	Object* obj = object;
	if (obj != NULL && (dynamic_cast<Object*>(obj) == NULL || !obj->IsInteractable()))
	{
		SetObject(NULL, FLT_MAX);
	}
}

bool32_t GInterface::SendBubbleCollision(Bubble* bubble, float distance)
{
	if (flags.LockFlags == 0)
	{
		if (Collide.BubbleDistance > distance)
		{
			Collide.bubble = bubble;
			Collide.BubbleDistance = distance;
		}
		else
		{
			return false;
		}
	}
	return true;
}

void GInterfaceFlags::SetApplyLock()
{
	if (LockFlags == 0)
	{
		ApplyLock = 1;
		field_0xc = GGame::g_game->data.GetGameTurn();
	}
}
