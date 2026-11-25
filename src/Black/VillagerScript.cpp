#include "GameTimeConstants.h"
#include "Villager.h"

#include "ColourConstants.h" /* For White */
#include "MapCoords.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "DataPath.h"
#include "Game3DObject.h"
#include "Landscape.h"
#include "Rand.h"
#include "ScriptedCamera.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>

static float unused;

bool32_t Villager::IsReadyForNewScriptAction()
{
	return GetTopState() == VILLAGER_STATE_IN_SCRIPT;
}

bool32_t Living::CannotExitState(unsigned char state)
{
	return IsStateExitFunctionSameAs((VILLAGER_STATES)state) || state == VILLAGER_STATE_IN_HAND ||
	       state == VILLAGER_STATE_FLYING;
}

bool32_t Villager::SetupScriptWanderToPos(const MapCoords& pos, float radius, unsigned short min_turns,
                                          unsigned short max_turns)
{
	ScriptWanderCentre.Init(pos);
	ScriptWanderRadius = radius;
	unsigned int max_wander_turns = (min_turns + 1 > max_turns) ? (min_turns + 1) : max_turns;
	WanderArea.x = min_turns;
	WanderArea.z = max_wander_turns;
	return SetupNewScriptWander();
}

bool32_t Villager::SetupNewScriptWander()
{
	MapCoords pos((JustWholeMapXZ)ScriptWanderCentre);
	float     angle = (GAME_FLOAT_RAND(60, TWO_PI));
	float     radius = ScriptWanderRadius;
	float     distance = (GAME_FLOAT_RAND(61, radius));
	GUtils::AddDistanceFromAngle(&pos, angle, distance);
	SetupMoveToWithHug(pos, VILLAGER_STATE_SCRIPT_WANDER_AROUND_POSITION);
	uint32_t minTurns = WanderArea.x;
	int      turns = minTurns + GAME_RAND(65, WanderArea.z - minTurns);
	TurnsUntilNextStateChange = turns;
	return turns;
}

bool32_t Living::ExitNoChangeState(uint8_t state)
{
	if (!IsScriptInterruptableState((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) &&
	    !IsStateForInterface((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) &&
	    !IsStateExitFunctionSameAs((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)))
	{
		return 0;
	}
	return 1;
}

bool32_t Living::EnterScriptWander(uint8_t param_1, uint8_t param_2)
{
	return EnterInScript(param_1, param_2);
}

bool32_t Villager::ScriptWanderAroundPos()
{
	if (data_for_script_remind == NULL)
	{
		data_for_script_remind = DataForScriptRemind::Create();
	}
	int turns = (uint16_t)TurnsUntilNextStateChange;
	TurnsUntilNextStateChange = turns - 1;
	if ((int16_t)turns <= 0)
	{
		SetupNewScriptWander();
	}
	return 1;
}

bool32_t Living::ExitScriptWander(uint8_t state)
{
	return ExitInScript(state);
}

bool32_t Living::EnterPlayAnim(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager != NULL && !villager->IsStateEntryFunctionSameAs(current, destination) &&
	    data_for_script_remind != NULL && data_for_script_remind->OverrideState == destination)
	{
		data_for_script_remind->RememberMe(this);
		MapCoords zero;
		zero.Clear();
		if (villager->goal != zero && !AreWeThere(0.0f))
		{
			data_for_script_remind->field_0x24 = 0;
			data_for_script_remind->OverrideState = 0;
			SetupMoveToPos(goal, destination);
			return 0x23;
		}
		data_for_script_remind->OverrideState = 0;
		LH3DAnim* anim = LH3DAnim::GetPackedAnim(data_for_script_remind->OverrideAnim);
		if (anim != Game3dObject->GetCurrentAnim())
		{
			Game3dObject->SetCurrentAnim(anim);
			Game3dObject->SetCurrentCycleTime(0);
		}
	}
	return 1;
}

#ifndef VERSION_BW1WCI
bool32_t Villager::ScriptPlayAnim()
{
	if ((uint32_t)WanderArea.z > 0)
	{
		WanderArea.z--;
		if ((uint32_t)WanderArea.z > 0)
		{
			PlayAnimThenSetState(VILLAGER_STATE_SCRIPT_PLAY_ANIM, 1);
		}
		else
		{
			PlayAnimThenSetState(VILLAGER_STATE_IN_SCRIPT, 1);
		}
		if (data_for_script_remind == NULL)
		{
			data_for_script_remind = DataForScriptRemind::Create();
		}
	}
	return 1;
}
#endif

bool32_t Living::ExitPlayAnim(uint8_t state)
{
	return ExitInScript(state);
}

#ifndef VERSION_BW1WCI
bool32_t Villager::IsScriptAnimationComplete()
{
	uint8_t state = GetTopState();
	if (state == VILLAGER_STATE_WAIT_FOR_ANIMATION)
	{
		return false;
	}
	if (state == VILLAGER_STATE_SCRIPT_PLAY_ANIM)
	{
		return WanderArea.z == 0;
	}
	return true;
}
#endif

uint32_t Villager::ScriptAnimation()
{
	return WanderArea.x;
}

bool32_t Villager::WeakOnGround()
{
	return true;
}

bool32_t Villager::ScriptGoAndMoveAlongPath()
{
	if (AreWeThere(0.0f))
	{
		SetupMoveAlongPath((SCRIPT_PATH)data_path->TrackNo, VILLAGER_STATE_IN_SCRIPT, GetWalkPathPercentage(),
		                   data_path->EndPercentage, data_path->Reverse);
		return true;
	}
	LHPoint position;
	LHPoint focus;
	if (data_path->Reverse)
	{
		data_path->scripted_camera->GetPositionAndFocus((long)data_path->Frame, &focus, &position);
	}
	else
	{
		data_path->scripted_camera->GetPositionAndFocus(
			(long)(data_path->scripted_camera->GetDuration() - data_path->Frame), &focus, &position);
	}
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(position, coords);
	SetupMoveToPos(coords, VILLAGER_STATE_SCRIPT_GO_AND_MOVE_ALONG_PATH);
	return true;
}
