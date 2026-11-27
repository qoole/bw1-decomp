#include "ColourConstants.h" /* For White */
#include "Script.h"

static float unused;

#include "Game.h"
#include "Landscape.h"
#include "Player.h"
#include "PlayerComputer.h"
#include "ScriptDLL.h"

// BW1W120 006eec20 BW1M119 inlined
void ActivateComputerPlayer(GComputerPlayer* computer_player);

// BW1W120 inlined BW1M119 inlined
static inline GComputerPlayer* GetScriptComputerPlayer(uint32_t player_index)
{
	GPlayer* player = GGame::g_game->GetPlayer(player_index);
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		if (computerPlayer != NULL)
		{
			return computerPlayer;
		}
		GScript::ScriptErrorMessage("Jonty - No computer player");
	}
	return NULL;
}

void GScript::GetComputerPlayer()
{
	float            scriptPlayer = g_scriptDLL->FLOAT_POP();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer == NULL)
	{
		ScriptErrorMessage("Could not get computer player!");
		g_scriptDLL->PUSH(NULL, VMType_OBJECT);
		return;
	}
	uint32_t id = AddScriptGameThing(computerPlayer, false);
	g_scriptDLL->PUSH((void*)id, VMType_OBJECT);
}

void GScript::MoveComputerPlayer()
{
	bool32_t withPause = g_scriptDLL->ULONG_POP();
	float    pauseTime = g_scriptDLL->FLOAT_POP();
	LHPoint  point;
	g_scriptDLL->POINT_POP(point);
	float            scriptPlayer = g_scriptDLL->FLOAT_POP();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer == NULL)
	{
		return;
	}
	ActivateComputerPlayer(computerPlayer);
	if (withPause)
	{
		computerPlayer->ForceComputerPlayerToMoveToPointAndPause(point, pauseTime);
	}
	else
	{
		computerPlayer->ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(point, pauseTime);
	}
}

void GScript::SetComputerPlayerPos()
{
	bool32_t withPause = g_scriptDLL->ULONG_POP();
	LHPoint  point;
	g_scriptDLL->POINT_POP(point);
	float            scriptPlayer = g_scriptDLL->FLOAT_POP();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer == NULL)
	{
		return;
	}
	if (withPause)
	{
		computerPlayer->ForceComputerPlayerToPointAndPause(point);
	}
	else
	{
		computerPlayer->ForceComputerPlayerToPointAndPauseDirectY(point);
	}
}

void GScript::GetComputerPlayerPos()
{
	float   scriptPlayer = g_scriptDLL->FLOAT_POP();
	LHPoint point;
	point.SetNull();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer != NULL)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(computerPlayer->GetHandPos(), point);
	}
	g_scriptDLL->POINT_PUSH(point);
}

void GScript::SetComputerPaused()
{
	float            scriptPlayer = g_scriptDLL->FLOAT_POP();
	bool32_t         pause = g_scriptDLL->ULONG_POP();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer == NULL)
	{
		return;
	}
	computerPlayer->Pause(pause);
}

void ActivateComputerPlayer(GComputerPlayer* computer_player)
{
	computer_player->Active = true;
	if (computer_player->Paused)
	{
		computer_player->Pause(false);
	}
}

void GScript::ComputerPlayerReady()
{
	float            scriptPlayer = g_scriptDLL->FLOAT_POP();
	GComputerPlayer* computerPlayer = GetScriptComputerPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)scriptPlayer));
	if (computerPlayer == NULL)
	{
		g_scriptDLL->PUSH((void*)false, VMType_BOOLEAN);
		return;
	}
	bool32_t ready = !computerPlayer->ActionState->IsBusy();
	g_scriptDLL->PUSH((void*)ready, VMType_BOOLEAN);
}

void GScript::SetComputerPlayerOnOff()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	bool32_t active = g_scriptDLL->ULONG_POP();
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		if (computerPlayer != NULL)
		{
			computerPlayer->Active = active;
		}
		else
		{
			ScriptErrorMessage("No computer player");
		}
	}
	else
	{
		ScriptErrorMessage("No player");
	}
}

void GScript::SetComputerPlayerPersonality()
{
	float      value = g_scriptDLL->FLOAT_POP();
	ScriptDLL* dll = g_scriptDLL;
	char*      name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetPersonality(name, value);
	}
}

void GScript::SetComputerPlayerSuppression()
{
	float      value = g_scriptDLL->FLOAT_POP();
	ScriptDLL* dll = g_scriptDLL;
	char*      name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetSuppression(name, value);
	}
}

void GScript::ForceComputerPlayerAction()
{
	GameThingWithPos* target = GetScriptGameThing(g_scriptDLL->THING_OR_NULL_POP());
	GameThingWithPos* object = GetScriptGameThing(g_scriptDLL->THING_OR_NULL_POP());
	ScriptDLL*        dll = g_scriptDLL;
	char*             name = dll->STRING(dll->ULONG_POP());
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->ForceAction(name, object, target, 1.0f);
	}
}

void GScript::QueueComputerPlayerAction()
{
	GameThingWithPos* target = GetScriptGameThing(g_scriptDLL->THING_OR_NULL_POP());
	GameThingWithPos* object = GetScriptGameThing(g_scriptDLL->THING_OR_NULL_POP());
	ScriptDLL*        dll = g_scriptDLL;
	char*             name = dll->STRING(dll->ULONG_POP());
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->QueueAction(name, object, target);
	}
}

void GScript::ReleaseComputerPlayer()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->Pause(false);
	}
}

void GScript::SetComputerPlayerSpeed()
{
	float    speed = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetSpeedInMetres(speed, true);
	}
}

void GScript::LoadComputerPlayerPersonalltyFile()
{
	ScriptDLL* dll = g_scriptDLL;
	char*      fileName = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && fileName != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->LoadPersonalltyTree(fileName);
	}
}

void GScript::SaveComputerPlayerPersonalltyFile()
{
	ScriptDLL* dll = g_scriptDLL;
	char*      fileName = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && fileName != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SavePersonalltyTree(fileName);
	}
}

void GScript::SetComputerPlayerPersonalltyAttitude()
{
	float    attitude = g_scriptDLL->FLOAT_POP();
	GPlayer* otherPlayer =
		GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL && otherPlayer != NULL)
	{
		player->ComputerPlayer->SetAttitudeToPlayer(otherPlayer, attitude * 2.0f);
	}
}

void GScript::GetComputerPlayerPersonalltyAttitude()
{
	GPlayer* otherPlayer =
		GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	float    attitude = 0.0f;
	if (player != NULL && player->ComputerPlayer != NULL && otherPlayer != NULL)
	{
		attitude = player->ComputerPlayer->GetAttitudeToPlayer(otherPlayer) * 0.5f;
	}
	g_scriptDLL->FLOAT_PUSH(attitude);
}

void GScript::ClearComputerPlayerActions()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer((uint32_t)g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->ClearActionAndQueue();
	}
}
