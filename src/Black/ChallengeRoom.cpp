#include "ChallengeRoom.h"

#include <string.h> /* For strcpy */

#include "ColourConstants.h"   /* For White */
#include "Camera.h"            /* For class GCamera */
#include "ControlMap.h"        /* For struct ControlMap */
#include "GameOSFile.h"        /* For class GameOSFile */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Script.h"            /* For class GScript */

TempleChallenge::TempleChallenge(uint16_t challenge_id, char* script_name, uint32_t help_text, float alignment,
                                 float success, const LHPoint& position, const LHPoint& focus, uint32_t num_values,
                                 void** values, VMType* types)
{
	ChallengeId = challenge_id;
	SetupValues(script_name, help_text, alignment, success, position, focus, num_values, values, types);
	StartTurn = GGame::g_game->data.GameTurn;
	IsNew = true;
}

TempleChallenge::TempleChallenge(GameOSFile& file)
{
	LoadChallenge(file);
}

TempleChallenge::~TempleChallenge() {}

void TempleChallenge::SetupValues(char* script_name, uint32_t help_text, float alignment, float success,
                                  const LHPoint& position, const LHPoint& focus, uint32_t num_values, void** values,
                                  VMType* types)
{
	if (script_name != NULL)
	{
		strcpy(ScriptName, script_name);
	}
	else
	{
		ScriptName[0] = '\0';
	}
	HelpText = help_text;
	Success = success;
	Alignment = alignment;
	Position = position;
	Focus = focus;
	NumValues = num_values;
	for (uint32_t i = 0; i < num_values; i++)
	{
		Values[i] = values[i];
		Types[i] = types[i];
	}
	ChallengeRoom::AddThingReferences(this);
	if (IsComplete())
	{
		CompleteTurn = GGame::g_game->data.GameTurn;
	}
}

LHPoint TempleChallenge::GetPosition() const
{
	return Position;
}

LHPoint TempleChallenge::GetFocus() const
{
	return Focus;
}

float TempleChallenge::GetSuccess() const
{
	return Success;
}

uint32_t TempleChallenge::GetHelpText() const
{
	return HelpText;
}

uint32_t TempleChallenge::GetStartTurn() const
{
	return StartTurn;
}

uint32_t TempleChallenge::GetCompleteTurn() const
{
	return CompleteTurn;
}

bool32_t TempleChallenge::IsComplete() const
{
	return Success == 1.0;
}

void TempleChallenge::StartScript(int param_1)
{
	for (int i = NumValues - 1; i >= 0; i--)
	{
		GScript::PUSH(Values[i], Types[i]);
	}
	if (GGame::g_game->control_map->CameraControlEnabled && param_1 && GGame::g_game->control_map->NormalInterface)
	{
		GGame::g_game->GetCamera()->SetPositionAndFocus(Position, Focus);
	}
	GGame::g_game->script->StartScript(ScriptName);
}

void TempleChallenge::SaveChallenge(GameOSFile& file)
{
	file.WriteIt(ChallengeId);
	file.WriteArray(ScriptName, 0x40);
	file.WriteIt(HelpText);
	file.WriteIt(Success);
	file.WriteIt(Alignment);
	file.WriteIt(Position);
	file.WriteIt(Focus);
	file.WriteIt(StartTurn);
	file.WriteIt(CompleteTurn);
	file.WriteIt(NumValues);
	file.WriteArray(Values, NumValues);
	file.WriteArray(Types, NumValues);
	file.WriteIt(IsNew);
}

void TempleChallenge::LoadChallenge(GameOSFile& file)
{
	file.ReadIt(ChallengeId);
	file.ReadArray(ScriptName);
	file.ReadIt(HelpText);
	file.ReadIt(Success);
	file.ReadIt(Alignment);
	file.ReadIt(Position);
	file.ReadIt(Focus);
	file.ReadIt(StartTurn);
	file.ReadIt(CompleteTurn);
	file.ReadIt(NumValues);
	file.ReadArray(Values);
	file.ReadArray(Types);
	file.ReadIt(IsNew);
}
