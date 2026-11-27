#ifndef BW1_DECOMP_MAGIC_FOREST_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_FOREST_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "MagicInfo.h" /* For struct GMagicInfo */

// Forward Declares

class Base;
class GameThing;
class Object;
class Spell;
struct MapCoords;

class GMagicForestInfo : public GMagicInfo
{
public:
	uint32_t MaxTrees;
	uint32_t field_0x5c;
	float    GrowAmount;
	float    DecayAmount;
	float    WoodValueMultiplier;

	// Override methods

	// BW1W120 005fae80 BW1M119 013b4950
	virtual bool32_t CanCast(const MapCoords& coords, GameThing* caster) const;
	// BW1W120 0042d8e0 BW1M119 013b4900
	virtual bool32_t CanCast(Object* object, GameThing* caster) const { return 0; }
	// BW1W120 005fad90 BW1M119 013b4b10
	virtual Spell* AllocSpell(GameThing* caster) const;

	// Static methods
	// BW1W120 005fadf0 BW1M119 013b4a10
	static bool32_t IsClearForForestSpell(const MapCoords& coords);

	// Non-virtual methods

	// Out of line: LoadBinary at 0042d860, Load at 0042d800.
	INFO_DATA_BLOCK(MaxTrees, WoodValueMultiplier)
	INFO_DERIVED_LOADERS(11, "MagicForestInfo.h", GMagicInfo)
};
static_assert(sizeof(GMagicForestInfo) == 0x6c, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_FOREST_INFO_INCLUDED_H */
