#include "CreatureAttitudeConstants.h" /* For AttitudeFeedbackDecay */
#include "GameTimeConstants.h"
#include "CreaturePen.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include "Citadel.h"
#include "ColourConstants.h" /* For White */
#include "CreaturePenInfo.h"
#include "PlannedCreaturePen.h"
#include "Player.h"
#include "Script.h"
#include "Setup.h"

GCreaturePenInfo GCreaturePenInfo::Infos[5];

CreaturePen::CreaturePen(const MapCoords& coords, const GCreaturePenInfo* info, Citadel* citadel, float y_angle,
                         float scale, float percent_built, bool32_t under_construction)
	: CitadelPart(coords, info, citadel, y_angle, scale, percent_built, under_construction)
{
	field_0x94 = 0;
	field_0x90 = 0;
	GetCitadel()->CreaturePenList.AddToFirst(this);
}

CreaturePen::~CreaturePen()
{
	GetCitadel()->CreaturePenList.Remove(this);
}

CreaturePen* CreaturePen::Create(const MapCoords& coords, const GCreaturePenInfo* info, Citadel* citadel, float y_angle,
                                 float scale, float percent_built, bool32_t under_construction)
{
	CreaturePen* pen = NEW(36) CreaturePen(coords, info, citadel, y_angle, scale, percent_built, under_construction);
	if (pen != NULL)
	{
		pen->CallVirtualFunctionsForCreation(coords);
	}
	return pen;
}

PlannedMultiMapFixed* CreaturePen::ConvertToPlanned()
{
	PlannedCreaturePen* planned = NEW(48) PlannedCreaturePen(Pos, GetInfo(), citadel.Get(), GetYAngle(), GetScale());
	if (planned != NULL)
	{
		ToBeDeleted(false);
	}
	return planned;
}

MultiMapFixed* PlannedCreaturePen::CreatePlanned(float percent_built)
{
	if (((const GCitadelPartInfo*)GetInfo())->IsOkToCreateAtPos(Pos, GetAngle(), GetScale(), citadel.Get()))
	{
		CreaturePen* pen = CreaturePen::Create(Pos, (const GCreaturePenInfo*)GetInfo(), citadel.Get(), GetAngle(),
		                                       GetScale(), percent_built, true);
		if (pen != NULL)
		{
			PostCreatePlanned(*pen);
			return pen;
		}
	}
	return NULL;
}

uint32_t CreaturePen::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		char* playerName = GetPlayer() != NULL ? GPlayer::PlayerNameText[GetPlayer()->GetPlayerNumber()] : "No player";
		float scale = GetScale();
		float yAngle = GetYAngle();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_CREATURE_PEN),
		        relative.ConvertToText(coordText), GetInfo() - GCreaturePenInfo::Infos, playerName,
		        (int)(yAngle * SCRIPT_SAVE_FLOAT_SCALE), (int)(scale * SCRIPT_SAVE_FLOAT_SCALE), UnderConstruction);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
