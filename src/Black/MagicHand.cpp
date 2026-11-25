#include "MagicHand.h"

#include "FireEffect.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Object.h"

GMagicHand::GMagicHand()
{
	Clear();
}

GMagicHand::~GMagicHand() {}

void GMagicHand::Clear()
{
	NumObjects = 0;
	for (int i = 0; i < MAGIC_HAND_MAX_OBJECTS; i++)
	{
		Objects[i] = NULL;
	}
}

void GMagicHand::DrawContents() const
{
	Object* object = GetObjectFromHand();
	if (object != NULL && object->IsAvailable())
	{
		object->DrawInHand(GGame::g_game->MyInterface()->GetStatus());
	}
}

bool32_t GMagicHand::AddToHand(Object* object, GInterfaceStatus* status)
{
	if (NumObjects < MAGIC_HAND_MAX_OBJECTS)
	{
		Objects[NumObjects] = object;
		NumObjects++;
		object->Pos.SetX(status->GetHandPos().x);
		object->Pos.SetZ(status->GetHandPos().z);
		object->Pos.SetAltitude(0.0f);
		object->Flags |= GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
		object->SetPlayer(status->GetPlayer());
		return true;
	}
	return false;
}

Object* GMagicHand::GetObjectFromHand() const
{
	if (NumObjects > 0)
	{
		return Objects[NumObjects - 1];
	}
	return NULL;
}

Object* GMagicHand::RemoveFromHand(GInterfaceStatus* status)
{
	if (NumObjects > 0)
	{
		NumObjects--;
		Object* object = Objects[NumObjects];
		object->Flags &= ~GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
		object->InterfaceSetOutMagicHand(status);
		if (object->GetFireEffect() != NULL)
		{
			object->GetFireEffect()->SetOutMagicHand();
		}
		return object;
	}
	return NULL;
}

bool32_t GMagicHand::RemoveFromHand(Object* object, GInterfaceStatus* status)
{
	for (int i = 0; i < NumObjects; i++)
	{
		if (object == Objects[i])
		{
			for (; i < NumObjects - 1; i++)
			{
				Objects[i] = Objects[i + 1];
			}
			NumObjects--;
			object->Flags &= ~GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
			object->InterfaceSetOutMagicHand(status);
			if (object->GetFireEffect() != NULL)
			{
				object->GetFireEffect()->SetOutMagicHand();
			}
			return true;
		}
	}
	return false;
}

bool32_t GMagicHand::Validate(GInterfaceStatus* status)
{
	for (int i = 0; i < NumObjects; i++)
	{
		Object* object = Objects[i];
		if (!object->IsInteractable())
		{
			RemoveFromHand(object, status);
			Validate(status);
			return true;
		}
	}
	return false;
}

bool32_t GMagicHand::Process(GInterfaceStatus* status)
{
	bool32_t result = false;
	for (int i = 0; i < NumObjects; i++)
	{
		Object* object = Objects[i];
		if (object != NULL)
		{
			LHPoint    handPos = status->GetHandPos();
			MapCoords& pos = object->Pos;
			pos.SetX(handPos.x);
			pos.SetZ(handPos.z);
			pos.SetAltitude(0.0f);
			pos.altitude += handPos.y - LH3DIsland::GetAltitude(handPos);
			if (object->ProcessInHand() != 1 || object->IsAvailable() != true)
			{
				result |= Validate(status);
			}
		}
	}
	return result;
}

void GMagicHand::CleanUpForSerialisation()
{
	for (int i = NumObjects; i < MAGIC_HAND_MAX_OBJECTS; i++)
	{
		Objects[i] = NULL;
	}
}

bool32_t GMagicHand::Save(GameOSFile& file)
{
	CleanUpForSerialisation();
	WRITE_SAFE(file, NumObjects);
	file.WritePtrArray((GameThing**)Objects, MAGIC_HAND_MAX_OBJECTS);
	return true;
}

bool32_t GMagicHand::Load(GameOSFile& file)
{
	file.ReadSafe(NumObjects);
	file.ReadPtrArray((GameThing**)Objects);
	return true;
}
