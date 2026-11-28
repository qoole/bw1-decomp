#include <Lionhead/LHLib/ver5.0/LHSprite.h>

#include <stdlib.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LHLib/ver5.0/LHDraw.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSpriteFrame.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

LH_RETURN LHSpritePart::Draw(long x, long y, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite(x, y, Image, Flags, LHSys::GetScreen().backAddress,
		                               LHSys::GetScreen().backPixelPitch);
	}
	LHSprite* sprite = Image;
	x += (short)sprite->Width * (100 - scale) / 200;
	y += (short)sprite->Height * (100 - scale) / 100;
	unsigned long destWidth = (unsigned short)sprite->Width * (unsigned long)(unsigned short)scale / 100;
	unsigned long destHeight = (unsigned short)sprite->Height * (unsigned long)(unsigned short)scale / 100;
	if (LHSys::GetScreen().depth == 16)
		return LHSys::GetDraw().ScaledSprite16(x, y, destWidth, destHeight, sprite, Flags);
	return LHSys::GetDraw().ScaledSprite24(x, y, destWidth, destHeight, sprite, Flags);
}

LH_RETURN LHSpritePart::Draw(long x, long y, unsigned long flags, short scale)
{
	x += OffsetX;
	y += OffsetY;
	LHSys::GetDraw().Sprite(x, y, Image, flags, LHSys::GetScreen().backAddress, LHSys::GetScreen().backPixelPitch);
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite(x, y, Image, flags, LHSys::GetScreen().backAddress,
		                               LHSys::GetScreen().backPixelPitch);
	}
	LHSprite* sprite = Image;
	x += (short)sprite->Width * (100 - scale) / 200;
	y += (short)sprite->Height * (100 - scale) / 100;
	unsigned long destWidth = (unsigned short)sprite->Width * (unsigned long)(unsigned short)scale / 100;
	unsigned long destHeight = (unsigned short)sprite->Height * (unsigned long)(unsigned short)scale / 100;
	if (LHSys::GetScreen().depth == 16)
		return LHSys::GetDraw().ScaledSprite16(x, y, destWidth, destHeight, sprite, flags);
	return LHSys::GetDraw().ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

