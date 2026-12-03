#include "EditorIconPlace.h"

#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>  /* For PI_OVER_2 */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                     /* For NEW */

#include "EditorIcon.h"

#define EDITOR_ICON_PLACE_SLIDER_WIDTH 13
#define EDITOR_ICON_PLACE_SLIDER_MAX   100

int EditorIconPlace::Indent = 12;

EditorIconPlace::EditorIconPlace()
{
	Slider = NULL;
	ScrollPosition = 0;
	X = 0;
	Y = 0;
	StartY = 0;
	HasSlider = false;
}

EditorIconPlace::~EditorIconPlace()
{
	if (Slider != NULL)
	{
		delete Slider;
	}
}

void EditorIconPlace::SetOwner(EditorIconShow* owner)
{
	Owner = owner;
	if (owner->IsScrollable())
	{
		LHRegion region(GetOwnerRegion()->X2() - EDITOR_ICON_PLACE_SLIDER_WIDTH, GetOwnerRegion()->Y1(),
		                EDITOR_ICON_PLACE_SLIDER_WIDTH, GetOwnerRegion()->Height());
		Slider = NEW(47) EditorIconSlider<unsigned long>(
			region, ScrollPosition, 0, EDITOR_ICON_PLACE_SLIDER_MAX, 1, NULL, EDITOR_ICON_FLAG_CONSTANT_TEXT, true, 1,
			&EditorIconBase::DefaultActiveColor, &EditorIconBase::DefaultActiveColor,
			&EditorIconBase::DefaultHiliteColor, &EditorIconBase::DefaultTextColor);
	}
}

int EditorIconPlace::Start(int x, int y, int height)
{
	Height = Y - StartY;
	Y = y;
	X = x;
	if (IsOwnerScrollable())
	{
		if (Height > GetOwnerRegion()->Height())
		{
			if (!HasSlider)
			{
				GetOwnerRegion()->end.x -= Slider->GetRegion()->Width();
				HasSlider = true;
			}
			int visibleLines = (int)((float)GetOwnerRegion()->Height() / Owner->GetTextHeight());
			Slider->Max = Height / (int)Owner->GetTextHeight() - visibleLines + 1;
			Slider->Process();
			StartY = Y = -((int)Owner->GetTextHeight() * *Slider->Value);
			return Slider->Active;
		}
		if (HasSlider)
		{
			GetOwnerRegion()->end.x += Slider->GetRegion()->Width();
			HasSlider = false;
			*Slider->Value = 0;
			StartY = 0;
		}
		return Slider->Active;
	}
	return false;
}

bool32_t EditorIconPlace::IsOwnerScrollable()
{
	return Owner->IsScrollable();
}

LHRegion* EditorIconPlace::GetOwnerRegion()
{
	return Owner->GetPDMRegion();
}

int EditorIconPlace::GetAvailWidth()
{
	return GetOwnerRegion()->X2() - X + 1;
}
