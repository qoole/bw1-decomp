struct PropertyList;

#include "Persistent.h"

#include <sstream> /* For std::stringstream */
#include <string>  /* For std::string */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "JPSysInterface.h" /* For class GJPSysInterface */
#include "PSysFileData.h"   /* For class PSysFileData */

Persistent::Persistent(PersistentOwner* owner)
{
	Name = NEW(33) std::string;
	{
		std::stringstream stream(std::ios::in | std::ios::out);
		stream << this;
		*Name = stream.str();
	}
	Owner = owner;
	if (owner != NULL)
	{
		owner->Objects.AddToEnd(this);
	}
}

void Persistent::VirtualFunc() {}

void Persistent::OnLoaded() {}

Persistent::~Persistent()
{
	delete Name;
}

bool32_t PersistentOwner::IsNameUsed(const char* name)
{
	bool32_t found = false;
	for (LHLinkedNode<Persistent*>* node = Objects.head.Get(); node != NULL && !found; node = node->next.Get())
	{
		if (*node->payload->Name == name)
		{
			found = true;
		}
	}
	return found;
}

const char* Persistent::GetName()
{
	return Name->c_str();
}

void Persistent::SetName(const char* name)
{
	*Name = name;
}

static inline long GetPosition(LHLinkedList<Persistent*>& list, Persistent* value)
{
	long position = 0;
	for (LHLinkedNode<Persistent*>* node = list.head.Get(); node != NULL; node = node->next.Get())
	{
		if (node->payload == value)
		{
			return position;
		}
		position++;
	}
	return -1;
}

void Persistent::GetSaveID(Persistent* value, long* file_id, long* index)
{
	if (value == NULL)
	{
		*file_id = 0;
		*index = 0;
		return;
	}
	PSysFileData* file_data = dynamic_cast<PSysFileData*>(value);
	if (file_data != NULL)
	{
		*index = -1;
		*file_id = file_data->ParticleType;
		return;
	}
	PSysFileData* owner_data = dynamic_cast<PSysFileData*>(value->Owner);
	*index = GetPosition(owner_data->Objects, value);
	*file_id = owner_data->ParticleType;
}

Persistent* Persistent::GetFromSaveID(long file_id, long index)
{
	Persistent* result = NULL;
	if (file_id != 0)
	{
		PSysFileData* file_data = GJPSysInterface::GetOrCreatePSysFileData((PARTICLE_TYPE)file_id);
		result = file_data;
		if (index != -1)
		{
			result = file_data->Objects.GetAtPosition(index);
		}
	}
	return result;
}
