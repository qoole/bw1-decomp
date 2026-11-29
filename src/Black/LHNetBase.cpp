#include "ColourConstants.h"
#include "GameTimeConstants.h"

#include "LHNetBase.h"

#include <ctype.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHLobby.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHTransport.h>

#include <chlasm/HelpTextEnums.h>

#include <GameSpy/src/GameSpy/Peer/peer.h>

#include "alexmfc.h"
#include "DialogBoxBase.h"
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "Game.h"
#include "HelpText.h"
#include "PlayerProfile.h"
#include "PlayerSymbol.h"

static char* CreatureMindDirectory = ".\\Scripts\\CreatureMind\\";

SetupBox* LHNetBase::GenericMessageBox = NEW(16) SetupBox(0, 0);

// BW1W120 005ea6b0 BW1M119 0137eab0
void __stdcall messagebox_generic_callback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_CLICK)
	{
		DialogBoxBase::RestoreSetupBox();
		SetupBox::WantKey = false;
	}
}

// BW1W120 005ea6d0 BW1M119 0137ea10
void LHMessageBox(char16_t* text, MSGBOXSTYLE style, void* callback)
{
	if (callback == NULL)
	{
		callback = messagebox_generic_callback;
	}
	LHNetBase::GenericMessageBox->Callback = (void(__stdcall*)(int, SetupBox*, SetupControl*, int, int))callback;
	SetupBox::SetCurrentActiveBox(LHNetBase::GenericMessageBox);
	LHNetBase::GenericMessageBox->MessageBoxA(text, style, 0);
}

LHNetBase LHNetBase::Instance;

// BW1W120 005ea750 BW1M119 0137e980
void RunWebPage(const char* url)
{
	ShellExecuteA(LHSys::GetScreen().MsWindowHandle, "open", url, NULL, NULL, SW_SHOWNORMAL);
}

// BW1W120 005ea7b0 BW1M119 0137e780
LHNetBase::LHNetBase()
{
	ClearAllData();
	DWORD size = 100;
	GetUserNameA(UserName, &size);
	User = NEW(88) LHNetUser;
	Lobby = NEW(89) LHLobby;
	InternetLobby = NEW(90) LHLobby;
	RemoteLobby = NEW(91) LHLobby;
	Transport = LHTransport::Create(LH_TRANSPORT_TYPE_UDP);
	LHTransportInfo info(LH_TRANSPORT_DEFAULT_PORT);
	Transport->Open(NULL, NULL, &info);
	LHNetEvent::UserFileDirectory = CreatureMindDirectory;
}

// BW1W120 005ea920 BW1M119 0137e680
LHNetBase::~LHNetBase()
{
	delete User;
	delete Lobby;
	delete InternetLobby;
	delete RemoteLobby;
	LHTransport::Destroy(Transport);
}

// BW1W120 005ea980 BW1M119 0137e440
void LHNetBase::Shutdown()
{
	if (Session != NULL)
	{
		Session->MigrateHost();
	}
	if (Session != NULL)
	{
		Session->Close();
	}
	if (Session != NULL && Session->Fake)
	{
		LHSession::Destroy(Session);
	}
	Session = NULL;
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby != NULL)
	{
		CurrentLobby->Close();
	}
	delete Lobby;
	delete RemoteLobby;
	delete InternetLobby;
	User->Logout();
	delete User;
	User = NEW(119) LHNetUser;
	Channel = NULL;
	CurrentLobby = NULL;
	Lobby = NEW(122) LHLobby;
	InternetLobby = NEW(123) LHLobby;
	RemoteLobby = NEW(124) LHLobby;
	GGame::g_game->network.Close();
	if (Peer != NULL)
	{
		peerShutdown(Peer);
	}
	Peer = NULL;
	LHLobby::GameRunning = false;
}

// BW1W120 005eab10 BW1M119 0137e360
void LHNetBase::SendSpecial(char16_t* text)
{
	char* message = WCHAR2CHAR(text);
	if (message[0] == '!' && message[1] == 'S' && message[2] == 'G' && message[3] == 'R' && message[4] == 'B')
	{
		Chat(0, text, NULL);
	}
}

