#include "SubOptionEntry.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <Lionhead/LH3DLib/development/LH3DColor.h>       /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>         /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h> /* For struct SubMeshDrawData */
#include <Lionhead/LHLib/ver5.0/LHKey.h>                  /* For LH_MOD_SHIFT */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>               /* For struct LHSys */

#include "Game.h"       /* For class GGame */
#include "Interface.h"  /* For class GInterface */
#include "TempleRoom.h" /* For struct CallbackData, class TempleRoom */

SubOptionEntry::SubOptionEntry(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                               unsigned char sub_mesh, bool32_t param_4, bool32_t param_5)
{
	SubMesh = sub_mesh;
	field_0x8 = param_4;
	field_0xc = param_5;
	GetCallback = get_callback;
	SetCallback = set_callback;
}

SubOptionEntry::~SubOptionEntry() {}

void SubOptionEntry::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	if (highlighted)
	{
		uint8_t fade = (uint8_t)((float)(TempleRoom::HighlightFadeTime * 12.0f) / 500.0f);
		sub_mesh_data.Specular =
			LH3DColor(fade, fade, (uint8_t)((float)(TempleRoom::HighlightFadeTime * 20.0f) / 500.0f), 0xff);
	}
	else
	{
		sub_mesh_data.Specular = LH3DColor(0, 0, 0, 0xff);
	}
	sub_mesh_data.Material = NULL;
	sub_mesh_data.SubMeshIndex = SubMesh;
}

SubOptionEntryButton::SubOptionEntryButton(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                           unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	Pressed = false;
}

SubOptionEntryButton::~SubOptionEntryButton() {}

void SubOptionEntryButton::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	if (Pressed)
		sub_mesh_data.Matrix.Translation(LHPoint(0.0f, 0.0f, -0.3f));
	else
		sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	sub_mesh_data.Material = NULL;
	GetCallback(callback_data);
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryButton::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed && GGame::g_game->MyInterface())
			GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (data)
			SetCallback(callback_data);
		break;
	}
}

uint32_t SubOptionEntryButton::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryCheckBoxUnChecked::SubOptionEntryCheckBoxUnChecked(int (*set_callback)(CallbackData&),
                                                                 int (*get_callback)(CallbackData&),
                                                                 unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	Pressed = false;
}

SubOptionEntryCheckBoxUnChecked::~SubOptionEntryCheckBoxUnChecked() {}

void SubOptionEntryCheckBoxUnChecked::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	sub_mesh_data.Material = NULL;
	GetCallback(callback_data);
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryCheckBoxUnChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed && GGame::g_game->MyInterface())
			GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (data)
			SetCallback(callback_data);
		break;
	}
}

uint32_t SubOptionEntryCheckBoxUnChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryCheckBoxChecked::SubOptionEntryCheckBoxChecked(int (*set_callback)(CallbackData&),
                                                             int (*get_callback)(CallbackData&), unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	Pressed = false;
}

SubOptionEntryCheckBoxChecked::~SubOptionEntryCheckBoxChecked() {}

void SubOptionEntryCheckBoxChecked::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	sub_mesh_data.Material = NULL;
	GetCallback(callback_data);
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryCheckBoxChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed && GGame::g_game->MyInterface())
			GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (data)
			SetCallback(callback_data);
		break;
	}
}

uint32_t SubOptionEntryCheckBoxChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntrySlider::SubOptionEntrySlider(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                           unsigned char sub_mesh, unsigned char param_4)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	field_0x18 = param_4;
}

SubOptionEntrySlider::~SubOptionEntrySlider() {}

void SubOptionEntrySlider::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
}

void SubOptionEntrySlider::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data) {}

uint32_t SubOptionEntrySlider::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryPicture::SubOptionEntryPicture(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                             unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
}

SubOptionEntryPicture::~SubOptionEntryPicture() {}

void SubOptionEntryPicture::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	GetCallback(callback_data);
	sub_mesh_data.Material = callback_data.Material;
	sub_mesh_data.RemapMinU = callback_data.U0;
	sub_mesh_data.RemapMinV = callback_data.V0;
	sub_mesh_data.RemapMaxU = callback_data.U1;
	sub_mesh_data.RemapMaxV = callback_data.V1;
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryPicture::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		if (data)
		{
			if (GGame::g_game->MyInterface())
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS,
				                                             IMM_EFFECT_DONT_CHANGE);
			callback_data.SubMesh = SubMesh;
			SetCallback(callback_data);
		}
		break;
	}
}

