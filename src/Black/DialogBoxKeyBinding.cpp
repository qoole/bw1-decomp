#include "DialogBoxKeyBinding.h"

#include <wchar.h> /* For wcslen */

#include <chlasm/HelpTextEnums.h>                  /* For HELP_TEXT_* */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHKey.h>           /* For LH_MOD_SHIFT */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include "BindableAction.h"
#include "ControlMap.h"
#include "FrontEnd.h" /* For AddOptionsTabs */
#include "Game.h"
#include "HelpProfile.h" /* For HelpProfile::GetMouseType */
#include "HelpText.h"
#include "Interface.h"
#include "alexmfc.h"
#include "camerahelp.h" /* For CameraHelp::DrawMouse */

static bool32_t                           PendingIsMouse = false;
static bool                               WaitingForInput = false;
static ControlKey                         PendingKey;
static ControlMouse                       PendingMouse;
static ControlMouse::MOUSE_CONTROL_BUTTON PendingMouseButton;
static BINDABLE_ACTIONS                   SelectedAction = BINDABLE_ACTION_NONE;

// BW1W120 005127b0 BW1M119 012b4f70
DialogBoxKeyBinding::DialogBoxKeyBinding() {}

DialogBoxKeyBinding::~DialogBoxKeyBinding() {}

uint32_t __stdcall DialogBoxKeyBinding::ListBoxDraw(SetupList* list, int index, int x_min, int y_min, int x_max,
                                                    int y_max, int clip_min, int clip_max)
{
	if (GGame::g_game->control_map->IsMouseButtonAssignedToAction((BINDABLE_ACTIONS)index) && clip_min >= y_min &&
	    clip_max <= y_max)
	{
		SetupThing::adjust(x_min, y_min);
		SetupThing::adjust(x_max, y_max);
		if (list->text_size != 0 && clip_max - clip_min > list->text_size)
			clip_max = clip_min + list->text_size;
		clip_min = SetupThing::adjusty(clip_min);
		clip_max = SetupThing::adjusty(clip_max);
		wchar_t* label = list->item_labels[index];
		wchar_t* paren = label;
		int      length = 0;
		while (*paren != 0)
		{
			if (*paren == L'(')
			{
				length -= 6;
				break;
			}
			paren++;
			length++;
		}
		float textSize = list->text_size;
		int   width = SetupThing::Font->GetStringWidth(label, wcslen(label), textSize);
		if (width > x_max - x_min)
			width = x_max - x_min;
		int x;
		if (*paren != 0)
		{
			textSize = list->text_size;
			int prefixWidth = SetupThing::Font->GetStringWidth(label, length, textSize);
			if (prefixWidth > x_max - x_min)
				prefixWidth = x_max - x_min;
			x = (x_min - width + x_max) / 2 + prefixWidth;
		}
		else
		{
			x = (x_min - width + x_max) / 2 + width;
		}
		CameraHelp::DrawMouse((CH_CLICKTYPE)GGame::g_game->control_map->GetClickTypeForAction((BINDABLE_ACTIONS)index),
		                      (CH_MOUSETYPE)HelpProfile::GetMouseType(), CH_ANIMTYPE_NONE, x, clip_min,
		                      clip_max - clip_min, (SetupThing::DrawAlpha << 24) + LH3D_COLOR_RGB_MASK);
	}
	return true;
}

void DialogBoxKeyBinding::Init(uint32_t background_style, uint32_t tall_background,
                               void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(background_style, tall_background, callback);
	SetupStaticText* title = NEW(64) SetupStaticText(
		DIALOG_BOX_KEY_BINDING_CONTROL_ID_TITLE, 100, 60, 600, 100,
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_CONTROLTITLE), TEXTJUSTIFY_CENTRE_BREAK);
	title->text_size = GetBigTextSize();
	list = NEW(65) SetupList(DIALOG_BOX_KEY_BINDING_CONTROL_ID_LIST, 100, 120, 600, 320);
	list->text_size = (GetBigTextSize() + GetMidTextSize()) / 2;
	LoadDefaultsButton =
		NEW(67) SetupButton(DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS, 260, 530, 280, 40,
	                        HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_LOADDEFAULTS), 0);
	BackButton = NEW(68) SetupBigButton(DIALOG_BOX_KEY_BINDING_CONTROL_ID_BACK, 30, 530,
	                                    HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_BACK), 40, 0,
	                                    BBSTYLE_LEFT_ARROW);
	BackButton->text_size = GetMidTextSize();
	list->CentredText = true;
	list->IgnoreKeys = true;
	PendingIsMouse = false;
	LoadDefaultsButton->text_size = GetMidTextSize();
	list->ListBoxDrawAfterText = true;
	AddOptionsTabs(OPTIONS_TAB_KEY_BINDING);
}

