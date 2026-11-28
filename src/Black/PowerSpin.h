#ifndef BW1_DECOMP_POWER_SPIN_INCLUDED_H
#define BW1_DECOMP_POWER_SPIN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include "DrawingObject.h" /* For struct DrawingObject */

#define POWER_SPIN_TEXT_LENGTH    66
#define POWER_SPIN_POSITION_COUNT 64

struct PowerSpinPos
{
	LHPoint Pos; /* 0x0 */
	LHPoint Direction;
	float   Size; /* 0x18 */
	float   Angle;
	int     Alpha; /* 0x20 */
};
static_assert(sizeof(PowerSpinPos) == 0x24, "Data type is of wrong size");

class PowerSpin : public DrawingObject
{
public:
	wchar_t      Text[POWER_SPIN_TEXT_LENGTH]; /* 0x4 */
	int          TextLength;                   /* 0x88 */
	int          AxisX;
	int          AxisY; /* 0x90 */
	float        Spacing;
	int          Head; /* 0x98 */
	int          Count;
	float        Timer; /* 0xa0 */
	PowerSpinPos Positions[POWER_SPIN_POSITION_COUNT];
	LH3DColor    Colour; /* 0x9a4 */
	LHPoint      Position;

	// BW1W120 0066fcb0 BW1M119 01127140
	virtual void Init(wchar_t* text, const LHPoint& pos, const LHPoint& direction, float size, float angle, int alpha);
	// BW1W120 0066fd80 BW1M119 01127000
	virtual PowerSpin* Update(const LHPoint& pos, const LHPoint& direction, float size, float angle, int alpha,
	                          float time);
	// BW1W120 0066fe80 BW1M119 011268e0
	virtual void Draw();
};

class PowerSpinRunner : public PowerSpin
{
public:
	PowerSpinRunner* Next; /* 0x9b4 */
	float            Time;
	bool             FollowHand; /* 0x9bc */
	LHPoint          StartPos;   /* 0x9c0 */

	// BW1W120 00d4de74 BW1M119 null
	static PowerSpinRunner* First;

	// BW1W120 0066f800 BW1M119 011277f0
	PowerSpinRunner();

	// BW1W120 0066f890 BW1M119 01127260
	virtual PowerSpinRunner* Update(LHMatrix matrix, float time);
	// BW1W120 0066f840 BW1M119 01127720
	virtual ~PowerSpinRunner();
	// BW1W120 0066f790 BW1M119 011278d0
	virtual void Init(wchar_t* text, const LHPoint& pos);

	// BW1W120 0066f730 BW1M119 01127980
	static PowerSpinRunner* Create(wchar_t* text, const LHPoint& pos, const LH3DColor& colour, bool follow_hand);
};
static_assert(sizeof(PowerSpinRunner) == 0x9cc, "Data type is of wrong size");

#endif /* BW1_DECOMP_POWER_SPIN_INCLUDED_H */