uint32_t SubOptionEntryPicture::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryScroll::SubOptionEntryScroll(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                           unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	ScrollAmount = 0;
	Pressed = false;
}

SubOptionEntryScroll::~SubOptionEntryScroll() {}

void SubOptionEntryScroll::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	callback_data.ScrollAmount = ScrollAmount;
	GetCallback(callback_data);
	sub_mesh_data.Material = callback_data.Material;
	sub_mesh_data.RemapMinU = callback_data.U0;
	sub_mesh_data.RemapMinV = callback_data.V0;
	sub_mesh_data.RemapMaxU = callback_data.U1;
	sub_mesh_data.RemapMaxV = callback_data.V1;
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryScroll::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed && GGame::g_game->MyInterface())
			GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		Pressed = true;
		callback_data.SubMesh = SubMesh;
		SetCallback(callback_data);
		LastY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		ScrollAmount = 0;
		break;
	}
	if (Pressed == true)
	{
		ScrollAmount = coord.y - LastY;
		LastY = coord.y;
	}
}

uint32_t SubOptionEntryScroll::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryText::SubOptionEntryText(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                       unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
}

SubOptionEntryText::~SubOptionEntryText() {}

void SubOptionEntryText::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	GetCallback(callback_data);
	sub_mesh_data.Material = callback_data.Material;
	sub_mesh_data.RemapMinU = callback_data.U0;
	sub_mesh_data.RemapMinV = callback_data.V0;
	sub_mesh_data.RemapMaxU = callback_data.U1;
	sub_mesh_data.RemapMaxV = callback_data.V1;
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryText::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data) {}

uint32_t SubOptionEntryText::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	CallbackData callback_data;

	GetCallback(callback_data);
	if (key == KB_BACKSPACE)
	{
		size_t length = strlen(callback_data.Text);
		if (length != 0)
			callback_data.Text[length - 1] = '\0';
	}
	else if (key != KB_RETURN)
	{
		char c;
		if (modifiers & LH_MOD_SHIFT)
			c = LHSys::GetKeyboard().LHKeyToAscii(key, true);
		else
			c = LHSys::GetKeyboard().LHKeyToAscii(key, false);
		sprintf(callback_data.Text, "%s%c", callback_data.Text, c);
	}
	SetCallback(callback_data);
	return 0;
}

SubOptionEntryListBox::SubOptionEntryListBox(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                             unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	Pressed = false;
	ScrollAmount = 0;
}

SubOptionEntryListBox::~SubOptionEntryListBox() {}

void SubOptionEntryListBox::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	callback_data.ScrollAmount = ScrollAmount;
	GetCallback(callback_data);
	sub_mesh_data.Material = callback_data.Material;
	sub_mesh_data.RemapMinU = callback_data.U0;
	sub_mesh_data.RemapMinV = callback_data.V0;
	sub_mesh_data.RemapMaxU = callback_data.U1;
	sub_mesh_data.RemapMaxV = callback_data.V1;
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryListBox::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	CallbackData callback_data;

	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed && GGame::g_game->MyInterface())
			GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		Pressed = true;
		LastY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (data)
			SetCallback(callback_data);
		ScrollAmount = 0;
		break;
	}
	if (Pressed == true)
	{
		ScrollAmount = coord.y - LastY;
		LastY = coord.y;
	}
}

uint32_t SubOptionEntryListBox::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

SubOptionEntryFrame::SubOptionEntryFrame(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
                                         unsigned char sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
}

SubOptionEntryFrame::~SubOptionEntryFrame() {}

void SubOptionEntryFrame::GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted)
{
	CallbackData callback_data;

	callback_data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(sub_mesh_data, param_2, highlighted);
	sub_mesh_data.SubMeshIndex = SubMesh;
	sub_mesh_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	sub_mesh_data.Matrix.SetIdentity();
	sub_mesh_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	sub_mesh_data.field_0x58 = 0;
	sub_mesh_data.field_0x5c = 0;
	GetCallback(callback_data);
	sub_mesh_data.Material = NULL;
	sub_mesh_data.Type = (SUB_MESH_DRAW_TYPE)callback_data.Visible;
}

void SubOptionEntryFrame::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data) {}

uint32_t SubOptionEntryFrame::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}
