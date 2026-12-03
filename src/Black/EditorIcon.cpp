#include "EditorIcon.h"

#include <string.h> /* For strcpy, strlen */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "EditorIconPlace.h"
#include "Game3DObject.h"
#include "Object.h"

static bool32_t FitRegionToText = true;

EditorIconShow::EditorIconShow(LHRegion region, const char* text, unsigned long flags, LH3DColor* active_color,
                               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color)
{
	Flags = flags;
	Region = region;
	Init(text, MSH_INVALID, active_color, inactive_color, hilite_color, text_color);
}

EditorIconShow::EditorIconShow(const LHCoord& coord, const char* text, unsigned long flags, LH3DColor* active_color,
                               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color)
{
	Flags = flags;
	Region = LHRegion(coord.x, coord.y, 0, EDITOR_ICON_TEXT_HEIGHT);
	Init(text, MSH_INVALID, active_color, inactive_color, hilite_color, text_color);
}

EditorIconShow::~EditorIconShow()
{
	SetG3DObject(MSH_INVALID, 0);
}

void EditorIconShow::Init(const char* text, MESH_LIST mesh, LH3DColor* active_color, LH3DColor* inactive_color,
                          LH3DColor* hilite_color, LH3DColor* text_color)
{
	Object = NULL;
	UpdateObjectRegion = false;
	Processed = false;
	TextBuffer[0] = '\0';
	Active = false;
	if (active_color == NULL)
	{
		active_color = &DefaultActiveColor;
	}
	ActiveColor = *active_color;
	if (inactive_color == NULL)
	{
		inactive_color = &DefaultInactiveColor;
	}
	InactiveColor = *inactive_color;
	if (text_color == NULL)
	{
		text_color = &DefaultTextColor;
	}
	TextColor = *text_color;
	RightClicked = false;
	LeftClicked = false;
	SetG3DObject(mesh, 0);
	SetText(text);
	Hidden = false;
}

void EditorIconShow::SetG3DObject(MESH_LIST mesh, int set_region)
{
	if (mesh == MSH_DUMMY)
	{
		mesh = MSH_INVALID;
	}
	if (mesh != MSH_INVALID)
	{
		if (Object == NULL)
		{
			Object = Game3DObject::Create(Object::Get3DType(mesh));
		}
		if (Object != NULL)
		{
			LH3DMeshPack& meshPack = *LH3DMesh::g_pack;
			MESH_LIST     index = mesh;
			if (index < MSH_DUMMY || index >= meshPack.MeshCount)
			{
				index = MSH_DUMMY;
			}
			Object->SetMesh(meshPack.Meshes[index], NULL, NULL);
			LHRegion region = *GetRegion();
			if (set_region)
			{
				GetG3DObjectRegion(region);
			}
			UpdateObjectRegion = false;
		}
	}
	Mesh = mesh;
}

void EditorIconShow::GetG3DObjectRegion(LHRegion& region)
{
	long x = region.X2() - EDITOR_ICON_TEXT_MARGIN;
	long y = region.Y1() + (region.Height() / 2) - EDITOR_ICON_MESH_Y_OFFSET;
	region.start.Set(x, y);
	region.end.Set(x + EDITOR_ICON_MESH_SIZE, y + EDITOR_ICON_MESH_SIZE);
}

void EditorIconShow::SetTextToConstant(const char* text)
{
	Flags |= EDITOR_ICON_FLAG_CONSTANT_TEXT;
	SetText(text);
}

void EditorIconShow::SetText(const char* text)
{
	if (Flags & EDITOR_ICON_FLAG_CONSTANT_TEXT)
	{
		if (text != TextBuffer && text != NULL)
		{
			strcpy(TextBuffer, text);
		}
		Text = TextBuffer;
	}
	else
	{
		Text = (char*)text;
	}
	if (Text != NULL && *Text != '\0' && FitRegionToText)
	{
		int      width = LHSys::TheSystem.text.StringWidth(Text, NULL) + EDITOR_ICON_TEXT_MARGIN;
		LHRegion region;
		long     height = Region.Height();
		long     y = Region.Y1();
		long     x = Region.X1();
		region.SetXYWH(x, y, width, height);
		Region = region;
	}
}

