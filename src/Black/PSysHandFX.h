#ifndef BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H
#define BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum TRIBE_TYPE */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "GJBaseUtils.h"  /* For class GJDoubleLinkList */
#include "HandGlowType.h" /* For enum HAND_GLOW_TYPE */
#include "PSysBase.h"     /* For struct PSysBase */

// Forward Declares

class Base;
struct HandFX;
class LH3DCreature;
class LH3DGJAnimVolFX;
struct LH3DMaterial;
struct LH3DMesh;
class LH3DObject;
struct LH3DTexture;
struct LHMatrix;
struct LHPoint;
class PowerSpinRunner;

#define HAND_GLOW_COUNT 4

class HandGlow
{
public:
	float            Power; /* 0x0 */
	float            Scale;
	float            Angle;
	LH3DObject*      Object; /* 0xc */
	LH3DGJAnimVolFX* VolFX;

	// Static methods

	static HandGlow* Create() { return NEW(62) HandGlow(); }

	// Constructors

	// BW1W120 0068e070 BW1M119 01416210
	HandGlow();

	// Destructor

	// BW1W120 0068e0f0 BW1M119 01416150
	~HandGlow();

	// Non-virtual methods

	// BW1W120 0068e120 BW1M119 01415fa0
	void DrawAt(const LHMatrix& matrix, float scale);
	// BW1W120 0068e200 BW1M119 01415f70
	void SetScale(float scale);
	// BW1W120 0068e1f0 BW1M119 inlined
	void SetPower(float power);
	// BW1W120 0068e210 BW1M119 inlined
	float GetPower();
	// BW1W120 0068e220 BW1M119 inlined
	float GetScale();
};
static_assert(sizeof(HandGlow) == 0x14, "Data type is of wrong size");

struct HandGlows
{
	HandGlow* Glows[HAND_GLOW_COUNT];

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	HandGlows()
	{
		for (int glow = 0; glow < HAND_GLOW_COUNT; glow++)
		{
			Glows[glow] = NULL;
		}
	}

	// Destructor

	// BW1W120 inlined BW1M119 inlined
	~HandGlows() { StopAll(); }

	// BW1W120 0068e230 BW1M119 01415f00
	static HandGlows* Create();
	// BW1W120 0068e260 BW1M119 01415e00
	void Release();
	// BW1W120 0068e340 BW1M119 01415af0
	void SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time);
	// BW1W120 0068e3a0 BW1M119 01415a60
	void GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power);
	// BW1W120 0068e3f0 BW1M119 01415990
	bool IsAnyActive();
	// BW1W120 0068e430 BW1M119 01415510
	void Draw(LH3DCreature* creature);
	// BW1W120 0068e300 BW1M119 01415cd0
	void Start(HAND_GLOW_TYPE type);
	// BW1W120 0068e2d0 BW1M119 inlined
	void Stop(HAND_GLOW_TYPE type);
	// BW1W120 0068e2a0 BW1M119 inlined
	void StopAll();
};
static_assert(sizeof(HandGlows) == 0x10, "Data type is of wrong size");

class PSysHandFX
{
public:
	// Static methods

	// BW1W120 0068c9d0 BW1M119 01417a90
	static HandFX* CreateHandFX();
	// BW1W120 0068def0 BW1M119 014166a0
	static void CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& pos, unsigned long colour);
	// BW1W120 0068de90 BW1M119 01416770
	static float GetPUPulseDuration();
	// BW1W120 0068dea0 BW1M119 014167c0
	static float GetPUPulseDelay();

	// BW1W120 purecall BW1M119 purecall
	virtual void RemoveAllPermBands() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void DoRemoveFromHandVisual() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void AddSpellToHandVisuals(bool pulse) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void SetPULevel(int level, bool pulse) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void DrawHandFX() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual uint32_t GetPULevel() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void StartTribalPowerRing(TRIBE_TYPE tribe) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void StopTribalPowerRing() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void Release() = 0;
};

