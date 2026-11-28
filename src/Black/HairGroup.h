#ifndef BW1_DECOMP_HAIR_GROUP_INCLUDED_H
#define BW1_DECOMP_HAIR_GROUP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

// Forward Declares

struct LH3DHair;
struct MeshIntersect;
struct LH3DMaterial;
struct LH3DMesh;
class LHFile;

class HairGroup
{
public:
	bool32_t      Active; /* 0x0 */
	int           HairCount;
	int           field_0x8[0x3];
	int           field_0x14[0x3];
	int           field_0x20[0x3];
	float         field_0x2c[0x3];
	float         field_0x38[0x3];
	float         field_0x44[0x3];
	float         field_0x50[0x3];
	int           PointsPerHair;
	int           field_0x60;
	float         Blend;
	float         Height;
	int           Axis;
	LH3DMesh*     Mesh;
	LH3DHair*     hairs;
	LH3DMaterial* Material;

	// Non-virtual methods

	// BW1W120 00847010 BW1M119 inlined
	float BlendFloat(const float* values) const
	{
		if (Blend < 0.0f)
		{
			float t = -Blend;
			return (1.0f - t) * values[0] + t * values[1];
		}
		float t = 1.0f - Blend;
		return (1.0f - t) * values[2] + t * values[0];
	}
	// BW1W120 00847710 BW1M119 inlined
	int BlendInt(const int* values) const
	{
		if (Blend < 0.0f)
		{
			float t = -Blend;
			return (int)((1.0f - t) * values[0] + t * values[1]);
		}
		float t = 1.0f - Blend;
		return (int)((1.0f - t) * values[2] + t * values[0]);
	}
	// BW1W120 00847c90 BW1M119 inlined
	void Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material);
	// BW1W120 00847ce0 BW1M119 inlined
	void Draw();
	// BW1W120 00847a40 BW1M119 inlined
	void AddHair(const MeshIntersect* source);
	// BW1W120 00847b50 BW1M119 01040650 (LHCombined Release)
	void DeleteHair(int index);
	// BW1W120 00847d20 BW1M119 inlined
	void ReallocPoints();
	// BW1W120 00847d80 BW1M119 inlined
	void SetField60(int value);
	// BW1W120 00847d90 BW1M119 inlined
	void SetPointsPerHair(int count);
	// BW1W120 00847db0 BW1M119 inlined
	void SetParamC(float value);
	// BW1W120 00847e00 BW1M119 inlined
	void SetParamD(float value);
	// BW1W120 00847e50 BW1M119 inlined
	void SetParamA(float value);
	// BW1W120 00847ea0 BW1M119 inlined
	void SetParamB(float value);
	// BW1W120 00847ef0 BW1M119 inlined
	void SetColourA(float value);
	// BW1W120 00847f60 BW1M119 inlined
	void SetColourB(float value);
	// BW1W120 00847fd0 BW1M119 inlined
	void SetColourC(float value);
	// BW1W120 008479e0 BW1M119 01040980 (LHCombined Release)
	void Init(int param_1);
	// BW1W120 00848180 BW1M119 01138420 (LHCombined Release)
	void ReadBinary(LHFile* param_1);
	// BW1W120 00848040 BW1M119 011399c0 (LHCombined Release)
	void WriteBinary(LHFile* file);
};

#endif /* BW1_DECOMP_HAIR_GROUP_INCLUDED_H */
