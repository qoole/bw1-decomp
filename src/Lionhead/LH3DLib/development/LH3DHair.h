#ifndef BW1_DECOMP_LH3D_HAIR_INCLUDED_H
#define BW1_DECOMP_LH3D_HAIR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "MeshIntersect.h" /* For struct MeshIntersect */
#include "LHPoint.h"       /* For struct LHPoint */

// Forward Declares

class HairGroup;
class LHFile;

#define LH3D_HAIR_FLAG_FIRST  0x1
#define LH3D_HAIR_FLAG_SECOND 0x2

struct LH3DHair
{
	float         Angles[3][3]; /* 0x0 */
	uint32_t      Flags;        /* 0x24 */
	uint32_t      field_0x28;
	uint32_t      field_0x2c;
	uint32_t      field_0x30;
	LHPoint*      Points;
	MeshIntersect intersect;
	HairGroup*    hair_group; /* 0x60 */

	// Constructors

	// BW1W120 00846680 BW1M119 inlined
	LH3DHair();
	// BW1W120 00845b90 BW1M119 011122d0
	~LH3DHair();

	// Non-virtual methods

	// BW1W120 008466b0 BW1M119 inlined
	uint32_t GetFirstFlag() const;
	// BW1W120 008466c0 BW1M119 inlined
	void ToggleFirstFlag();
	// BW1W120 008466d0 BW1M119 inlined
	void SetSecondFlag();
	// BW1W120 008466e0 BW1M119 inlined
	void ClearSecondFlag();
	// BW1W120 008466f0 BW1M119 inlined
	float BlendFloat(const float* values) const;
	// BW1W120 00846750 BW1M119 inlined
	void Init(const MeshIntersect* source, HairGroup* group);
	// BW1W120 00847770 BW1M119 inlined
	void SetFirstAngle(float angle);
	// BW1W120 008477d0 BW1M119 inlined
	void SetSecondAngle(float angle);
	// BW1W120 00847830 BW1M119 inlined
	void SetThirdAngle(float angle);
	// BW1W120 008467c0 BW1M119 inlined
	void Update(float time_step);
	// BW1W120 00847060 BW1M119 inlined
	void Draw();
	// BW1W120 00847960 BW1M119 inlined
	void WriteBinary(LHFile* file);
	// BW1W120 00847890 BW1M119 01040b30 (LHCombined Release)
	void ReadBinary(LHFile* file, int param_3, int point_count, HairGroup* group);
};

#endif /* BW1_DECOMP_LH3D_HAIR_INCLUDED_H */