class PHandFX : public PSysHandFX
{
public:
	class Band : public PSysBase
	{
	public:
		Band*         Previous; /* 0x14 */
		Band*         Next;
		LH3DObject*   Object; /* 0x1c */
		float         Angle;
		float         Age;
		float         StartDelay;
		float         Duration;
		uint8_t       StartAlpha; /* 0x30 */
		uint8_t       EndAlpha;
		unsigned long StartColour; /* 0x34 */
		unsigned long EndColour;
		bool          Permanent; /* 0x3c */
		long          Index;     /* 0x40 */
		bool          Finished;
		bool          Active;
		bool          FadeOut;

		// Constructors

		// BW1W120 0068ca30 BW1M119 014178a0
		Band(LH3DMesh* mesh, long index, float start_delay, bool permanent, float duration, uint8_t start_alpha,
		     uint8_t end_alpha, bool fade_out, unsigned long start_colour, unsigned long end_colour);

		// Destructor

		// BW1W120 0068cac0 BW1M119 014177e0
		virtual ~Band();

		// Non-virtual methods

		// BW1W120 0068d6d0 BW1M119 01416b50
		void Draw(PHandFX* hand_fx, float time, const LHMatrix& matrix);
	};

	LH3DMesh*              Mesh; /* 0x4 */
	PowerSpinRunner*       TribalPowerRing;
	float                  BandRadius;
	float                  BandHeight;
	float                  BandThickness;
	float                  BandRadiusStep;
	float                  BandHeightStep;
	uint8_t                ChargeEndAlphaMin; /* 0x20 */
	uint8_t                ChargeStartAlphaMin;
	uint8_t                ChargeEndAlphaMax;
	uint8_t                ChargeStartAlphaMax;
	float                  ChargeDurationMin; /* 0x24 */
	float                  ChargeDurationMax;
	float                  ChargeIntervalMax;
	float                  ChargeIntervalMin;
	uint8_t                TempEndAlpha; /* 0x34 */
	uint8_t                TempStartAlpha;
	uint8_t                PermEndAlpha;
	uint8_t                PermStartAlpha;
	float                  BandDuration; /* 0x38 */
	float                  PermBandSpacing;
	float                  PermBandFade;
	GJDoubleLinkList<Band> PermBands; /* 0x44 */
	GJDoubleLinkList<Band> Bands;     /* 0x4c */
	float                  ChargeLevel;
	float                  ChargeRate;
	float                  ChargeFloor;
	uint8_t                ChargeBandCount;
	LH3DTexture*           Texture; /* 0x64 */
	LH3DMaterial*          Material;
	float                  ChargeTime; /* 0x6c */
	bool                   WasCharging;
	bool                   Charging;

	// Override methods

	// BW1W120 0068d060 BW1M119 014174a0
	virtual void RemoveAllPermBands();
	// BW1W120 0068ce90 BW1M119 01417500
	virtual void DoRemoveFromHandVisual();
	// BW1W120 0068de20 BW1M119 01416800
	virtual void AddSpellToHandVisuals(bool pulse);
	// BW1W120 0068dda0 BW1M119 01416960
	virtual void SetPULevel(int level, bool pulse);
	// BW1W120 0068dd60 BW1M119 0101e350
	virtual void DrawHandFX();
	// BW1W120 0068ccb0 BW1M119 01417640
	virtual uint32_t GetPULevel();
	// BW1W120 0068df20 BW1M119 01416510
	virtual void StartTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068dfa0 BW1M119 01416480
	virtual void StopTribalPowerRing();
	// BW1W120 0068dfc0 BW1M119 01416310
	virtual void ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068ca10 BW1M119 014179e0
	virtual void Release();

	// Constructors

	// BW1W120 0068cb10 BW1M119 01417680
	PHandFX();

	// Destructor

	// BW1W120 0068cbc0 BW1M119 inlined
	~PHandFX();

	// Non-virtual methods

	// BW1W120 0068d0c0 BW1M119 0107cc90
	void Draw(float time);
	// BW1W120 0068cc70 BW1M119 inlined
	void LoadMesh();
	// BW1W120 0068ccc0 BW1M119 inlined
	void AddPermBand(float start_delay);
	// BW1W120 0068cd30 BW1M119 inlined
	void AddTempBand(float start_delay);
	// BW1W120 0068cda0 BW1M119 inlined
	void AddChargeBand(float charge);
	// BW1W120 0068d000 BW1M119 inlined
	void RemovePermBand();
};
static_assert(sizeof(PHandFX) == 0x74, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H */
