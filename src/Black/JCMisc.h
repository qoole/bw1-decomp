#ifndef BW1_DECOMP_JC_MISC_INCLUDED_H
#define BW1_DECOMP_JC_MISC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "TattooInfo.h" /* For struct TattooInfo */

#define FLYING_OBJECTS_LIST_SIZE      14
#define FLYING_OBJECTS_INDEX_HELD     1
#define FLYING_OBJECTS_INDEX_CREATURE 2
#define GTATTOO_PLAYER_COUNT          8
#define GTATTOO_SLOT_COUNT            8
#define COMPRESS_TATTOO_SYMBOL_SIZE   0x800

// Forward Declares

class Creature;
struct HBITMAP__;
struct LH3DTexture;

class GTattoo
{
public:
	// Static data

	// BW1W120 00d19b28
	static uint8_t* Tattoos[GTATTOO_PLAYER_COUNT * GTATTOO_SLOT_COUNT];

	// Static methods

	// BW1W120 005df570 BW1M119 01379b20
	static void AddCompressTattoo(long player, long slot, unsigned char* data);
	// BW1W120 005df310 BW1M119 0137a190
	static void Draw(long flip, long rotate, LH3DTexture* skin, float x, float y, float scale, long player,
	                 TattooInfo* info, int index, unsigned char* data);
};

class CompressTattoo
{
public:
	uint32_t Size;                        /* 0x0 */
	uint8_t  SymbolCount;                 /* 0x4 */
	uint8_t  SlotMask;                    /* 0x5 */
	uint8_t  field_0x6[0x2];              /* 0x6 */
	uint32_t Offsets[GTATTOO_SLOT_COUNT]; /* 0x8 */

	// Static methods

	// BW1W120 005de010 BW1M119 0137c530
	static uint32_t* Create(Creature* creature);

	// Non-virtual methods

	// BW1W120 005de1a0 BW1M119 inlined
	void Compress(unsigned char* dest, unsigned char* source);
};
static_assert(sizeof(CompressTattoo) == 0x28, "Data type is of wrong size");

struct FlyingObjects
{
	LHPoint Pos;    /* 0x0 */
	float   Radius; /* 0xc */

	// Static data

	// BW1W120 00d19a48 BW1M119 null
	static FlyingObjects g_list[FLYING_OBJECTS_LIST_SIZE];

	// Static methods

	// BW1W120 inlined BW1M119 01003700
	static FlyingObjects* Getg_list() { return g_list; }
	// BW1W120 005df1b0 BW1M119 0102d0b0
	static void Add(LHPoint* pos, long index, float radius);
};

// BW1W120 005df3a0 BW1M119 01379fa0
void BuildMipMap(unsigned char* data);

// BW1W120 005de490 BW1M119 0137bcd0
void LoadBMPSymbol(HBITMAP__* bitmap, uint8_t* symbol);

#endif /* BW1_DECOMP_JC_MISC_INCLUDED_H */
