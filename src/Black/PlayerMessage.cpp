#include "PlayerMessage.h"

#include <stdlib.h> /* For free */
#include <string.h> /* For strdup, strtok */

#include <Lionhead/LH3DLib/development/LH3DMenu.h>    /* For input_message */
#include <Lionhead/LHDLL/ver1.0/LHDLL.h>              /* For class LHDLL */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h> /* For class LHNetEvent */

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */

PlayerMessage* PlayerMessage::Create(Prss* parent, int player)
{
	PlayerMessage* message = NEW(23) PlayerMessage(player);
	message->Parent = parent;
	message->Sub = NULL;
	message->Active = true;
	input_message(message, -1, "talk", PLAYER_MESSAGE_INPUT_LENGTH, NULL, 0);
	return message;
}

Prss* PlayerMessage::ProcessTurn()
{
	if (Sub == NULL)
	{
		delete this;
		return NULL;
	}
	ProcessSubProcess();
	return this;
}

void PlayerMessage::Display()
{
	DisplaySubProcess();
}

void PlayerMessage::ClickFunction(int id, int button, int data) {}

void PlayerMessage::StringFunction(long id, char* text, int data)
{
	if (text[0] != '\0' && GGame::g_game->language.Dll != NULL)
	{
		GGame::g_game->language.Dll->Write(LHNetEvent::VCreate(LH_DLL_MESSAGE_TYPE_STRING, LHDLL::_message, text));
		GGame::g_game->language.Dll->LookIn();
		LHNetEvent* event = GGame::g_game->language.Dll->Read(INFINITE);
		event->VDecode(LH_DLL_MESSAGE_TYPE_STRING, LHDLL::_message, &text);
		char* copy = _strdup(text);
		char* line = strtok(text, "\n");
		while (line != NULL)
		{
			line = strtok(NULL, "\n");
		}
		free(copy);
	}
}
