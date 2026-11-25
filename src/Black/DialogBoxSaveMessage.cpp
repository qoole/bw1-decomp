#include "DialogBoxSaveMessage.h"

#include <wchar.h> /* For wcscpy */

#include <chlasm/HelpTextEnums.h>        /* For HELP_TEXT_* */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "FrontEnd.h" /* For WCHAR2CHAR */
#include "Game.h"
#include "HelpText.h"
#include "SaveGameRoom.h"
#include "ServerLandscapeMap.h"
#include "alexmfc.h"

// BW1W120 00515990 BW1M119 012b99d0
DialogBoxSaveMessage::DialogBoxSaveMessage()
{
	OkButton = NULL;
	CancelButton = NULL;
	NameEdit = NULL;
	MessageText = NULL;
	MapTitle = false;
}

DialogBoxSaveMessage::~DialogBoxSaveMessage() {}

void DialogBoxSaveMessage::Init(uint32_t width, uint32_t height,
                                void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(width, height, callback);
	MessageText = NEW(33) SetupStaticText(
		DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_MESSAGE, 175, 200, 450, 50,
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEMESSAGE),
		TEXTJUSTIFY_CENTRE_BREAK);
	OkButton = NEW(34) SetupButton(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_OK, 250, 350, 100, 50,
	                               HelpTextDataBase::HelpTextDatabase.GetHelpText(SETUP_MESSAGE_BOX_TEXT_OK), 0);
	CancelButton =
		NEW(35) SetupButton(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_CANCEL, 450, 350, 100, 50,
	                        HelpTextDataBase::HelpTextDatabase.GetHelpText(SETUP_MESSAGE_BOX_TEXT_CANCEL), 0);
	NameEdit = NEW(39) SetupEdit(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_NAME, 175, 275, 450, 50, L" ", true);
	NameEdit->MaxLength = 32;
}

void DialogBoxSaveMessage::Destroy()
{
	DialogBoxBase::Destroy();
}

void DialogBoxSaveMessage::InitControls()
{
	wchar_t name[64];

	if (SaveGameRoom::CurrentSlotUsed)
	{
		wcscpy(name, SaveGameRoom::CurrentSaveGame->Name);
		NameEdit->SetText(name);
	}
	else
	{
		NameEdit->SetText(L"");
	}
	if (MapTitle)
	{
		wcscpy(MessageText->label, L"Please enter multiplayer map title");
		CancelButton->Hide(true);
		NameEdit->MaxLength = 512;
	}
	else
	{
		wcscpy(MessageText->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEMESSAGE));
		CancelButton->Hide(false);
		NameEdit->MaxLength = 32;
	}
	setup_box->SetFocusControl(NameEdit);
}

void __stdcall DialogBoxSaveMessage::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	wchar_t name[64];

	switch (event)
	{
	case SETUP_MESSAGE_UPDATE:
		if (box->FocusedWidget == NULL && !SetupThing::MouseCaptured && !SetupThing::RightClicked)
			box->SetFocusControl(GGame::g_game->dialog_box_save_message->NameEdit);
		break;
	case SETUP_MESSAGE_ACTIVATE:
		GGame::g_game->dialog_box_save_message->InitControls();
		break;
	case SETUP_MESSAGE_DEACTIVATE:
		GGame::g_game->dialog_box_save_message->MapTitle = false;
		break;
	case SETUP_MESSAGE_CHAR:
		if (x == VK_RETURN)
		{
			if (y != 0)
				break;
			if (box->FocusedWidget == GGame::g_game->dialog_box_save_message->NameEdit)
			{
				box->SetFocusControl(GGame::g_game->dialog_box_save_message->OkButton);
				break;
			}
			control = GGame::g_game->dialog_box_save_message->OkButton;
		}
		else if (x == VK_ESCAPE)
		{
			if (y != 0)
				break;
			control = GGame::g_game->dialog_box_save_message->CancelButton;
		}
		else
		{
			break;
		}
	case SETUP_MESSAGE_CLICK:
		if (control == NULL)
			break;
		switch (control->id)
		{
		case DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_OK: {
			SetupEdit* edit = (SetupEdit*)box->FindControl(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_NAME);
			if (GGame::g_game->dialog_box_save_message->MapTitle)
			{
				DialogBoxBase::Hide();
				ServerLandscapeMap::SaveServerThumbnail(WCHAR2CHAR(edit->label));
			}
			else
			{
				DialogBoxBase::Hide();
				wcsncpy(name, edit->label, 64);
				wcscpy(SaveGameRoom::SaveGameName, name);
				SaveGameRoom::SaveGame();
			}
			break;
		}
		case DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_CANCEL:
			DialogBoxBase::Hide();
			break;
		}
		break;
	}
}
