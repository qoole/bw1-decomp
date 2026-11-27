#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For class BackgroundBox */
#include <Lionhead/LH3DLib/development/LH3DText.h>   /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "EditorIconBase.h"

static float Spare;

float          EditorIconBase::TextHeight = 14.0f;
GatheringText* EditorIconBase::CurrentTextHandle;
char*          EditorIconBase::MouseOverFullText;
LH3DColor      EditorIconBase::DefaultTextColor(0, 0, 0);
LH3DColor      EditorIconBase::DefaultActiveColor(0xc6, 0xc8, 0xb3);
LH3DColor      EditorIconBase::DefaultInactiveColor(0xff, 0xff, 0xff);
LH3DColor      EditorIconBase::DefaultHiliteColor(0x64, 0x64, 0x64);
LHRegion       EditorIconBase::MouseOverRegion;
LH3DColor      EditorIconBase::MouseOverFgColor;
LH3DColor      EditorIconBase::MouseOverTextBackground;
GatheringText* EditorIconBase::MouseOverFontStyle;

EditorIconBase::EditorIconBase()
{
	if (CurrentTextHandle == NULL)
	{
		CurrentTextHandle = GatheringText::gamefont[GAME_FONT_DEFAULT];
	}
}

void EditorIconBase::DrawBox(int keep_z)
{
	if (IsActive())
	{
		DrawBox(GetRegion(), GetActiveColor(), LH3D_COLOR_OPAQUE, keep_z);
	}
	else
	{
		DrawBox(GetRegion(), GetInactiveColor(), LH3D_COLOR_OPAQUE, keep_z);
	}
}

void EditorIconBase::DrawBox(LHRegion* region, LH3DColor* color, uint8_t alpha, int keep_z)
{
	LH3DColor boxColor = *color;
	boxColor.a = alpha;
	BackgroundBox::Draw(region, &boxColor, keep_z);
}

float EditorIconBase::DrawText(LHRegion& region, const char* text, int clip, LH3DColor* color, LH3DColor* background,
                               GatheringText* font)
{
	if (text == NULL || strlen(text) == 0)
	{
		return 0.0f;
	}
	if (color == NULL)
	{
		color = &DefaultTextColor;
	}
	char* buffer = NEW(68) char[strlen(text) + 1];
	float height = TextHeight;
	strcpy(buffer, text);
	float width = font->GetStringWidth(buffer, strlen(buffer), height);
	if (region.CoordInRegion(LHSys::TheSystem.mouse.Pos()))
	{
		LH3DColor backgroundColor;
		if (background != NULL)
		{
			backgroundColor = *background;
		}
		else
		{
			backgroundColor.Set(LH3D_COLOR_OPAQUE, LH3D_COLOR_CHANNEL_MAX - color->r, LH3D_COLOR_CHANNEL_MAX - color->g,
			                    LH3D_COLOR_CHANNEL_MAX - color->b);
		}
		LHRegion box = region;
		box.end.x = box.start.x + (int)width;
		DrawBox(&box, &backgroundColor, LH3D_COLOR_OPAQUE, false);
		MouseOverRegion = region;
		MouseOverFullText = NEW(89) char[strlen(text) + 1];
		MouseOverFgColor = *color;
		MouseOverTextBackground = backgroundColor;
		MouseOverFontStyle = font;
		strcpy(MouseOverFullText, text);
	}
	else if (clip && region.Width() < width)
	{
		while (buffer[0] != '\0')
		{
			width = font->GetStringWidth(buffer, strlen(buffer), height);
			if (width < region.Width())
			{
				break;
			}
			buffer[strlen(buffer) - 1] = '\0';
		}
		if (buffer[0] == '\0')
		{
			delete buffer;
			return 0.0f;
		}
	}
	int y = region.Y1();
	int x = region.X1();
	int length = strlen(buffer);
	font->DrawTextRaw(CHAR2WCHAR(buffer), length, x, y, 15.0f, height, color, false, NULL, 0.0f, 4096.0f);
	delete buffer;
	return width;
}

void EditorIconBase::DrawMouseOver()
{
	if (MouseOverFullText != NULL)
	{
		DrawText(MouseOverRegion, MouseOverFullText, false, &MouseOverFgColor, &MouseOverTextBackground,
		         MouseOverFontStyle);
		LHRegion box;
		box.start.x = MouseOverRegion.start.x - 1;
		box.start.y = MouseOverRegion.start.y - 1;
		box.end.x = MouseOverRegion.end.x;
		box.end.y = MouseOverRegion.end.y;
		DrawOutlineBox(&box, &MouseOverTextBackground);
		delete MouseOverFullText;
		MouseOverFullText = NULL;
	}
}

uint32_t EditorIconBase::DrawTextString(LH3DColor* background, LHRegion* region)
{
	return DrawText(*region, GetText(), true, GetTextColor(), background, CurrentTextHandle) != 0.0f;
}

void EditorIconBase::DrawBubbleBox()
{
	if (IsActive())
	{
		DrawBubbleBox(GetRegion(), GetActiveColor());
	}
	else
	{
		DrawBubbleBox(GetRegion(), GetInactiveColor());
	}
}

void EditorIconBase::DrawBubbleBox(LHRegion* region, LH3DColor* color)
{
	GatheringText::DrawBubble(region->start.x, region->start.y, region->end.x, region->end.y, 5.5f, 15.0f, 0.0f, false,
	                          color->GetColor(), false, LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE);
}

void EditorIconBase::DrawOutlineBox(LHRegion* region, LH3DColor* color)
{
	LHRegion box = *region;
	box.SetWidth(region->Width());
	box.SetHeight(2);
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.SetWidth(2);
	box.SetHeight(region->Height());
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.Set(region->end.x, region->start.y, 2, region->Height());
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.Set(region->start.x, region->end.y, region->Width(), 2);
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
}
