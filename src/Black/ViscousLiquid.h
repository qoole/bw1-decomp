#ifndef BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H
#define BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

// Forward Declares

class GameOSFile;
struct LH3DMaterial;
struct LH3DMesh;
struct LH3DPrimitive;
struct LHMatrix;
class LH3DObject;
class Object;

struct FragVertex
{
	LHPoint Position; /* 0x0 */
	float   U;
	float   V;

	// Constructors

	// BW1W120 0076d970 BW1M119 011c39b8 (LHCombined Release)
	FragVertex();
};

struct FragTriangle
{
	int        Group; /* 0x0 */
	FragVertex vertices[0x3];
	int        Neighbours[0x3]; /* 0x40 */
	int        field_0x4c;
	int        Level; /* 0x50 */
	int        LevelMax;

	// Non-virtual methods

	// BW1W120 007f7710 BW1M119 null
	void Split(FragTriangle* pieces);
	// BW1W120 007f8a20 BW1M119 null
	int CountVerticesNearLine(LHPoint* line_start, LHPoint* line_direction, float radius);
};

struct FragPrimitive
{
	LH3DPrimitive* Lh3dPrimitive; /* 0x0 */
	int            TriangleCount;
	int            SubmeshIndex;
	int            PrimitiveIndex;
	FragTriangle*  triangle; /* 0x10 */

	// Constructors

	// BW1W120 007f72b0 BW1M119 null
	FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, int submesh_index, int primitive_index);

	// Destructors

	// BW1W120 007f7950 BW1M119 null
	~FragPrimitive();

	// BW1W120 007f8970 BW1M119 null
	FragPrimitive(FragTriangle* triangles, long triangle_count, LH3DMaterial* material, long submesh_index,
	              long primitive_index);
	// BW1W120 0076d7a0 BW1M119 01165fa0
	FragPrimitive(GameOSFile& file, LH3DMesh* mesh);

	// Non-virtual methods

	// BW1W120 0076d980 BW1M119 01165c50
	void WriteToFile(GameOSFile& file);
	// BW1W120 007f8740 BW1M119 null
	void FixAttachedEdges();
	// BW1W120 0076dae0 BW1M119 01165a70
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076e2d0 BW1M119 011646b0
	int Impact(LHPoint* pos, LHPoint* velocity, float radius, FragPrimitive** fragments, Object* object);
};

struct FragMesh
{
	Object*         LastHitter;
	int             count;
	int             field_0x8;
	FragPrimitive** primitives;
	uint32_t        Color;
	uint32_t        Specular;
	float           FractionRemaining;
	int             SnowLevel;
	uint32_t        field_0x20;
	uint32_t        field_0x24;

	// Constructors

	// BW1W120 007f6f00 BW1M119 010fddf0 (LHCombined Release)
	FragMesh(LH3DObject* object);
	// BW1W120 0076d520 BW1M119 01166590
	FragMesh(GameOSFile& file, LH3DMesh* mesh);

	// Destructors

	// BW1W120 007f70e0 BW1M119 0110fa40 (LHCombined Release)
	~FragMesh();

	// Non-virtual methods

	// BW1W120 007f6ee0 BW1M119 null
	void SetToZero();
	// BW1W120 007f70e0 BW1M119 0110fa40 (LHCombined Release)
	void _dt();
	// BW1W120 0076d4c0 BW1M119 01166790
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076d680 BW1M119 011663a0
	void WriteToFile(GameOSFile& file);
	// BW1W120 007f7960 BW1M119 010c1510 (LHCombined Release)
	void Draw(LHMatrix* matrix, LHPoint& pos);
	// BW1W120 007f7d40 BW1M119 01162ea0
	void Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object);
	// BW1W120 007f7230 BW1M119 010ffb80 (LHCombined Release)
	float WorkOutFractionRemaining();
	// BW1W120 007f7e30 BW1M119 null
	void MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts);
	// BW1W120 0076dc30 BW1M119 01165010
	void SplitUnconnectedGroups(bool split, Object* object, LHPoint& pos);
};

#endif /* BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H */
