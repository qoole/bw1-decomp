#ifndef BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H
#define BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H

#define LAND_ALIGNEMENT_WINDOWS_LIT_AFTER_OLD_TIME 18.5
#define LAND_ALIGNEMENT_WINDOWS_LIT_BEFORE_TIME    3.0f
#define LAND_ALIGNEMENT_LIGHT_COLOUR_COUNT         3
#define LAND_ALIGNEMENT_LIGHT_FADE_COLOUR          0x808080
#define LAND_ALIGNEMENT_LIGHT_FADE_AMOUNT          70
#define LAND_ALIGNEMENT_BLEND_RANGE                256.0f
#define LAND_ALIGNEMENT_DEFAULT_TIME               12.0f
#define LAND_ALIGNEMENT_TIME_LIMIT                 1000.0f
#define CLOUD_IN_SKY_MAX_CLOUDS                    200
#define CLOUD_IN_SKY_HALF_WIDTH                    8000.0f
#define CLOUD_IN_SKY_MIN_HEIGHT                    300.0f
#define CLOUD_IN_SKY_MAX_HEIGHT                    500.0f
#define CLOUD_IN_SKY_HALF_DEPTH                    5000.0f
#define CLOUD_IN_SKY_MIN_SCALE                     13.0f
#define CLOUD_IN_SKY_MAX_SCALE                     50.0f
#define CLOUD_IN_SKY_MIN_RATIO                     2.5f
#define CLOUD_IN_SKY_MAX_RATIO                     5.0f

class LH3DMist;

class CloudInSky
{
public:
	struct Cloud
	{
		float     X;
		float     Y;
		float     Z;
		uint32_t  field_0xc;
		LH3DMist* Object;
	};

	// BW1W120 00bf33a8
	static uint32_t NumClouds;
	// BW1W120 00bf33ac
	static float CosAngle;
	// BW1W120 00d1a25c
	static void* TextureData;
	// BW1W120 00d1a270
	static Cloud* Clouds;
	// BW1W120 00d1a274
	static uint32_t MaxCloudCount;
	// BW1W120 00d1a278
	static uint32_t ActiveCloudCount;
	// BW1W120 00d1a27c
	static float SinAngle;

	// BW1W120 005e23f0 BW1M119 0137ed70
	static void Open();
	// BW1W120 005e2550 BW1M119 inlined
	static void Close();
	// BW1W120 005e25c0 BW1M119 01043a80
	static void Draw();
};

class GLandAlignement
{
public:
	// BW1W120 00bf3378
	static float Alignment;
	// BW1W120 00bf337c
	static float TargetAlignement;
	// BW1W120 00bf3380
	static float VisualTime;
	// BW1W120 00bf3384
	static float TargetTime;
	// BW1W120 00bf3388
	static float TimeSpeed;
	// BW1W120 00bf338c
	static float DaySpeed;
	// BW1W120 00bf3390
	static float NightSpeed;
	// BW1W120 00bf3394
	static float AlignmentSpeed;
	// BW1W120 00bf3398
	static uint32_t Light;
	// BW1W120 00bf339c
	static uint32_t LightColours[LAND_ALIGNEMENT_LIGHT_COLOUR_COUNT];
	// BW1W120 00d1a26c
	static float Overcast;
	// BW1W120 005e1d10 BW1M119 0137f5a0
	static bool32_t Open(unsigned long seed);
	// BW1W120 005e1db0 BW1M119 0137f490
	static bool32_t Close();
	// BW1W120 005e1de0 BW1M119 01090910
	static void ComputeLight();
	// BW1W120 005e2160 BW1M119 01085eb0
	static void DrawSky();
	// BW1W120 005e1fe0 BW1M119 01085950
	static void UpdateTime(float time_increment, float delta_time);
	// BW1W120 005e22a0 BW1M119 0137f040
	static void __stdcall ForceTime(float time);
	// BW1W120 005e22e0 BW1M119 01085b20
	static void __stdcall SetTime(float time, float duration);
	// BW1W120 005e2240 BW1M119 0108e880
	static void __stdcall SetAlignement(float alignment);
};

#endif /* BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H */
