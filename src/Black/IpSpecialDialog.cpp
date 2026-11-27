#include <winsock2.h> /* First, as <ddraw.h> in LH3DText.h includes <windows.h> */

#include "IpSpecialDialog.h"

#include <string.h> /* For strcpy */
#include <wchar.h>  /* For wcscpy, wcsncpy */

#include <Lionhead/LH3DLib/development/LH3DText.h>    /* For CHAR2WCHAR */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>          /* For LHVersion::GetModuleChecksum */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetTypes.h> /* For LHLocalLobbyInfo */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>  /* For LHNetUser */

#include "MPFEChannelDetails.h" /* For MPFEChannelDetails */

static MPFEChannelDetails* Channel;

#include "ColourConstants.h" /* For White */
#include "GameTimeConstants.h"

#include "alexmfc.h"              /* For SetupBox */
#include "BWLan.h"                /* For BW_LAN_LISTENER_PORT */
#include "FrontEnd.h"             /* For WCHAR2CHAR */
#include "HelpText.h"             /* For HelpTextDataBase */
#include "LayerCommunication.h"   /* For LayerCommunication */
#include "LHNetBase.h"            /* For class LHNetBase */
#include "MPFEConnectionStatus.h" /* For MPFEConnectionStatus */
#include "MPFEConnectionType.h"   /* For MPFEConnectionType */
#include "MPFEData.h"             /* For MPFEData */

inline wchar_t* IPSpecialDialog::GetReplyText()
{
	return ReplyEdit->label;
}

// BW1W120 006347e0 BW1M119 011165b0
void SpecialMessageCallback(wchar_t* text);

IPSpecialDialog* IPSpecialDialog::Instance;

void TimIPSpecial(wchar_t* text, void* data)
{
	wcscpy(IPSpecialDialog::Instance->MessageText->label, text);
	IPSpecialDialog::Instance->Show();
	IP_SPECIAL_DIALOG_MODE mode = (IP_SPECIAL_DIALOG_MODE)(int)data;
	IPSpecialDialog::Instance->Mode = mode;
	if (mode == IP_SPECIAL_DIALOG_MODE_TEXT_REPLY)
	{
		IPSpecialDialog::Instance->ReplyEdit->Hide(false);
		IPSpecialDialog::Instance->NoButton->Hide(true);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(SETUP_MESSAGE_BOX_TEXT_OK));
	}
	else if (mode == IP_SPECIAL_DIALOG_MODE_YES_NO)
	{
		IPSpecialDialog::Instance->ReplyEdit->Hide(true);
		IPSpecialDialog::Instance->NoButton->Hide(false);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(SETUP_MESSAGE_BOX_TEXT_YES));
	}
	else
	{
		IPSpecialDialog::Instance->ReplyEdit->Hide(false);
		IPSpecialDialog::Instance->NoButton->Hide(false);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(SETUP_MESSAGE_BOX_TEXT_YES));
	}
}

// BW1W120 005dd460 BW1M119 01107f20
IPSpecialDialog::IPSpecialDialog()
{
	YesButton = NULL;
	NoButton = NULL;
	ReplyEdit = NULL;
	MessageText = NULL;
	JoinedRoom = false;
}

IPSpecialDialog::~IPSpecialDialog() {}

void IPSpecialDialog::Init(uint32_t width, uint32_t height,
                           void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(width, height, callback);
	MessageText =
		NEW(56) SetupStaticText(IP_SPECIAL_DIALOG_CONTROL_ID_MESSAGE, 50, 190, 650, 100, L"", TEXTJUSTIFY_CENTRE_BREAK);
	YesButton = NEW(57) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_YES, 580, 350, 100, 50, CHAR2WCHAR("YES"), 0);
	NoButton = NEW(58) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_NO, 120, 350, 100, 50, CHAR2WCHAR("NO"), 0);
	ReplyEdit = NEW(59) SetupEdit(IP_SPECIAL_DIALOG_CONTROL_ID_REPLY, 100, 285, 580, 50, CHAR2WCHAR(" "), true);
	ReplyEdit->MaxLength = 100;
	MessageText->text_size = 28;
}

