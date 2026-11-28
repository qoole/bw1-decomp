#ifndef BW1_DECOMP_LHSPRITEFRAME_INCLUDED_H
#define BW1_DECOMP_LHSPRITEFRAME_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHReturn.h>        /* For enum LH_RETURN */

struct LHSprite;

// One positioned LHSprite inside an LHSpriteFrame.
class LHSpritePart
{
public:
	unsigned long Flags;   /* 0x0 */
	short         OffsetX; /* 0x4 */
	short         OffsetY; /* 0x6 */
	LHSprite*     Image;   /* 0x8 */

	// BW1W120 007f04d0
	LH_RETURN Draw(long x, long y, short scale);
	// BW1W120 007f05f0
	LH_RETURN Draw(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0750
	LH_RETURN Draw16(long x, long y, short scale);
	// BW1W120 007f0830
	LH_RETURN Draw16(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0910
	LH_RETURN Draw24(long x, long y, short scale);
	// BW1W120 007f09f0
	LH_RETURN Draw24(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0ad0
	LH_RETURN Draw24To16(long x, long y, short scale);
	// BW1W120 007f0bb0
	LH_RETURN Draw24To16(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0c90
	LH_RETURN DrawConverted(long x, long y, short scale);
	// BW1W120 007f0da0
	LH_RETURN DrawConverted(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0eb0
	void GetBoundingRegion(LHRegion* out, long dx, long dy);
};

// A frame made of positioned sprite parts.
class LHSpriteFrame
{
public:
	LHSpritePart* Parts;   /* 0x0 */
	long          NoParts; /* 0x4 */
	long          Reserved[2];

	// BW1W120 007f0ef0
	void Draw(long x, long y, short scale);
	// BW1W120 007f0f30
	void Draw(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0f70
	void Draw16(long x, long y, short scale);
	// BW1W120 007f0fb0
	void Draw16(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f0ff0
	void Draw24(long x, long y, short scale);
	// BW1W120 007f1030
	void Draw24(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1070
	void Draw24To16(long x, long y, short scale);
	// BW1W120 007f10b0
	void Draw24To16(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f10f0
	void DrawConverted(long x, long y, short scale);
	// BW1W120 007f1130
	void DrawConverted(long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1170 BW1M119 0115b0b0 (LHCombined Release)
	void GetBoundingRegion(LHRegion* out, long dx, long dy);
	// BW1W120 007f11f0
	void GetPartBoundingRegion(LHRegion* out, long part, long dx, long dy);
	// BW1W120 007f1220
	long FindPart(long x, long y);
	// BW1W120 007f12a0 BW1M119 0115aea0 (LHCombined Release)
	LHSprite* GetSpritePtr(long part);
	// BW1W120 007f12b0 BW1M119 0115ae40 (LHCombined Release)
	void GetSpritePtrOffsets(long* outX, long* outY, long part);
};

// A named set of frames, with the part and sprite arrays they refer to.
class LHSpriteFrameBank
{
public:
	LHSpriteFrame* Frames;   /* 0x0 */
	LHSpritePart*  Parts;    /* 0x4 */
	LHSprite*      Sprites;  /* 0x8 */
	char           Name[64]; /* 0xc */

	// BW1W120 007f12e0
	void Copy(const LHSpriteFrameBank* source, LHSpriteFrame* frames);
	// BW1W120 007f1320
	void Draw(long frame, long x, long y, short scale);
	// BW1W120 007f1350
	void Draw(long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1380
	void Draw16(long frame, long x, long y, short scale);
	// BW1W120 007f13b0
	void Draw16(long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f13e0
	void Draw24(long frame, long x, long y, short scale);
	// BW1W120 007f1410
	void Draw24(long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1440
	void Draw24To16(long frame, long x, long y, short scale);
	// BW1W120 007f1470
	void Draw24To16(long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f14a0
	void DrawConverted(long frame, long x, long y, short scale);
	// BW1W120 007f14d0
	void DrawConverted(long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1500
	void GetBoundingRegion(LHRegion* out, long frame, long dx, long dy);
	// BW1W120 007f1530
	void GetPartBoundingRegion(LHRegion* out, long frame, long part, long dx, long dy);
	// BW1W120 007f1560
	long FindPart(long frame, long x, long y);
	// BW1W120 007f1580
	LHSprite* GetSpritePtr(long frame, long part);
	// BW1W120 007f15a0
	LHSpritePart* GetPart(long frame, long part);
	// BW1W120 007f15c0
	void GetSpritePtrOffsets(long* outX, long* outY, long frame, long part);
	// BW1W120 007f15f0
	void Init();
	// BW1W120 007f1600
	void Init(LHSpriteFrame* frames, LHSpritePart* parts, LHSprite* sprites);
	// BW1W120 007f1620
	LH_RETURN Release();
};

// An array of frame banks.
class LHSpriteBank
{
public:
	LHSpriteFrameBank* Banks; /* 0x0 */

	// BW1W120 007f1670
	void Draw(long bank, long frame, long x, long y, short scale);
	// BW1W120 007f16a0
	void Draw(long bank, long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f16d0
	void Draw16(long bank, long frame, long x, long y, short scale);
	// BW1W120 007f1700
	void Draw16(long bank, long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1730
	void Draw24(long bank, long frame, long x, long y, short scale);
	// BW1W120 007f1760
	void Draw24(long bank, long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1790
	void Draw24To16(long bank, long frame, long x, long y, short scale);
	// BW1W120 007f17c0
	void Draw24To16(long bank, long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f17f0
	void DrawConverted(long bank, long frame, long x, long y, short scale);
	// BW1W120 007f1820
	void DrawConverted(long bank, long frame, long x, long y, unsigned long flags, short scale);
	// BW1W120 007f1850
	void GetBoundingRegion(LHRegion* out, long bank, long frame, long dx, long dy);
	// BW1W120 007f1880
	void GetPartBoundingRegion(LHRegion* out, long bank, long frame, long part, long dx, long dy);
	// BW1W120 007f18b0
	long FindPart(long bank, long frame, long x, long y);
	// BW1W120 007f18e0
	LHSprite* GetSprites(long bank);
	// BW1W120 007f1900
	LHSprite* GetSpritePtr(long bank, long frame, long part);
	// BW1W120 007f1930
	LHSpritePart* GetPart(long bank, long frame, long part);
	// BW1W120 007f1960
	void GetSpritePtrOffsets(long* outX, long* outY, long bank, long frame, long part);
};

#endif /* BW1_DECOMP_LHSPRITEFRAME_INCLUDED_H */