LH_RETURN LHSpritePart::Draw16(long x, long y, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite16(x, y, Image, Flags, 0, (LHPixel16*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite16(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, Flags);
}

LH_RETURN LHSpritePart::Draw16(long x, long y, unsigned long flags, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite16(x, y, Image, flags, 0, (LHPixel16*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite16(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, flags);
}

LH_RETURN LHSpritePart::Draw24(long x, long y, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite24(x, y, Image, Flags, (LHColor*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite24(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, Flags);
}

LH_RETURN LHSpritePart::Draw24(long x, long y, unsigned long flags, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite24(x, y, Image, flags, (LHColor*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite24(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, flags);
}

LH_RETURN LHSpritePart::Draw24To16(long x, long y, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite24To16(x, y, Image, Flags, (LHPixel16*)LHSys::GetScreen().backAddress,
		                                     LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite24To16(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, Flags);
}

LH_RETURN LHSpritePart::Draw24To16(long x, long y, unsigned long flags, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		return LHSys::GetDraw().Sprite24To16(x, y, Image, flags, (LHPixel16*)LHSys::GetScreen().backAddress,
		                                     LHSys::GetScreen().backPixelPitch);
	}
	LHSprite*     sprite = Image;
	long          shrink = 100 - scale;
	unsigned long percent = (unsigned short)scale;
	return LHSys::GetDraw().ScaledSprite24To16(
		x + (short)sprite->Width * shrink / 200, y + (short)sprite->Height * shrink / 100,
		(unsigned short)sprite->Width * percent / 100, (unsigned short)sprite->Height * percent / 100, sprite, flags);
}

LH_RETURN LHSpritePart::DrawConverted(long x, long y, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		if (LHSys::GetScreen().depth == 16)
			return LHSys::GetDraw().Sprite24To16(x, y, Image, Flags, (LHPixel16*)LHSys::GetScreen().backAddress,
			                                     LHSys::GetScreen().backPixelPitch);
		return LHSys::GetDraw().Sprite24(x, y, Image, Flags, (LHColor*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite* sprite = Image;
	x += (short)sprite->Width * (100 - scale) / 200;
	y += (short)sprite->Height * (100 - scale) / 100;
	unsigned long destWidth = (unsigned short)sprite->Width * (unsigned long)(unsigned short)scale / 100;
	unsigned long destHeight = (unsigned short)sprite->Height * (unsigned long)(unsigned short)scale / 100;
	if (LHSys::GetScreen().depth == 16)
		return LHSys::GetDraw().ScaledSprite24To16(x, y, destWidth, destHeight, sprite, Flags);
	return LHSys::GetDraw().ScaledSprite24(x, y, destWidth, destHeight, sprite, Flags);
}

LH_RETURN LHSpritePart::DrawConverted(long x, long y, unsigned long flags, short scale)
{
	x += OffsetX;
	y += OffsetY;
	if (scale == 100)
	{
		if (LHSys::GetScreen().depth == 16)
			return LHSys::GetDraw().Sprite24To16(x, y, Image, flags, (LHPixel16*)LHSys::GetScreen().backAddress,
			                                     LHSys::GetScreen().backPixelPitch);
		return LHSys::GetDraw().Sprite24(x, y, Image, flags, (LHColor*)LHSys::GetScreen().backAddress,
		                                 LHSys::GetScreen().backPixelPitch);
	}
	LHSprite* sprite = Image;
	x += (short)sprite->Width * (100 - scale) / 200;
	y += (short)sprite->Height * (100 - scale) / 100;
	unsigned long destWidth = (unsigned short)sprite->Width * (unsigned long)(unsigned short)scale / 100;
	unsigned long destHeight = (unsigned short)sprite->Height * (unsigned long)(unsigned short)scale / 100;
	if (LHSys::GetScreen().depth == 16)
		return LHSys::GetDraw().ScaledSprite24To16(x, y, destWidth, destHeight, sprite, flags);
	return LHSys::GetDraw().ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

void LHSpritePart::GetBoundingRegion(LHRegion* out, long dx, long dy)
{
	long x = dx + OffsetX;
	long y = dy + OffsetY;
	out->Set(x, y, Image->Width, Image->Height);
}

void LHSpriteFrame::Draw(long x, long y, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw(x, y, scale);
}

void LHSpriteFrame::Draw(long x, long y, unsigned long flags, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw(x, y, flags, scale);
}

void LHSpriteFrame::Draw16(long x, long y, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw16(x, y, scale);
}

void LHSpriteFrame::Draw16(long x, long y, unsigned long flags, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw16(x, y, flags, scale);
}

void LHSpriteFrame::Draw24(long x, long y, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw24(x, y, scale);
}

void LHSpriteFrame::Draw24(long x, long y, unsigned long flags, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw24(x, y, flags, scale);
}

void LHSpriteFrame::Draw24To16(long x, long y, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw24To16(x, y, scale);
}

void LHSpriteFrame::Draw24To16(long x, long y, unsigned long flags, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->Draw24To16(x, y, flags, scale);
}

void LHSpriteFrame::DrawConverted(long x, long y, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->DrawConverted(x, y, scale);
}

void LHSpriteFrame::DrawConverted(long x, long y, unsigned long flags, short scale)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
		part->DrawConverted(x, y, flags, scale);
}

void LHSpriteFrame::GetBoundingRegion(LHRegion* out, long dx, long dy)
{
	LHRegion      region;
	LHSpritePart* part;
	long          i;
	for (i = 0, part = Parts; i < NoParts; i++, part++)
	{
		part->GetBoundingRegion(&region, dx, dy);
		if (i == 0)
			*out = region;
		else
			out->BoundWithRegion(&region);
	}
}

void LHSpriteFrame::GetPartBoundingRegion(LHRegion* out, long part, long dx, long dy)
{
	if (part < NoParts)
		Parts[part].GetBoundingRegion(out, dx, dy);
}

long LHSpriteFrame::FindPart(long x, long y)
{
	LHSpritePart* part;
	long          i;
	for (i = 0, part = &Parts[NoParts - 1]; i < NoParts; i++, part--)
	{
		LHRegion region;
		part->GetBoundingRegion(&region, 0, 0);
		if (x < region.Width() && y < region.Height())
			return NoParts - 1 - i;
	}
	return -1;
}

LHSprite* LHSpriteFrame::GetSpritePtr(long part)
{
	return Parts[part].Image;
}

void LHSpriteFrame::GetSpritePtrOffsets(long* outX, long* outY, long part)
{
	LHSpritePart* p = &Parts[part];
	*outX = p->OffsetX;
	*outY = p->OffsetY;
}

void LHSpriteFrameBank::Copy(const LHSpriteFrameBank* source, LHSpriteFrame* frames)
{
	Frames = frames;
	Parts = source->Parts;
	Sprites = source->Sprites;
	strcpy(Name, source->Name);
}

void LHSpriteFrameBank::Draw(long frame, long x, long y, short scale)
{
	Frames[frame].Draw(x, y, scale);
}

void LHSpriteFrameBank::Draw(long frame, long x, long y, unsigned long flags, short scale)
{
	Frames[frame].Draw(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw16(long frame, long x, long y, short scale)
{
	Frames[frame].Draw16(x, y, scale);
}

void LHSpriteFrameBank::Draw16(long frame, long x, long y, unsigned long flags, short scale)
{
	Frames[frame].Draw16(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw24(long frame, long x, long y, short scale)
{
	Frames[frame].Draw24(x, y, scale);
}

void LHSpriteFrameBank::Draw24(long frame, long x, long y, unsigned long flags, short scale)
{
	Frames[frame].Draw24(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw24To16(long frame, long x, long y, short scale)
{
	Frames[frame].Draw24To16(x, y, scale);
}

void LHSpriteFrameBank::Draw24To16(long frame, long x, long y, unsigned long flags, short scale)
{
	Frames[frame].Draw24To16(x, y, flags, scale);
}

void LHSpriteFrameBank::DrawConverted(long frame, long x, long y, short scale)
{
	Frames[frame].DrawConverted(x, y, scale);
}

void LHSpriteFrameBank::DrawConverted(long frame, long x, long y, unsigned long flags, short scale)
{
	Frames[frame].DrawConverted(x, y, flags, scale);
}

void LHSpriteFrameBank::GetBoundingRegion(LHRegion* out, long frame, long dx, long dy)
{
	Frames[frame].GetBoundingRegion(out, dx, dy);
}

void LHSpriteFrameBank::GetPartBoundingRegion(LHRegion* out, long frame, long part, long dx, long dy)
{
	Frames[frame].GetPartBoundingRegion(out, part, dx, dy);
}

long LHSpriteFrameBank::FindPart(long frame, long x, long y)
{
	LHSpriteFrame* f = &Frames[frame];
	return f->FindPart(x, y);
}

LHSprite* LHSpriteFrameBank::GetSpritePtr(long frame, long part)
{
	LHSpriteFrame* f = &Frames[frame];
	return f->GetSpritePtr(part);
}

LHSpritePart* LHSpriteFrameBank::GetPart(long frame, long part)
{
	return &Frames[frame].Parts[part];
}

void LHSpriteFrameBank::GetSpritePtrOffsets(long* outX, long* outY, long frame, long part)
{
	Frames[frame].GetSpritePtrOffsets(outX, outY, part);
}

void LHSpriteFrameBank::Init()
{
	Frames = NULL;
	Parts = NULL;
	Sprites = NULL;
}

void LHSpriteFrameBank::Init(LHSpriteFrame* frames, LHSpritePart* parts, LHSprite* sprites)
{
	Frames = frames;
	Parts = parts;
	Sprites = sprites;
}

LH_RETURN LHSpriteFrameBank::Release()
{
	LH_RETURN result = LH_OK;
	if (Frames)
		free(Frames);
	else
		result = LH_ERROR;
	if (Parts)
		free(Parts);
	else
		result = LH_ERROR;
	if (Sprites)
		free(Sprites);
	else
		result = LH_ERROR;
	return result;
}

void LHSpriteBank::Draw(long bank, long frame, long x, long y, short scale)
{
	Banks[bank].Draw(frame, x, y, scale);
}

void LHSpriteBank::Draw(long bank, long frame, long x, long y, unsigned long flags, short scale)
{
	Banks[bank].Draw(frame, x, y, flags, scale);
}

void LHSpriteBank::Draw16(long bank, long frame, long x, long y, short scale)
{
	Banks[bank].Draw16(frame, x, y, scale);
}

void LHSpriteBank::Draw16(long bank, long frame, long x, long y, unsigned long flags, short scale)
{
	Banks[bank].Draw16(frame, x, y, flags, scale);
}

void LHSpriteBank::Draw24(long bank, long frame, long x, long y, short scale)
{
	Banks[bank].Draw24(frame, x, y, scale);
}

void LHSpriteBank::Draw24(long bank, long frame, long x, long y, unsigned long flags, short scale)
{
	Banks[bank].Draw24(frame, x, y, flags, scale);
}

void LHSpriteBank::Draw24To16(long bank, long frame, long x, long y, short scale)
{
	Banks[bank].Draw24To16(frame, x, y, scale);
}

void LHSpriteBank::Draw24To16(long bank, long frame, long x, long y, unsigned long flags, short scale)
{
	Banks[bank].Draw24To16(frame, x, y, flags, scale);
}

void LHSpriteBank::DrawConverted(long bank, long frame, long x, long y, short scale)
{
	Banks[bank].DrawConverted(frame, x, y, scale);
}

void LHSpriteBank::DrawConverted(long bank, long frame, long x, long y, unsigned long flags, short scale)
{
	Banks[bank].DrawConverted(frame, x, y, flags, scale);
}

void LHSpriteBank::GetBoundingRegion(LHRegion* out, long bank, long frame, long dx, long dy)
{
	Banks[bank].GetBoundingRegion(out, frame, dx, dy);
}

void LHSpriteBank::GetPartBoundingRegion(LHRegion* out, long bank, long frame, long part, long dx, long dy)
{
	Banks[bank].GetPartBoundingRegion(out, frame, part, dx, dy);
}

long LHSpriteBank::FindPart(long bank, long frame, long x, long y)
{
	LHSpriteFrameBank* b = &Banks[bank];
	return b->FindPart(frame, x, y);
}

LHSprite* LHSpriteBank::GetSprites(long bank)
{
	return Banks[bank].Sprites;
}

LHSprite* LHSpriteBank::GetSpritePtr(long bank, long frame, long part)
{
	LHSpriteFrameBank* b = &Banks[bank];
	return b->GetSpritePtr(frame, part);
}

LHSpritePart* LHSpriteBank::GetPart(long bank, long frame, long part)
{
	LHSpriteFrameBank* b = &Banks[bank];
	return b->GetPart(frame, part);
}

void LHSpriteBank::GetSpritePtrOffsets(long* outX, long* outY, long bank, long frame, long part)
{
	Banks[bank].GetSpritePtrOffsets(outX, outY, frame, part);
}
