#include "GameTimeConstants.h"
#include "InterfaceMessageBuffer.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "Creature3D.h"
#include "CreaturePhysical.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "WorshipSpellIcon.h"

GInterfaceMessageBuffer::~GInterfaceMessageBuffer()
{
	if (Messages != NULL)
	{
		delete[] Messages;
		Messages = NULL;
	}
}

bool GInterfaceMessageBuffer::Init(unsigned short size)
{
	if (Messages == NULL)
	{
		Messages = NEW(308) GInterfaceMessage[size];
		Capacity = size;
	}
	Count = 0;
	return Messages != NULL;
}

bool32_t GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position)
{
	if (Count < Capacity)
	{
		GInterfaceMessage* entry = &Messages[Count++];
		entry->Message = message;
		entry->Collide = *collide;
		entry->Position = *position;
		return true;
	}
	return false;
}

bool32_t GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide)
{
	if (Count < Capacity)
	{
		GInterfaceMessage* entry = &Messages[Count++];
		entry->Message = message;
		entry->Collide = *collide;
		return true;
	}
	return false;
}

bool32_t GInterface::ApplyUnlockProcess(Object* object, unsigned long unlock_value)
{
	GetStatus()->UnlockValue = unlock_value;
	if (object != NULL && object->IsInteractable())
	{
		return object->ApplyUnlockProcess(GetStatus());
	}
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::InteractWithMapCoordObject(Object* object)
{
	if (object != NULL && object->IsInteractable() && object->InterfaceValidToInteractAsMapCoordsObject(GetStatus()))
	{
		return object->InterfaceInteractAsMapCoordsObject(GetStatus());
	}
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::FightApplyToObject(Object* object, unsigned long action)
{
	if (object != NULL && object->IsInteractable())
	{
		Creature* creature = GetPlayer()->creature.operator->();
		if (creature != NULL)
		{
			creature->physical->Creature3d->AddToFightQueue(action, false);
			return true;
		}
	}
	return false;
}

bool32_t GInterface::EndFightToObject(unsigned long time)
{
	GetPlayer()->creature->physical->Creature3d->ValidateFightEvent(time);
	return true;
}

bool32_t GInterface::FightSelectToObject(Object* object, unsigned long action)
{
	if (object != NULL && object->IsInteractable())
	{
		Creature* creature = GetPlayer()->creature.operator->();
		if (creature != NULL)
		{
			creature->physical->Creature3d->AddToFightQueue(action, true);
			return true;
		}
	}
	return false;
}

bool32_t GInterface::InterfaceRequestSpell(SPELL_SEED_TYPE type)
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpell(GetStatus(), type) == true)
	{
		return player->RequestSpell(GetStatus(), type);
	}
	return false;
}

bool32_t GInterface::InterfaceRequestSpellPrevious()
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpellPrevious(GetStatus()) == true)
	{
		return player->RequestSpellPrevious(GetStatus());
	}
	return false;
}

bool32_t GInterface::RequestPowerUp(WorshipSpellIcon* icon, POWER_UP_TYPE type)
{
	if (icon != NULL && icon->ValidForRequestSpellPowerUp(GetStatus(), type) == true)
	{
		return icon->RequestSpellPowerUp(GetStatus(), type);
	}
	return false;
}
