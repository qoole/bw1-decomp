#ifndef BW1_DECOMP_LH3D_WAY_INCLUDED_H
#define BW1_DECOMP_LH3D_WAY_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

class LH3DWay
{
public:
	struct Running
	{
		uint32_t Segment;
		uint8_t  field_0x4[0x200];
		float    Fraction;
		LH3DWay* way;

		// Constructors

		// BW1W120 00843ed0 BW1M119 010d2c70 (LHCombined Release)
		Running(LH3DWay* way);

		// Non-virtual methods

		// BW1W120 00844280 BW1M119 010d2480 (LHCombined Release)
		void GetPosAtTime(long time, LHPoint* point);
	};

	struct Segment
	{
		LHPoint In;
		LHPoint Out;
	};

	struct Curve
	{
		LHPoint Start;
		LHPoint StartTangent;
		LHPoint EndTangent;
		LHPoint End;

		// Constructors

		// BW1W120 00843750
		Curve(LHPoint start, LHPoint start_tangent, LHPoint end_tangent, LHPoint end);
	};

	uint16_t Size; /* 0x0 */
	uint8_t  Type;
	uint8_t  field_0x3;
	int32_t  NumPoints;
	float    field_0x8;
	float    field_0xc;
	int32_t  NumFrames; /* 0x10 */
	LHPoint* Points;
	Segment* Segments;
	float*   field_0x1c;
	float*   Speeds; /* 0x20 */

	// BW1W120 00ef6554 BW1M119 01342384 (LHCombined Release)
	static LH3DColor g_color;

	// Static methods

	// BW1W120 00842e70 BW1M119 010d4160 (LHCombined Release)
	static LH3DWay* Create(long num_points);

	// Non-virtual methods

	// BW1W120 00842f30 BW1M119 010d4090 (LHCombined Release)
	void SetPointIndexed(long index, LHPoint* point);
	// BW1W120 00843050 BW1M119 010d3b40 (LHCombined Release)
	void FinishSetup();

	// BW1W120 00842f10 BW1M119 010d4100 (LHCombined Release)
	void Release();
	// BW1W120 00842f60
	void GetDirection(long index, LHPoint* direction);
	// BW1W120 00843370
	float GetSegmentLength(long index);
	// BW1W120 00843480
	void AllocTangents();
	// BW1W120 00843740
	Segment* GetSegment(long index);
	// BW1W120 00843500 BW1M119 010d35c0 (LHCombined Release)
	void Draw();
	// BW1W120 00844570 BW1M119 010d2200 (LHCombined Release)
	void AdjustPtr();
	// BW1W120 008439c0 BW1M119 010d3100 (LHCombined Release)
	void GetPosAtSegment(long segment, float t, LHPoint* point);
};

#endif /* BW1_DECOMP_LH3D_WAY_INCLUDED_H */
