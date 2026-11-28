#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include "LH3DColor.h"        /* For struct LH3DColor */
#include "LHMatrix.h"         /* For struct LHMatrix */
#include "LHPoint.h"          /* For struct LHPoint */
#include "LH3DOrientSprite.h" /* For struct LH3DOrientSprite */

// Forward Declares

struct LH3DMaterial;
class LH3DObject;
struct LH3DSubMesh;

struct GlowInfo
{
	int      Size;     /* 0x0 */
	int      Type;     /* 0x4 */
	LHPoint  Colour;   /* 0x8 */
	LHPoint  Position; /* 0x14 */
	uint8_t  field_0x20[0x18];
	LHMatrix Matrix; /* 0x38 */
	float    Depth;  /* 0x68 */
	uint32_t Flags;  /* 0x6c */
	float    Angle;  /* 0x70 */
	uint8_t  field_0x74[0x4c];
	float    Intensity; /* 0xc0 */
};

class GlowManager
{
public:
	// Constructors/Destructor

	// BW1W120 0083d750
	GlowManager();
	// BW1W120 0083d7b0
	~GlowManager();

	// Non-virtual methods

	// BW1W120 0083d7d0
	void Load(char* path);
	// BW1W120 0083d8d0
	void Draw(LH3DObject* object, float scale, bool draw_cones);
	// BW1W120 0083d820 BW1M119 inlined
	int ColourChannel(float value);
	// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
	void DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size);
	// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
	void DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
	                   float end_radius, unsigned long colour);

	// Member variables

	LH3DColor*        Colours;     /* 0x0 */
	LHPoint*          Points;      /* 0x4 */
	long*             Indices;     /* 0x8 */
	float*            UVs;         /* 0xc */
	int               VertexCount; /* 0x10 */
	int               IndexCount;  /* 0x14 */
	LH3DOrientSprite* Sprite;      /* 0x18 */
	int               GlowCount;   /* 0x1c */
	void*             GlowData;    /* 0x20 */
	float             GlowTime;    /* 0x24 */
};

class AEChurchLight
{
public:
	// Constructors/Destructor

	// BW1W120 0083d740
	AEChurchLight();
	// BW1W120 0083c8d0 BW1M119 01544c10
	~AEChurchLight();

	// Non-virtual methods

	// BW1W120 0083ce80
	void Build(LHMatrix* matrix, LH3DSubMesh* submesh, unsigned long colour, LHPoint position, float radius);
	// BW1W120 0083ce00
	int AddUniqueEdge(unsigned char* seen, int* edges, int count, int a, int b);
	// BW1W120 0083d380
	void MirrorVertices(float height);
	// BW1W120 0083d3c0
	void SetSphere(float radius, LHPoint* centre);
	// BW1W120 0083d4b0 BW1M119 015444d0
	void DrawLight();

	// Member variables

	int           field_0x0;    /* 0x0 */
	LHPoint       Centre;       /* 0x4 */
	float         Radius;       /* 0x10 */
	LH3DMaterial* Material;     /* 0x14 */
	int           QuadsPerDraw; /* 0x18 */
	LH3DColor*    Colours;      /* 0x1c */
	LHPoint*      Vertices;     /* 0x20 */
	long*         Indices;      /* 0x24 */
	float*        UVs;          /* 0x28 */
	int           VertexCount;  /* 0x2c */
	int           field_0x30;   /* 0x30 */
	int           PairCount;    /* 0x34 */
};

class VolLightManager
{
public:
	// Non-virtual methods

	// BW1W120 0083d520
	void Init(LH3DObject* object, float scale);

	// Member variables

	int            LightCount; /* 0x0 */
	AEChurchLight* Lights;     /* 0x4 */
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