void IPSpecialDialog::Destroy()
{
	DialogBoxBase::Destroy();
}

void IPSpecialDialog::InitControls()
{
	NoButton->Hide(false);
	ReplyEdit->MaxLength = 100;
	ReplyEdit->label[0] = L'\0';
	ReplyEdit->label[1] = L'\0';
	setup_box->SetFocusControl(ReplyEdit);
}

void __stdcall IPSpecialDialog::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	char hostName[256];

	switch (event)
	{
	case SETUP_MESSAGE_UPDATE:
		if (box->FocusedWidget == NULL && !SetupThing::MouseCaptured && !SetupThing::RightClicked)
			box->SetFocusControl(Instance->ReplyEdit);
		break;
	case SETUP_MESSAGE_ACTIVATE:
		Instance->InitControls();
		break;
	case SETUP_MESSAGE_CHAR:
		if (x == VK_RETURN)
		{
			if (y != 0)
				break;
			if (box->FocusedWidget == Instance->ReplyEdit)
			{
				box->SetFocusControl(Instance->YesButton);
				break;
			}
			control = Instance->YesButton;
		}
		else if (x == VK_ESCAPE)
		{
			if (y != 0)
				break;
			control = Instance->NoButton;
		}
		else
		{
			break;
		}
	case SETUP_MESSAGE_CLICK:
		if (Instance->Mode == IP_SPECIAL_DIALOG_MODE_YES_NO)
		{
			if (control->id == IP_SPECIAL_DIALOG_CONTROL_ID_YES)
				SpecialMessageCallback(CHAR2WCHAR("YES"));
			if (control->id == IP_SPECIAL_DIALOG_CONTROL_ID_NO)
				SpecialMessageCallback(CHAR2WCHAR("NO"));
			DialogBoxBase::Hide();
			break;
		}
		if (Instance->Mode == IP_SPECIAL_DIALOG_MODE_TEXT_REPLY)
		{
			SpecialMessageCallback(Instance->ReplyEdit->label);
			DialogBoxBase::Hide();
			break;
		}
		switch (control->id)
		{
		case IP_SPECIAL_DIALOG_CONTROL_ID_YES: {
			gethostname(hostName, 128);
			LHNetBase::Instance.User->Login(hostName, NULL);
			MPFEConnectionStatus::Status.SetConnection(MPFEConnectionType::GetLANConnection());
			MPFEData::Data.Reset();
			wcsncpy(MPFEData::Data.LocalPlayerName, CHAR2WCHAR(hostName), MPFEData::PLAYER_NAME_SIZE - 1);
			DialogBoxBase::Hide();
			DialogBoxBase::HideAll();

			static LHLocalLobbyInfo lobbyInfo;
			strcpy(hostName, WCHAR2CHAR(Instance->GetReplyText()));
			LHTransportInfo broadcastListener((LH_TRANSPORT_TYPE)0);
			LHTransportInfo connectionAcceptor(WCHAR2CHAR(Instance->GetReplyText()), BW_LAN_LISTENER_PORT);
			lobbyInfo.Initialise(hostName, &connectionAcceptor, &broadcastListener, NULL,
			                     LH_USER_ID::CATEGORY_LOBBY_SERVER, false);
			if (Channel != NULL)
				delete Channel;
			Channel = NEW(173) MPFEChannelDetails(Instance->GetReplyText(), false, 0, false, NULL,
			                                      LHVersion::GetModuleChecksum(), &lobbyInfo, MPFE_MAX_PLAYERS_UNKNOWN);
			MPFEData::Data.CurrentChannel = Channel;
			Instance->JoinedRoom = false;
			LayerCommunication::Connected = true;
			MPFEData::Data.Layer->CreateOrJoinRoom(Instance->GetReplyText(), L"", Channel);
			if (!Instance->JoinedRoom)
			{
				DialogBoxBase::HideAll();
				Instance->Show();
			}
			break;
		}
		case IP_SPECIAL_DIALOG_CONTROL_ID_NO:
			DialogBoxBase::Hide();
			break;
		}
		break;
	}
}
