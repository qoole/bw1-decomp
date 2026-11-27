#include "HelpSpirit.h"

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "Game.h"
#include "GameThingWithPos.h"
#include "HelpDudeControl.h"
#include "HelpSpiritInfo.h"
#include "HelpSystem.h"
#include "Landscape.h"
#include "MapCoords.h"
#include "Rand.h"

#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For struct LHSys */

#define HELP_SPIRIT_POINT_DISTANCE 8.0f
#define HELP_SPIRIT_POINT_SPEED    5.0f

HelpSpiritInfo HelpSpiritInfo::Infos[HELP_SPIRIT_TYPE_LAST];

static double unused;

HelpSpirit::HelpSpirit(const MapCoords& coords, HELP_SPIRIT_TYPE type) : Object(coords, &HelpSpiritInfo::Infos[type])
{
	Type = type;
}

HelpSpirit* HelpSpirit::Create(const MapCoords& coords, HelpSystem* help_system, HELP_SPIRIT_TYPE type)
{
	HelpSpirit* spirit = NEW(26) HelpSpirit(coords, type);
	if (spirit != NULL)
	{
		HelpDudeControl* control = help_system->DudeControl;
		HelpDude*        helpDude = control->Dudes[GetDude(type)];
		spirit->Game3dObject = (Game3DObject*)helpDude->DrawObject;
	}
	return spirit;
}

void HelpSpirit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
	HelpDude*        helpDude = control->Dudes[GetDude()];
	Game3dObject = (Game3DObject*)helpDude->DrawObject;
}

void HelpSpirit::Eject(bool32_t appear)
{
	LookObject = NULL;
	PointObject = NULL;
	if (appear)
	{
		HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
		control->MakeAppear(GetDude());
	}
	else
	{
		HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
		control->EmitDude(GetDude());
	}
}

void HelpSpirit::InterruptTalking(bool32_t disappear)
{
	HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
	control->InterruptTalking(GetDude(), disappear);
}

bool32_t HelpSpirit::IsEjected() const
{
	return !IsHome();
}

bool32_t HelpSpirit::IsHome() const
{
	HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
	return control->IsHome(GetDude());
}

void HelpSpirit::PlayAnim(float x, float y, ANIMLIST anim, float speed)
{
	HELPDUDE_ENUM dude = GetDude();
	float         width = LHSys::TheSystem.screen.Width();
	float         height = LHSys::TheSystem.screen.Height();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	x *= width;
	y *= height;
	GGame::g_game->help_system->DudeControl->PlayAnimAtPos(dude, x, y, anim, speed);
}

bool32_t HelpSpirit::IsPlayingAnim()
{
	return GGame::g_game->help_system->DudeControl->Dudes[GetDude()]->IsAnimPlaying();
}

void HelpSpirit::Cling(float x, float y)
{
	HELPDUDE_ENUM dude = GetDude();
	x *= LHSys::TheSystem.screen.Width();
	y *= LHSys::TheSystem.screen.Height();
	GGame::g_game->help_system->DudeControl->ClingDude(dude, x, y);
}

void HelpSpirit::Fly(float x, float y)
{
	HELPDUDE_ENUM dude = GetDude();
	x *= LHSys::TheSystem.screen.Width();
	y *= LHSys::TheSystem.screen.Height();
	GGame::g_game->help_system->DudeControl->FlyToPos(dude, x, y);
}

void HelpSpirit::Look(const LHPoint& point)
{
	HELPDUDE_ENUM dude = GetDude();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetLookPoint(dude, point);
	LookObject = NULL;
}

void HelpSpirit::Look(GameThingWithPos* thing)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDude();
		GGame::g_game->help_system->DudeControl->EmitDude(dude);
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, pos);
		GGame::g_game->help_system->DudeControl->SetLookPoint(dude, pos);
		LookObject = thing;
	}
}

void HelpSpirit::Point(const LHPoint& point, bool32_t in_world)
{
	HELPDUDE_ENUM dude = GetDude();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetPoint(dude, point, in_world, HELP_SPIRIT_POINT_DISTANCE,
	                                                  HELP_SPIRIT_POINT_SPEED);
	PointInWorld = in_world;
	PointObject = NULL;
}

void HelpSpirit::Point(const LHCoord& coord)
{
	HELPDUDE_ENUM dude = GetDude();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetPoint(dude, coord);
	PointInWorld = false;
	PointObject = NULL;
}

void HelpSpirit::Point(GameThingWithPos* thing, bool32_t in_world)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDude();
		GGame::g_game->help_system->DudeControl->EmitDude(dude);
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, pos);
		pos.y += thing->GetHeight();
		GGame::g_game->help_system->DudeControl->SetPoint(dude, pos, in_world, HELP_SPIRIT_POINT_DISTANCE,
		                                                  HELP_SPIRIT_POINT_SPEED);
		PointInWorld = in_world;
		PointObject = thing;
	}
}

void HelpSpirit::ClearPointing()
{
	PointObject = NULL;
	HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
	control->ClearPoint(GetDude());
}

void HelpSpirit::ClearLooking()
{
	LookObject = NULL;
	HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
	control->ClearLookPoint(GetDude());
}

void HelpSpirit::ProcessPointAtObject()
{
	if (PointObject != NULL)
	{
		if (!PointObject->IsAvailable())
		{
			ClearPointing();
		}
		else
		{
			LHPoint pos;
			GLandscape::ConvertMapCoordToLandscapePoint(PointObject->Pos, pos);
			pos.y += PointObject->GetHeight();
			HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
			control->SetPoint(GetDude(), pos, PointInWorld, HELP_SPIRIT_POINT_DISTANCE, HELP_SPIRIT_POINT_SPEED);
		}
	}
}

void HelpSpirit::ProcessLookAtObject()
{
	if (LookObject != NULL)
	{
		if (!LookObject->IsAvailable())
		{
			ClearLooking();
		}
		else
		{
			LHPoint pos;
			GLandscape::ConvertMapCoordToLandscapePoint(LookObject->Pos, pos);
			HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
			control->SetPoint(GetDude(), pos, false, HELP_SPIRIT_POINT_DISTANCE, HELP_SPIRIT_POINT_SPEED);
		}
	}
}

void HelpSpirit::Home(bool32_t disappear)
{
	PointObject = NULL;
	LookObject = NULL;
	if (disappear)
	{
		HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
		control->MakeDisappear(GetDude());
	}
	else
	{
		HelpDudeControl* control = GGame::g_game->help_system->DudeControl;
		control->SendHome(GetDude());
	}
}

HELPDUDE_ENUM HelpSpirit::GetDude() const
{
	return Type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}

HELPDUDE_ENUM HelpSpirit::GetDude(HELP_SPIRIT_TYPE type)
{
	return type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}

uint32_t HelpSpirit::Process()
{
	ProcessPointAtObject();
	ProcessLookAtObject();
	return 1;
}

uint32_t HelpSpirit::GetBitterInterruptComment(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return HELP_TEXT_INTERRUPTION_06 + GRand::LocalRand(8);
	}
	return HELP_TEXT_INTERRUPTION_19 + GRand::LocalRand(8);
}

uint32_t HelpSpirit::GetInterruptCough(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return HELP_TEXT_INTERRUPTION_01 + GRand::LocalRand(5);
	}
	return HELP_TEXT_INTERRUPTION_14 + GRand::LocalRand(5);
}
