static float unused[2];

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>

#include "PSysBase.h"

#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>

struct PSysBlockPool
{
	struct Block
	{
		Block* Next;
	};

	enum
	{
		BLOCK_SIZE = 0x1ff0
	};

	Block*   Blocks; /* 0x0 */
	uint32_t Size;   /* 0x4 */
	Block*   Free;   /* 0x8 */

	PSysBlockPool();
	~PSysBlockPool();

	void SetSize(uint32_t size)
	{
		if (Free == NULL)
		{
			Size = size;
		}
	}

	void Grow()
	{
		if (Size != 0)
		{
			Block* block = (Block*)new char[BLOCK_SIZE + sizeof(Block)];
			block->Next = Blocks;
			Blocks = block;

			Block*   first = block + 1;
			uint32_t count = BLOCK_SIZE / Size;
			Block*   last = (Block*)((char*)first + (count - 1) * Size);
			for (Block* entry = first; entry < last; entry = (Block*)((char*)entry + Size))
			{
				entry->Next = (Block*)((char*)entry + Size);
			}
			last->Next = NULL;
			Free = first;
		}
	}

	void* Alloc()
	{
		if (Free == NULL)
		{
			Grow();
		}
		Block* entry = Free;
		Free = entry->Next;
		memset(entry, 0xCD, Size);
		return entry;
	}

	void Release(void* ptr)
	{
		((Block*)ptr)->Next = Free;
		Free = (Block*)ptr;
	}
};

struct PSysBase::StaticData
{
	PSysBlockPool Pools[5];

	StaticData();
};

void* PSysBase::operator new(size_t size, const char* file_name, uint32_t line)
{
	return operator new(size);
}

void* PSysBase::operator new[](size_t size)
{
	return NULL;
}

void PSysBase::operator delete(void* ptr, size_t size, const char* file_name, uint32_t line)
{
	operator delete(ptr, size);
}

void PSysBase::operator delete[](void* ptr) {}

PSysBase::StaticData PSysBase::Statics;

static float spare;

PSysBase::StaticData::StaticData()
{
	Pools[0].SetSize(0x20);
	Pools[1].SetSize(0x40);
	Pools[2].SetSize(0x80);
	Pools[3].SetSize(0x100);
	Pools[4].SetSize(0x200);
}

void* PSysBase::operator new(size_t size)
{
	if ((size >>= 5) == 0)
	{
		return Statics.Pools[0].Alloc();
	}
	if ((size >>= 1) == 0)
	{
		return Statics.Pools[1].Alloc();
	}
	if ((size >>= 1) == 0)
	{
		return Statics.Pools[2].Alloc();
	}
	if ((size >>= 1) == 0)
	{
		return Statics.Pools[3].Alloc();
	}
	if ((size >>= 1) == 0)
	{
		return Statics.Pools[4].Alloc();
	}
	return NULL;
}

void PSysBase::operator delete(void* ptr, size_t size)
{
	if ((size >>= 5) == 0)
	{
		Statics.Pools[0].Release(ptr);
	}
	else if ((size >>= 1) == 0)
	{
		Statics.Pools[1].Release(ptr);
	}
	else if ((size >>= 1) == 0)
	{
		Statics.Pools[2].Release(ptr);
	}
	else if ((size >>= 1) == 0)
	{
		Statics.Pools[3].Release(ptr);
	}
	else if ((size >>= 1) == 0)
	{
		Statics.Pools[4].Release(ptr);
	}
}

PSysBase::~PSysBase()
{
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}

PSysBlockPool::PSysBlockPool()
{
	Free = NULL;
	Blocks = NULL;
	Size = 0;
}

PSysBlockPool::~PSysBlockPool()
{
	for (Block* block = Blocks; block != NULL; block = block->Next)
	{
	}
}
