#ifndef BW1_DECOMP_OOS_DEBUG_INCLUDED_H
#define BW1_DECOMP_OOS_DEBUG_INCLUDED_H

#include <stdint.h> /* For uint16_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */

enum OOS_DEBUG_POINTER_TYPE
{
	OOS_DEBUG_POINTER_TYPE_NONE = -1,
	OOS_DEBUG_POINTER_TYPE_INDEX = 0,
	OOS_DEBUG_POINTER_TYPE_CHANGED = 1,
	OOS_DEBUG_POINTER_TYPE_BASE = 2,
};

struct OOSDebugEntry
{
	uint16_t               Offset;
	uint16_t               Size;
	char                   Name[30];
	uint32_t               BufferOffset;
	bool                   IsPointer;
	char*                  Address;
	OOS_DEBUG_POINTER_TYPE PointerType;
};

struct OOSDebugData
{
	char*         Data;
	unsigned long Size;

	// BW1W120 0063c330 BW1M119 null
	void Allocate(const unsigned long& size, const char* data);
};

class OOSDebug
{
public:
	LHLinkedList<OOSDebugEntry*> NewEntries;
	char*                        Object;
	uint32_t                     field_0xc;
	OOSDebugEntry*               Entries;
	int                          NumEntries;
	int                          Size;
	char*                        Data;

	// BW1W120 00d443b8 BW1M119 null
	static LHLinkedList<OOSDebug*> Registered;
	// BW1W120 00d443a8 BW1M119 null
	static LHLinkedList<OOSDebug*> Active;
	// BW1W120 00d443c4 BW1M119 01a1ea7c
	static char* Buffer;
	// BW1W120 00d443c8 BW1M119 01a1ea78
	static unsigned long BufferSize;
	// BW1W120 00d443cc BW1M119 null
	static unsigned long MaxBufferSize;

	// BW1W120 0063bcc0 BW1M119 null
	OOSDebug(char* object);
	// BW1W120 0063bd20 BW1M119 null
	~OOSDebug();

	// BW1W120 0063bdb0 BW1M119 null
	__int64 GetChecksum();
	// BW1W120 0063be20 BW1M119 null
	bool IsActive();
	// BW1W120 0063be50 BW1M119 null
	void AddData(uint16_t offset, uint16_t size, char* name);
	// BW1W120 0063bed0 BW1M119 null
	void AddPointer(uint16_t offset, char* name, char* address, OOS_DEBUG_POINTER_TYPE type);
	// BW1W120 0063bf80 BW1M119 null
	void AddArray(uint16_t offset, uint16_t size, uint16_t count, char* name);
	// BW1W120 0063bf90 BW1M119 null
	void Finalise();
	// BW1W120 0063c1c0 BW1M119 null
	void Update();

	// BW1W120 0063c050 BW1M119 null
	static void AllocateBuffer();
	// BW1W120 0063c130 BW1M119 null
	static void UpdateAll();
	// BW1W120 0063c160 BW1M119 null
	static OOSDebug* FindFromBufferOffset(unsigned long offset);
	// BW1W120 0063c2e0 BW1M119 01117050
	static unsigned long GetOverallChecksum();
	// BW1W120 0063c320 BW1M119 null
	static void Dump();
};

#endif /* BW1_DECOMP_OOS_DEBUG_INCLUDED_H */
