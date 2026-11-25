#include "JCGameBlock.h"

#include <string.h> /* For memcpy */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Map.h"

#define GAME_BLOCK_INITIAL_CAPACITY 10
#define GAME_BLOCK_CAPACITY_STEP    20

GameBlock  GameBlock::Default;
GameBlock* GameBlocks[LAND_BLOCKS_SIDE][LAND_BLOCKS_SIDE];

void GameBlock::Clear()
{
	Size = 0;
	LastInserted = NULL;
	LastRemoved = NULL;
}

GameBlock::GameBlock()
{
	Size = 0;
	Capacity = GAME_BLOCK_INITIAL_CAPACITY;
	Array = (Object**)LH3DMem::AllocClear(Capacity * sizeof(Object*));
	LastInserted = NULL;
	LastRemoved = NULL;
}

GameBlock::~GameBlock()
{
	if (Array != NULL)
	{
		LH3DMem::Free(Array);
		Array = NULL;
	}
	Size = 0;
	Capacity = 0;
	LastInserted = NULL;
	LastRemoved = NULL;
}

void GameBlock::Open()
{
	Default.Clear();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			GameBlocks[x][z] = NULL;
			int        index = LH3DIsland::GetIndex(x, z);
			LandBlock* block = index != 0 ? LH3DIsland::g_ptr_blocks[index] : NULL;
			if (block != NULL)
			{
				GameBlocks[x][z] = NEW(70) GameBlock;
			}
		}
	}
}

void GameBlock::Close()
{
	Default.Clear();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			if (GameBlocks[x][z] != NULL)
			{
				delete GameBlocks[x][z];
			}
			GameBlocks[x][z] = NULL;
		}
	}
}

void GameBlock::Insert(Object* obj, MapCell* cell)
{
	if (obj != NULL && cell != NULL)
	{
		int        x = cell->GetX() >> 4;
		int        z = cell->GetZ() >> 4;
		GameBlock* block =
			x < 0 || x > LAND_BLOCKS_SIDE - 1 || z < 0 || z > LAND_BLOCKS_SIDE - 1 ? NULL : GameBlocks[x][z];
		if (block == NULL)
		{
			Default.Insert(obj);
			return;
		}
		block->Insert(obj);
	}
}

void GameBlock::Remove(Object* obj, MapCell* cell)
{
	if (obj != NULL && cell != NULL)
	{
		int        x = cell->GetX() >> 4;
		int        z = cell->GetZ() >> 4;
		GameBlock* block =
			x < 0 || x > LAND_BLOCKS_SIDE - 1 || z < 0 || z > LAND_BLOCKS_SIDE - 1 ? NULL : GameBlocks[x][z];
		if (block == NULL)
		{
			Default.Remove(obj);
			return;
		}
		block->Remove(obj);
	}
}

void GameBlock::Insert(Object* obj)
{
	LastRemoved = NULL;
	if (LastInserted != obj)
	{
		if (Size == Capacity)
		{
			int      capacity = Capacity + GAME_BLOCK_CAPACITY_STEP;
			Object** array = (Object**)LH3DMem::AllocClear(capacity * sizeof(Object*));
			memcpy(array, Array, Capacity * sizeof(Object*));
			LH3DMem::Free(Array);
			Array = array;
			Capacity = capacity;
		}
		Array[Size] = obj;
		Size++;
		LastInserted = obj;
	}
}

inline int FindObject(GameBlock* block, Object* obj)
{
	for (int i = 0; i < block->Size; i++)
	{
		if (block->Array[i] == obj)
		{
			return i;
		}
	}
	return -1;
}

void GameBlock::Remove(Object* obj)
{
	LastInserted = NULL;
	if (LastRemoved != obj)
	{
		if (Size == 1)
		{
			Array[0] = NULL;
		}
		else
		{
			int index = -1;
			for (int i = 0; i < Size; i++)
			{
				if (Array[i] == obj)
				{
					index = i;
					break;
				}
			}
			int last = Size - 1;
			if (index != -1 && index != last)
			{
				Array[index] = Array[last];
			}
		}
		Size--;
		LastRemoved = obj;
	}
}

void GameBlock::Clean()
{
	Default.Clear();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			if (GameBlocks[x][z] != NULL)
			{
				GameBlocks[x][z]->Clear();
			}
		}
	}
}
