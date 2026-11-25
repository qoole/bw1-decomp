#ifndef BW1_DECOMP_SPINNER_INCLUDED_H
#define BW1_DECOMP_SPINNER_INCLUDED_H

#include <stdint.h>  /* For uint32_t */
#include <windows.h> /* For timeGetTime */

struct LH3DMaterial;
struct LH3DSprite;
struct LH3DTexture;

class Spinner
{
public:
	uint32_t      field_0x0;
	uint32_t      field_0x4;
	float         Angle;
	bool          Active;
	LH3DTexture*  Texture;
	LH3DSprite*   Sprite;
	LH3DMaterial* Material;
	float         StartTime;
	float         Duration;

	// BW1W120 0072de30 BW1M119 null
	Spinner();
	// BW1W120 0072de50 BW1M119 null
	~Spinner();

	// BW1W120 0072de70 BW1M119 null
	void Draw();
	// BW1W120 0072dff0 BW1M119 null
	void Init();
	// BW1W120 0072e0a0 BW1M119 null
	void Close();

	// Inliner IL size: 48
	// BW1W120 inlined BW1M119 null
	float GetProgress() const { return Duration == 0.0f ? 0.0f : (timeGetTime() / 1000.0f - StartTime) / Duration; }
};

#endif /* BW1_DECOMP_SPINNER_INCLUDED_H */
