#include "JCMisc.h"

#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "Intro.h"
#include "PlayerSymbol.h"
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

extern long g_flip_tattoo;
extern long g_rotate_tattoo;

FlyingObjects FlyingObjects::g_list[FLYING_OBJECTS_LIST_SIZE];
bool32_t      Intro::HandAnimFinished;
#ifdef VERSION_BW1WCI
PetitNavire* PetitNavire::Current;
AndyEye*     AndyEye::Current;
#endif

uint32_t* CompressTattoo::Create(Creature* creature)
{
	int      symbolCount = 0;
	uint32_t usedSymbols = 0;
	for (int i = 0; i < GTATTOO_SLOT_COUNT; i++)
	{
		TattooInfo& info = creature->Tattoos[i];
		if (info.Slot < 8 && PlayerSymbol::CompressData[info.Type] != NULL)
		{
			if (!(usedSymbols & (1 << info.Type)))
			{
				symbolCount++;
				usedSymbols |= 1 << info.Type;
			}
		}
	}
	long            size = symbolCount * COMPRESS_TATTOO_SYMBOL_SIZE + sizeof(CompressTattoo);
	CompressTattoo* tattoo = (CompressTattoo*)LH3DMem::Alloc(size);
	tattoo->Size = size;
	tattoo->SymbolCount = symbolCount;
	tattoo->SlotMask = 0;
	unsigned char* dest = (unsigned char*)tattoo + sizeof(CompressTattoo);
	uint32_t       typeOffsets[PLAYER_SYMBOL_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	usedSymbols = 0;
	for (int slot = 0; slot < GTATTOO_SLOT_COUNT; slot++)
	{
		TattooInfo& info = creature->Tattoos[slot];
		if (info.Slot < 8 && PlayerSymbol::CompressData[info.Type] != NULL)
		{
			tattoo->SlotMask |= 1 << slot;
			if (!(usedSymbols & (1 << info.Type)))
			{
				uint32_t offset = dest - (unsigned char*)tattoo;
				tattoo->Offsets[slot] = offset;
				typeOffsets[info.Type] = offset;
				tattoo->Compress(dest, PlayerSymbol::CompressData[info.Type]);
				dest += COMPRESS_TATTOO_SYMBOL_SIZE;
			}
			else
			{
				tattoo->Offsets[slot] = typeOffsets[info.Type];
			}
			usedSymbols |= 1 << info.Type;
		}
	}
	return (uint32_t*)tattoo;
}

void CompressTattoo::Compress(unsigned char* dest, unsigned char* source)
{
	if (dest && source)
	{
		for (int i = 0; i < COMPRESS_TATTOO_SYMBOL_SIZE; i++)
		{
			*dest++ = (source[1] & 0xf0) | (source[0] >> 4);
			source += 2;
		}
	}
}

void PlayerSymbol::CloseOnce()
{
	if (SymbolTexture)
	{
		SymbolTexture->Release();
		SymbolTexture = NULL;
	}
	if (TattooTexture)
	{
		TattooTexture->Release();
		TattooTexture = NULL;
	}
	if (ComputerSymbolTexture)
	{
		ComputerSymbolTexture->Release();
		ComputerSymbolTexture = NULL;
	}
}

void PlayerSymbol::Close() {}

void PlayerSymbol::GetCompressData(unsigned char* data, long symbol)
{
	unsigned char* source = CompressData[symbol];
	if (source)
	{
		for (int i = 0; i < 0x800; i++)
		{
			*data++ = (source[1] & 0xf0) | (source[0] >> 4);
			source += 2;
		}
	}
}

void PlayerSymbol::UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data)
{
	long offset = ((block & ~3) * 64 + (block & 3)) * 64;
	for (int row = 0; row < 64; row++)
	{
		for (int column = 0; column < 64; column++)
		{
			uint16_t nibble;
			if (column & 1)
			{
				nibble = *data >> 4;
				data++;
			}
			else
			{
				nibble = *data & 0xf;
			}
			((uint16_t*)surface->Surface)[offset + column] = (nibble << 12) | (nibble << 8) | (nibble << 4) | nibble;
		}
		offset += 256;
	}
}

void GTattoo::Draw(long flip, long rotate, LH3DTexture* skin, float x, float y, float scale, long player,
                   TattooInfo* info, int index, unsigned char* data)
{
	if (info && index <= GTATTOO_SLOT_COUNT - 1 && index >= 0 && player <= GTATTOO_PLAYER_COUNT - 1 && player >= 0)
	{
		if (!data)
		{
			data = Tattoos[player * GTATTOO_SLOT_COUNT + index];
		}
		g_flip_tattoo = flip;
		g_rotate_tattoo = rotate;
		LH3DColor color(info->Red, info->Green, info->Blue, LH3D_COLOR_OPAQUE);
		skin->DrawPlayerSymbol(data, &color, x, y, scale);
	}
}

void BuildMipMap(unsigned char* data)
{
	long           size = 64;
	long           half = 32;
	unsigned char* level = data;
	do
	{
		unsigned char* next = level + size * size;
		for (long y = 0; y < half; y++)
		{
			for (long x = 0; x < half; x++)
			{
				long source = y * 2 * size + x * 2;
				next[y * half + x] =
					(level[source] + level[source + 1] + level[source + size] + level[source + size + 1]) / 4;
			}
		}
		level = next;
		size = size / 2;
		half = half / 2;
	} while (half >= 4);
}

void GTattoo::AddCompressTattoo(long player, long slot, unsigned char* data)
{
	unsigned char** row = &Tattoos[player * GTATTOO_SLOT_COUNT];
	if (!row[slot])
	{
		row[slot] = (unsigned char*)LH3DMem::Alloc(0x1550);
	}
	unsigned char* texture = row[slot];
	for (int y = 0; y < 64; y++)
	{
		for (int x = 0; x < 64; x++)
		{
			uint16_t nibble;
			if (x & 1)
			{
				nibble = *data >> 4;
				data++;
			}
			else
			{
				nibble = *data & 0xf;
			}
			*texture++ = nibble;
		}
	}
	BuildMipMap(row[slot]);
}
