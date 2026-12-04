#ifndef BW1_DECOMP_P_SYS_GEOM_INCLUDED_H
#define BW1_DECOMP_P_SYS_GEOM_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "FuncT.h"       /* For struct FuncT */
#include "GJBaseUtils.h" /* For class GJVector */

// Forward Declares

class GJMesh;
struct LH3DColor;
struct LHMatrix;
struct UVCoord;

// BW1W120 006858f0 BW1M119 0140cae0
void CreateSurfaceRevolution(GJMesh* mesh, long num_u, long num_v, const FuncT& func, bool fade_alphas,
                             float alpha_fade_in, float alpha_fade_out, bool use_colour, const LH3DColor& colour);
// BW1W120 00686980 BW1M119 0140bb70
void SplitTrianglesByLandscapeTriangles(const LHMatrix& matrix, GJMesh* mesh);
// BW1W120 00685f00 BW1M119 inlined
void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v);

class TestDisk : public FuncT
{
public:
	// Override methods

	// BW1W120 00685860 BW1M119 0140d050
	virtual void Eval(float t, float* radius, float* height) const;
};

class TestFunnel : public FuncT
{
public:
	// Override methods

	// BW1W120 006868e0 BW1M119 0140d1c0
	virtual void Eval(float t, float* radius, float* height) const;
};

class TestFunnelParab : public FuncT
{
public:
	// Override methods

	// BW1W120 00686910 BW1M119 0140d090
	virtual void Eval(float t, float* radius, float* height) const;
};

class TestFunnelSpout : public FuncT
{
public:
	// Override methods

	// BW1W120 00686940 BW1M119 0140d0f0
	virtual void Eval(float t, float* radius, float* height) const;
};

#endif /* BW1_DECOMP_P_SYS_GEOM_INCLUDED_H */
