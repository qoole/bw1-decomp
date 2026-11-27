#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "OOSDebug.h"

#include <stdlib.h> /* For free, malloc, realloc */
#include <string.h> /* For memcpy, memset, strncpy */

#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h> /* For class LHSPrintf */

#include "MapCoordsMeters.h"           /* For MetresPerMapCell */
#include "CreatureAttitudeConstants.h" /* For AttitudeFeedbackDecay */
#include "Base.h"                      /* For class Base */
#include "Landscape.h"                 /* For class GLandscape */
#include "Villager.h"                  /* For class Villager */

static float spare;
static float UnusedValue;

LHLinkedList<OOSDebug*> OOSDebug::Registered;
LHLinkedList<OOSDebug*> OOSDebug::Active;
char*                   OOSDebug::Buffer;
unsigned long           OOSDebug::BufferSize;
unsigned long           OOSDebug::MaxBufferSize;

OOSDebug::OOSDebug(char* object)
{
	Object = object;
	Entries = NULL;
	Data = NULL;
	Registered.Add(this);
}

OOSDebug::~OOSDebug()
{
	Object = NULL;
	if (Entries != NULL)
	{
		delete Entries;
		Entries = NULL;
	}
	Registered.Remove(this);
	if (Registered.count == 0)
	{
		free(Buffer);
		Buffer = NULL;
	}
}

__int64 OOSDebug::GetChecksum()
{
	__int64 checksum = 0;
	for (int i = 0; i < NumEntries; i++)
	{
		for (int j = 1; Entries[j].Size >= 1; j++)
			checksum += (char)(Object + (Entries[j].Offset << 3));
	}
	return checksum;
}

bool OOSDebug::IsActive()
{
	return Active.IsThisInList(this) == true;
}

void OOSDebug::AddData(uint16_t offset, uint16_t size, char* name)
{
	OOSDebugEntry* entry = NEW(90) OOSDebugEntry;
	entry->Offset = offset;
	entry->Size = size;
	strncpy(entry->Name, name, sizeof(entry->Name) - 1);
	entry->Name[sizeof(entry->Name) - 1] = '\0';
	entry->IsPointer = false;
	entry->Address = NULL;
	entry->PointerType = OOS_DEBUG_POINTER_TYPE_NONE;
	NewEntries.Add(entry);
}

void OOSDebug::AddPointer(uint16_t offset, char* name, char* address, OOS_DEBUG_POINTER_TYPE type)
{
	OOSDebugEntry* entry = NEW(105) OOSDebugEntry;
	entry->Offset = offset;
	strncpy(entry->Name, LHSPrintf("Ptr:%s", name), sizeof(entry->Name) - 1);
	entry->Name[sizeof(entry->Name) - 1] = '\0';
	entry->IsPointer = true;
	entry->Address = address;
	entry->PointerType = type;
	switch (type)
	{
	case OOS_DEBUG_POINTER_TYPE_INDEX:
		entry->Size = sizeof(int);
		break;
	case OOS_DEBUG_POINTER_TYPE_CHANGED:
		entry->Size = sizeof(bool);
		break;
	}
	NewEntries.Add(entry);
}

void OOSDebug::AddArray(uint16_t offset, uint16_t size, uint16_t count, char* name) {}

void OOSDebug::Finalise()
{
	Entries = NEW(146) OOSDebugEntry[NewEntries.count];
	Size = 0;
	int index = 0;
	for (LHLinkedNode<OOSDebugEntry*>* node = NewEntries.GetStart(); node != NULL; node = node->next.Get())
	{
		Entries[index] = *node->payload;
		Size += node->payload->Size;
		index++;
	}
	NumEntries = NewEntries.count;
	AllocateBuffer();
	NewEntries.DeleteAll();
}

void OOSDebug::AllocateBuffer()
{
	int                      size = 0;
	LHLinkedNode<OOSDebug*>* node;
	for (node = Registered.GetStart(); node != NULL; node = node->next.Get())
		size += node->payload->Size;
	MaxBufferSize = size + size / 9 + 16;
	if (Buffer == NULL)
		Buffer = (char*)malloc(MaxBufferSize);
	else
		Buffer = (char*)realloc(Buffer, MaxBufferSize);
	memset(Buffer, 0, MaxBufferSize);
	BufferSize = 0;
	char* data = Buffer;
	int   offset = 0;
	for (node = Registered.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Data = data;
		data += node->payload->Size;
		BufferSize += node->payload->Size;
		OOSDebugEntry* entry = node->payload->Entries;
		for (int i = 0; i < node->payload->NumEntries; i++)
		{
			entry->BufferOffset = offset;
			offset += entry->Size;
			entry++;
		}
	}
}

void OOSDebug::UpdateAll()
{
	if (Buffer != NULL)
	{
		for (LHLinkedNode<OOSDebug*>* node = Registered.GetStart(); node != NULL; node = node->next.Get())
			node->payload->Update();
	}
}

OOSDebug* OOSDebug::FindFromBufferOffset(unsigned long offset)
{
	for (LHLinkedNode<OOSDebug*>* node = Registered.GetStart(); node != NULL; node = node->next.Get())
	{
		for (int i = 0; i < node->payload->NumEntries; i++)
		{
			OOSDebugEntry* entry = &node->payload->Entries[i];
			if (entry->BufferOffset <= offset && entry->BufferOffset + entry->Size > offset)
				return node->payload;
		}
	}
	return NULL;
}

void OOSDebug::Update()
{
	if (Data == NULL)
		return;
	char* data = Data;
	for (int i = 0; i < NumEntries; i++)
	{
		OOSDebugEntry* entry = &Entries[i];
		entry->BufferOffset = data - Buffer;
		switch (entry->IsPointer)
		{
		case true:
			switch (entry->PointerType)
			{
			case OOS_DEBUG_POINTER_TYPE_BASE: {
				Base* base = *(Base**)(Object + entry->Offset);
				*(int*)data = base != NULL ? base->GetIndexOffset() : -1;
				data += sizeof(int);
				break;
			}
			case OOS_DEBUG_POINTER_TYPE_CHANGED: {
				char* address = Object + entry->Offset;
				bool  changed = address != entry[i].Address;
				*(bool*)data = changed;
				data += sizeof(bool);
				if (changed)
					entry[i].Address = address;
				break;
			}
			case OOS_DEBUG_POINTER_TYPE_INDEX: {
				Base* base = *(Base**)(Object + entry->Offset);
				*(int*)data = base != NULL ? base->GetIndexOffset() : -1;
				data += sizeof(int);
				break;
			}
			}
			break;
		case false:
			memcpy(data, Object + entry->Offset, entry->Size);
			data += entry->Size;
			break;
		}
	}
}

unsigned long OOSDebug::GetOverallChecksum()
{
	unsigned long checksum = 0;
	char          index = 0;
	for (unsigned long i = 0; i < BufferSize; i++)
		checksum += Buffer[i] * (++index | 0x10);
	return checksum;
}

void OOSDebug::Dump() {}

void OOSDebugData::Allocate(const unsigned long& size, const char* data)
{
	Size = size;
	Data = (char*)malloc(Size);
}
