#ifndef BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H
#define BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */

#include <chlasm/LHKeyBoard.h>                 /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/Prss.h> /* For class Prss */

#define LEVEL_OF_DETAIL_REGISTRY_UNITS 10000.0f

class LevelOfDetail : public Prss
{
public:
	float    StartLevelOfDetail;
	int      StartX;
	bool32_t Dragging;

	// BW1W120 inlined BW1M119 null
	LevelOfDetail() { Dragging = false; }

	// BW1W120 005e76c0 BW1M119 null
	static LevelOfDetail* Create(Prss* parent);

	// Override methods

	// BW1W120 005e7720 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 005e77a0 BW1M119 null
	virtual void Display();
	// BW1W120 005e7970 BW1M119 null
	virtual void PrssKey(LH_KEY key, uint16_t modifier);
	// BW1W120 005e7980 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);
};
static_assert(sizeof(LevelOfDetail) == 0x1c, "Data type is of wrong size");

#endif /* BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H */