void DialogBoxKeyBinding::Destroy()
{
	DialogBoxBase::Destroy();
}

void DialogBoxKeyBinding::InitControls()
{
	wchar_t text[0x100];

	int scrollPosition = list->ScrollPosition;
	int selectedIndex = list->SelectedIndex;
	list->DeleteAll();
	for (uint32_t action = 0; action < _BINDABLE_ACTION_SIZE; action++)
	{
		GGame::g_game->control_map->GetText(action, text);
		list->InsertString(action, text);
		list->SetListBoxDraw(action, ListBoxDraw);
		GGame::g_game->control_map->GetClickTypeForAction((BINDABLE_ACTIONS)action);
	}
	list->ScrollPosition = scrollPosition;
	list->SelectedIndex = selectedIndex;
	PendingIsMouse = false;
}

void __stdcall DialogBoxKeyBinding::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	wchar_t keyText[0x40];
	wchar_t text[0x100];
	wchar_t name[0x100];

	ProcessOptionsTabs(event, box, control, x, y);
	switch (event)
	{
	case SETUP_MESSAGE_DOUBLE_CLICK:
		if (control->id == DIALOG_BOX_KEY_BINDING_CONTROL_ID_LIST &&
		    ((SetupList*)control)->SelectedIndex == SelectedAction)
		{
			WaitingForInput = true;
			PendingKey.SetKey(KB_NONE, KB_NONE);
			PendingMouse.SetMouseButton(ControlMouse::MOUSE_CONTROL_BUTTON_NONE);
			GGame::g_game->control_map->GetNameForAction(SelectedAction, name);
			swprintf(text, L"%s %s:", HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER),
			         name);
			box->MessageBoxA(text, MSGBOXSTYLE_OK_CANCEL, DIALOG_BOX_KEY_BINDING_MESSAGE_BOX_ID_ASSIGN);
			box->ActiveWhileOnHold = true;
			box->SetFocusControl(control);
			return;
		}
		break;
	case SETUP_MESSAGE_MESSAGE_BOX_RESULT:
		if (y == DIALOG_BOX_KEY_BINDING_MESSAGE_BOX_ID_ASSIGN)
		{
			if (x == SETUP_MESSAGE_BOX_ID_OK)
			{
				SetupList* list = (SetupList*)box->FindControl(DIALOG_BOX_KEY_BINDING_CONTROL_ID_LIST);
				if (PendingIsMouse)
					GGame::g_game->control_map->SetMouseButton(list->SelectedIndex, PendingMouse.code);
				else
					GGame::g_game->control_map->SetKey(list->SelectedIndex, PendingKey.key, PendingKey.keymod);
				GGame::g_game->dialog_box_key_binding->InitControls();
			}
			WaitingForInput = false;
			return;
		}
		if (y == DIALOG_BOX_KEY_BINDING_MESSAGE_BOX_ID_LOAD_DEFAULTS && x == SETUP_MESSAGE_BOX_ID_OK)
		{
			GGame::g_game->control_map->LoadDefaults();
			GGame::g_game->dialog_box_key_binding->InitControls();
			return;
		}
		break;
	case SETUP_MESSAGE_UPDATE:
		if (WaitingForInput)
		{
			SetupControl* okButton = box->FindControl(SETUP_MESSAGE_BOX_ID_OK);
			SetupControl* cancelButton = box->FindControl(SETUP_MESSAGE_BOX_ID_CANCEL);
			if (okButton != NULL && cancelButton != NULL && !okButton->HitTest(x, y) && !cancelButton->HitTest(x, y))
			{
				if (LHSys::TheSystem.mouse.Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
				{
					PendingMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_LEFT;
					PendingIsMouse = true;
				}
				else if (LHSys::TheSystem.mouse.Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN)
				{
					PendingMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_RIGHT;
					PendingIsMouse = true;
				}
				else if (LHSys::TheSystem.mouse.Buttons & LH_MOUSE_BUTTON_MIDDLE_DOWN)
				{
					PendingMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_MIDDLE;
					PendingIsMouse = true;
				}
				else if (LHSys::TheSystem.mouse.MouseWheelAccum != 0)
				{
					PendingMouseButton =
						(ControlMouse::MOUSE_CONTROL_BUTTON)(ControlMouse::MOUSE_CONTROL_BUTTON_WHEEL_UP +
					                                         (LHSys::TheSystem.mouse.MouseWheelAccum < 0));
					LHSys::TheSystem.mouse.MouseWheelAccum = 0;
					PendingIsMouse = true;
				}
				else if (!PendingIsMouse)
				{
					break;
				}
				PendingMouse.SetMouseButton(PendingMouseButton);
				PendingMouse.GetDisplayText(keyText);
				GGame::g_game->control_map->GetNameForAction(SelectedAction, text);
				UNICODE_sprintf(box->FindControl(SETUP_MESSAGE_BOX_ID_TEXT)->label, L"%s %s:\n%s",
				                HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER), text,
				                keyText);
				return;
			}
		}
		break;
	case SETUP_MESSAGE_ACTIVATE:
		WaitingForInput = false;
		GGame::g_game->dialog_box_key_binding->InitControls();
		SelectedAction = BINDABLE_ACTION_HELP;
		GGame::g_game->dialog_box_key_binding->InterfaceActive = GGame::g_game->MyInterface()->IsActive();
		box->ActiveWhileOnHold = true;
		return;
	case SETUP_MESSAGE_DEACTIVATE:
		GGame::g_game->control_map->SaveCurrentProfileKeys();
		return;
	case SETUP_MESSAGE_CLICK:
		if (control != NULL)
		{
			switch (control->id)
			{
			case DIALOG_BOX_KEY_BINDING_CONTROL_ID_LIST:
				SelectedAction = (BINDABLE_ACTIONS)((SetupList*)control)->SelectedIndex;
				return;
			case DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS:
				if (box != NULL)
				{
					box->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_LOADDEFAULTS),
					                 MSGBOXSTYLE_OK_CANCEL, DIALOG_BOX_KEY_BINDING_MESSAGE_BOX_ID_LOAD_DEFAULTS);
					box->SetFocusControl(control);
					return;
				}
				break;
			case DIALOG_BOX_KEY_BINDING_CONTROL_ID_BACK:
				GGame::g_game->control_map->SaveCurrentProfileKeys();
				DialogBoxBase::Hide();
				return;
			}
		}
		break;
	case SETUP_MESSAGE_KEY:
		if (control != NULL)
		{
			box->FindControl(DIALOG_BOX_KEY_BINDING_CONTROL_ID_LIST);
			if (WaitingForInput && ControlMap::CanThisKeyBeAssigned((LH_KEY)x) == true)
			{
				if (y & LH_MOD_SHIFT)
				{
					if (x == KB_LSHIFT || x == KB_RSHIFT)
						PendingKey.SetKey((LH_KEY)x, KB_NONE);
					else
						PendingKey.SetKey((LH_KEY)x, KB_LSHIFT);
				}
				else if (y & LH_MOD_CTRL)
				{
					if (x == KB_LCTRL || x == KB_RCTRL)
						PendingKey.SetKey((LH_KEY)x, KB_NONE);
					else
						PendingKey.SetKey((LH_KEY)x, KB_LCTRL);
				}
				else if (y & LH_MOD_ALT)
				{
					if (x == KB_LALT || x == KB_RALT)
						PendingKey.SetKey((LH_KEY)x, KB_NONE);
					else
						PendingKey.SetKey((LH_KEY)x, KB_LALT);
				}
				else
				{
					PendingKey.SetKey((LH_KEY)x, KB_NONE);
				}
				PendingKey.GetDisplayText(keyText);
				GGame::g_game->control_map->GetNameForAction(SelectedAction, text);
				UNICODE_sprintf(box->FindControl(SETUP_MESSAGE_BOX_ID_TEXT)->label, L"%s %s:\n%s",
				                HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER), text,
				                keyText);
				PendingIsMouse = false;
			}
		}
		break;
	}
}