// BW1W120 005eab60 BW1M119 0137e260
char16_t* LHNetBase::AdjustMessage(char16_t* text)
{
	if (text == NULL)
	{
		return text;
	}
	if (*text == '!')
	{
		text++;
	}
	if (*text == 'S')
	{
		text++;
	}
	if (*text == 'G')
	{
		text++;
	}
	if (*text == 'R')
	{
		text++;
	}
	if (*text == 'B')
	{
		text++;
	}
	if (*text == 'O')
	{
		text++;
	}
	if (*text == 'N')
	{
		text++;
		for (int i = 0; *text != '#' && i < 19 && *text != '\0'; i++)
		{
			text++;
		}
	}
	if (*text == '#')
	{
		text++;
	}
	return text;
}

// BW1W120 005eb020 BW1M119 0137dba0
void LHNetBase::RequestOnlineStatus(unsigned long count, unsigned long* user_ids, LHTransportInfo* transport_info)
{
	if (Transport != NULL && Transport->IsConnected())
	{
		LHNetEvent*     net_event = LHNetEvent::CreateSimple(LH_NETEVENT_TYPE_LOBBY_BROADCAST_REQUEST_ONLINE_STATUS,
		                                                     User->GetID(), count * sizeof(unsigned long), user_ids);
		LHTransportInfo info(transport_info->GetIP(), LH_TRANSPORT_DEFAULT_PORT);
		net_event->SetUDPinfo(&info);
		UDPSend(net_event);
	}
}

// BW1W120 005eb430 BW1M119 0137d9d0
void LHNetBase::BroadcastIAmHere()
{
	if (Transport != NULL && Transport->IsConnected())
	{
		UDPSend(LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE, User->GetID(), User->GetName()));
		GatheringBox::SendIAmHereToFriends();
	}
}

// BW1W120 005eb470 BW1M119 0137d870
void LHNetBase::SendIAmHere(LHTransportInfo* transport_info)
{
	if (Transport != NULL && Transport->IsConnected())
	{
		LHNetEvent* net_event =
			LHNetEvent::VCreate(LH_NETEVENT_TYPE_CLIENT_BROADCAST_MESSAGE, User->GetID().Number, User->Name);
		net_event->SetUDPinfo(transport_info);
		UDPSend(net_event);
	}
}

// BW1W120 005eb860 BW1M119 0137d5d0
void __stdcall OKCLCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT && data1 == SETUP_MESSAGE_BOX_ID_OK)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
		GGame::g_game->QuitGameAndGoIntoNetworkLobby();
	}
}

// BW1W120 005eb890 BW1M119 0137d420
LHNetEvent* LHNetBase::Read(unsigned long timeout)
{
	if (Session != NULL)
	{
		if (Session->GetPacketSource() == LH_PACKET_SOURCE_PLAYBACK)
		{
			if (!Session->GetMPPacketSave()->Info.NumberOfSuperPackets)
			{
				LHMessageBox(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_54),
				             MSGBOXSTYLE_SINGLE_BUTTON, NULL);
				Session->GetMPPacketSave()->Info.NumberOfSuperPackets--;
			}
		}
		LHNetEvent* net_event = Session->Read(timeout, (LH_NETEVENT_TYPE)0);
		if (net_event != NULL)
		{
			return net_event;
		}
		if (!Session->IsOpen() || Session->IsDisconnected())
		{
			GGame::RequestorBox->Callback = OKCLCallback;
			SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
			GGame::RequestorBox->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_CONNECTION_LOST),
			                                 MSGBOXSTYLE_SINGLE_BUTTON, 0);
		}
	}
	return NULL;
}

// BW1W120 005ebaa0 BW1M119 0137d1d0
void LHNetBase::ListenForChats()
{
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby != NULL)
	{
		CurrentLobby->Close();
	}
}

// BW1W120 005ebac0 BW1M119 0137d150
void StripOutUnprintable(char* text)
{
	char* out = text;
	for (char* in = text; *in != '\0'; in++)
	{
		if (isprint(*in))
		{
			*out++ = *in;
		}
	}
	*out = '\0';
}

// BW1W120 005ebd20 BW1M119 0137cbc0
int LHNetBase::WaitUntilGameLoopStarted()
{
	while (Session != NULL)
	{
		LHNetEvent* net_event = Session->Read(INFINITE, (LH_NETEVENT_TYPE)0);
		if (net_event == NULL || Session->IsDisconnected())
		{
			break;
		}
		if (net_event->GetType() == (LH_NETEVENT_TYPE)0x1772)
		{
			Session->GetPacketSource();
		}
		if (net_event->GetType() == (LH_NETEVENT_TYPE)0x1772)
		{
			return LH_OK;
		}
	}
	return -1;
}
