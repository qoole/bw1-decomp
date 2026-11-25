#include "HelpProfile.h"

#include "Camera.h"         /* For GCamera */
#include "CameraModeNew3.h" /* For CameraModeNew3 */
#include "Game.h"           /* For GGame */
#include "Global.h"         /* For GGlobal */
#include "alexmfc.h"        /* For SetupBox::Showing */
#include "camerahelp.h"     /* For CameraHelp */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHLoadData, LHSaveData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */

#define HELP_PROFILE_DEBUG_CATEGORY 9
#define HELP_PROFILE_DRAW_X         500
#define HELP_PROFILE_DRAW_Y         24
#define HELP_PROFILE_TURN_TIME      100

static const float HELP_PROFILE_CLOSE_DISTANCE = 15.0f;
static const float HELP_PROFILE_LAND_PITCH = 0.55f;
static const float HELP_PROFILE_SKY_PITCH = -0.3f;

static char* EventNames[_HELP_EVENT_TYPE_COUNT] = {
	"Dummy",                    //
	"Hand Move",                //
	"Pick up",                  //
	"Catch",                    //
	"Throw",                    //
	"Give",                     //
	"Supply",                   //
	"Sacrifice",                //
	"Tap",                      //
	"Cast spell",               //
	"Cast Creature Spell",      //
	"Cast All",                 //
	"Get Spell",                //
	"Stop spell",               //
	"Repeat Gesture",           //
	"Select Gesture",           //
	"Stage Gesture",            //
	"Get spell Gesture",        //
	"Power up Gesture",         //
	"Gesture Creature Special", //
	"Gesture Cancel Power up",  //
	"Gesture Cancel Select",    //
	"Gesture Cancel Held",      //
	"Gesture On Cast",          //
	"Gesture Total",            //
	"Rotate",                   //
	"Rotate CW",                //
	"Rotate CCW",               //
	"Pitch",                    //
	"Zoom",                     //
	"Double Click Pos",         //
	"Double Click Object",      //
	"Zoom To Citadel",          //
	"Drag",                     //
	"Reminder",                 //
	"Script Activate",          //
	"Fight Block",              //
	"Fight Attack",             //
	"Fight Spell",              //
	"Fight Step",               //
	"Attach Leash",             //
	"Detach Leash",             //
	"Help Query",               //
	"All Interface",            //
	"Look at land",             //
	"Look at land To Close",    //
	"Look at Sky",              //
	"Focus Leash",              //
	"All Events",               //
};

HelpProfile* HelpProfile::Create()
{
	return NEW(70) HelpProfile();
}

void HelpProfile::Init()
{
	SetToZero();
}

void HelpProfile::ProcessSpecialTriggers()
{
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (mode != NULL)
	{
		if (mode->ScreenCentreHit)
		{
			Trigger(HELP_EVENT_TYPE_44);
			if (mode->HeadingDistance < HELP_PROFILE_CLOSE_DISTANCE &&
			    GGame::g_game->GetCamera()->CalculatePitch() > HELP_PROFILE_LAND_PITCH)
			{
				Trigger(HELP_EVENT_TYPE_45);
			}
		}
		else if (GGame::g_game->GetCamera()->CalculatePitch() < HELP_PROFILE_SKY_PITCH)
		{
			Trigger(HELP_EVENT_TYPE_46);
		}
	}
}

void HelpProfile::Process()
{
	if (GGame::g_game->Paused)
	{
		return;
	}
	if (GGame::g_game->help_system->WideScreen && GGame::g_game->help_system->WideScreenControl)
	{
		return;
	}
	if (SetupBox::Showing)
	{
		return;
	}
	ProcessSpecialTriggers();
	for (int i = 0; i < _HELP_EVENT_TYPE_COUNT; i++)
	{
		accumulators[i].UpdateAverage();
	}
	AccumulatedTime += HELP_PROFILE_TURN_TIME;
	CameraHelp::ResetTriggers();
}

void HelpProfile::Trigger(HELP_EVENT_TYPE type)
{
	if (GGame::g_game->Paused)
	{
		return;
	}
	if (GGame::g_game->help_system->WideScreen && GGame::g_game->help_system->WideScreenControl)
	{
		return;
	}
	accumulators[type].Trigger();
	if (type >= HELP_EVENT_TYPE_14 && type <= HELP_EVENT_TYPE_23)
	{
		accumulators[HELP_EVENT_TYPE_24].Trigger();
	}
	if (type >= HELP_EVENT_TYPE_1 && type <= HELP_EVENT_TYPE_42)
	{
		accumulators[HELP_EVENT_TYPE_43].Trigger();
	}
	if (type >= HELP_EVENT_TYPE_9 && type <= HELP_EVENT_TYPE_11)
	{
		accumulators[HELP_EVENT_TYPE_11].Trigger();
	}
	accumulators[HELP_EVENT_TYPE_48].Trigger();
}

void HelpProfile::SetToZero()
{
	for (int i = 0; i < _HELP_EVENT_TYPE_COUNT; i++)
	{
		accumulators[i].Reset();
	}
	CameraHelp::ResetStats(false);
}

void HelpProfile::Draw()
{
	int y = HELP_PROFILE_DRAW_Y;
	if (GGlobal::Global.debug.CategoryEnabled[HELP_PROFILE_DEBUG_CATEGORY])
	{
		for (unsigned int i = 0; i < _HELP_EVENT_TYPE_COUNT; i++)
		{
			accumulators[i].Draw(EventNames[i], HELP_PROFILE_DRAW_X, y);
			y += accumulators[i].GetDrawHeight();
		}
		CameraHelp::DrawStats(HELP_PROFILE_DRAW_X, y);
	}
}

int HelpProfile::GetMouseType()
{
	if (LHSys::TheSystem.mouse.GetMouseWheelPresent())
	{
		return 2;
	}
	return LHSys::TheSystem.mouse.GetNumberOfButtons() > 2;
}

bool32_t HelpProfile::Save(GameOSFile& file)
{
	SaveToProfile();
	return true;
}

bool32_t HelpProfile::Load(GameOSFile& file)
{
	LoadFromProfile();
	return true;
}

void HelpProfile::LoadFromProfile()
{
	char path[0x400];
	GGame::g_game->path_creator.UpdateCurrentProfile();
	GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, "\\helpstats.dat");
	LHLoadData(path, accumulators, sizeof(accumulators), NULL);
}

void HelpProfile::SaveToProfile()
{
	char path[0x400];
	GGame::g_game->path_creator.UpdateCurrentProfile();
	GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, "\\helpstats.dat");
	LHSaveData(path, accumulators, sizeof(accumulators), NULL);
}