int EditorIconShow::Process()
{
	bool32_t was_active = Active;
	RightClicked = false;
	LeftClicked = false;
	Processed = true;
	if (MakeActive())
	{
		if (UpdateObjectRegion && !was_active)
		{
			SetG3DObject(Mesh, true);
		}
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LeftClicked = true;
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
		}
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			RightClicked = true;
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
		}
		return true;
	}
	return false;
}

void EditorIconShow::Draw(bool32_t parent_active)
{
	LH3DColor* color;
	if (IsActive())
	{
		color = &ActiveColor;
	}
	else
	{
		color = &InactiveColor;
	}
	DrawBox(false);
	DrawTextString(color, GetRegion());
	if (Mesh != MSH_INVALID && IsActive() && Mesh != MSH_SINGING_STONE_CENTER)
	{
		SetG3DObject(Mesh, true);
	}
}

int EditorIconShow::MakeActive()
{
	Active = GetRegion()->CoordInRegion(LHSys::TheSystem.mouse.Pos());
	return Active;
}

void EditorIconShow::SetRegion(EditorIconPlace& place)
{
	long height = GetRegion()->Height();
	GetRegion()->SetXYWH(place.X, place.Y, place.GetAvailWidth(), height);
	place.Y += GetRegion()->Height();
}

EditorIconBool::EditorIconBool(const LHRegion& region, int& value, const char* text, const char* false_text,
                               unsigned long flags)
	: EditorIconShow(region, text, flags, NULL, NULL, NULL, NULL), Value(&value)
{
	FalseText = NULL;
	SetFalseText(false_text);
	if (false_text != NULL && LHSys::TheSystem.text.StringWidth((char*)false_text, NULL) >
	                              LHSys::TheSystem.text.StringWidth((char*)text, NULL))
	{
		SetText(false_text);
		Text = (char*)text;
	}
	else
	{
		SetText(text);
	}
}

int EditorIconBool::GetValue()
{
	return *Value;
}

void EditorIconBool::SetValue(int value)
{
	*Value = value;
}

int EditorIconBool::IsActive()
{
	return Active || *Value;
}

EditorIconBool::EditorIconBool(const LHCoord& coord, int& value, const char* text, const char* false_text,
                               unsigned long flags)
	: EditorIconShow(coord, text, flags, NULL, NULL, NULL, NULL), Value(&value)
{
	FalseText = NULL;
	SetFalseText(false_text);
	if (false_text != NULL && LHSys::TheSystem.text.StringWidth((char*)false_text, NULL) >
	                              LHSys::TheSystem.text.StringWidth((char*)text, NULL))
	{
		SetText(false_text);
		Text = (char*)text;
	}
	else
	{
		SetText(text);
	}
}

EditorIconBool::~EditorIconBool()
{
	if (FalseText != NULL)
	{
		SetFalseText(NULL);
	}
}

void EditorIconBool::SetFalseText(const char* false_text)
{
	if (FalseText != NULL)
	{
		delete[] FalseText;
	}
	FalseText = NULL;
	if (false_text != NULL)
	{
		FalseText = NEW(270) char[strlen(false_text) + 1];
		strcpy(FalseText, false_text);
	}
}

int EditorIconBool::Process()
{
	RightClicked = false;
	LeftClicked = false;
	Processed = true;
	if (MakeActive())
	{
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
			LeftClicked = true;
			SetValue(!GetValue());
		}
		else if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
			RightClicked = true;
			SetValue(!GetValue());
		}
		return true;
	}
	return false;
}

void EditorIconBool::Draw(bool32_t parent_active)
{
	EditorIconShow::Draw(parent_active);
}

char* EditorIconBool::GetText()
{
	if (FalseText != NULL && !GetValue())
	{
		return FalseText;
	}
	return Text;
}

LH3DColor* EditorIconBase::GetTextColor()
{
	return &DefaultTextColor;
}

LH3DColor* EditorIconBase::GetActiveColor()
{
	return &DefaultActiveColor;
}

LH3DColor* EditorIconBase::GetInactiveColor()
{
	return &DefaultInactiveColor;
}

char* EditorIconBase::GetText()
{
	return NULL;
}
