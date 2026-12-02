#include "Bonfire.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "MobileStaticInfo.h"
#include "ParticleContainer.h"
#include "Script.h"
#include "Setup.h"

Bonfire::Bonfire(const MapCoords& coords, float temperature, float y_angle, float scale)
	: Rock(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_BONFIRE], NULL, NULL, y_angle, scale)
{
	SetToZero();
	GParticleContainer::CreateSpotVisualWithSpecifiedDuration(coords, SPOT_VISUAL_BONFIRE, 1.0f, -1, this);
}

void Bonfire::SetToZero() {}

void Bonfire::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileStatic::CallVirtualFunctionsForCreation(coords);
}

Bonfire* Bonfire::Create(const MapCoords& coords, float temperature, float y_angle, float scale)
{
	Bonfire* bonfire = NEW(30) Bonfire(coords, temperature, y_angle, scale);
	if (bonfire)
	{
		bonfire->CallVirtualFunctionsForCreation(coords);
	}
	return bonfire;
}

uint32_t Bonfire::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		float     temperature = GetTemperature();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_BONFIRE),
		        relative.ConvertToText(coordText), temperature, GetYAngle(), GetScale());
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return 0;
}

bool32_t Bonfire::Save(GameOSFile& file)
{
	if (Rock::Save(file))
	{
		file.WriteIt(field_0x94);
		return true;
	}
	return false;
}

bool32_t Bonfire::Load(GameOSFile& file)
{
	if (Rock::Load(file))
	{
		file.ReadIt(field_0x94);
		return true;
	}
	return false;
}

SCRIPT_OBJECT_TYPE Bonfire::GetScriptObjectType()
{
	return MobileStatic::GetScriptObjectType();
}

void Bonfire::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2) {}

void Bonfire::Draw()
{
	Rock::Draw();
}
