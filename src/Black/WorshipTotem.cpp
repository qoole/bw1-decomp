#include "CellSize.h" /* For CellSize, ahead of PI in .rdata */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "WorshipTotem.h"

#include <math.h> /* For cos, log, sin */

#include <chlasm/AllMeshes.h> /* For MSH_S_PULSE_OUT */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>    /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>  /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMath.h>      /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>      /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h> /* For ScaleColor */
#include <Lionhead/LH3DLib/development/LH3DRender.h>    /* For LH3DRender::g_zsorter */
#include <Lionhead/LH3DLib/development/LH3DTech.h>      /* For LH3DTech::GetValueForZSorter */
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>   /* For LH3DZSorter */
#include <Lionhead/LH3DLib/development/LHMatrix.h>      /* For struct LHMatrix */

#include "ColourConstants.h" /* For White */
#include "Dance.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GJUtils.h"
#include "Landscape.h"
#include "Player.h"
#include "ShowNeeds.h"
#include "Villager.h"
#include "WorshipSite.h"
#include "WorshipSiteInfo.h"

static float OneOverLogHalf = 1.0f / (float)log(0.5);

const float AlwaysVisibleFraction = 0.35f;
const float ChargeRingWaveHeight = 10.0f;
const float ChargeRingScale = 1.5f;
const float ChargeRingRadius = 3.0f;

inline LightSheet::~LightSheet()
{
	Close();
}

WorshipTotem::WorshipTotem() {}

bool32_t WorshipTotem::IsSpellSeedReturnPoint() const
{
	return true;
}

bool32_t WorshipTotem::IsEffectReceiver(EffectValues* values)
{
	return false;
}

void WorshipTotem::SetSpecularColor(unsigned long color)
{
	SpecularColor = color;
}

LH3DObject::ObjectType WorshipTotem::Get3DType()
{
	return Object::Get3DType();
}

bool32_t WorshipTotem::IsSacrificeAltar()
{
	return true;
}

uint32_t WorshipTotem::GetSaveType()
{
	return GAME_THING_TYPE_WORSHIP_TOTEM;
}

char* WorshipTotem::GetDebugText()
{
	return "WorshipTotem:";
}

WorshipTotem::WorshipTotem(WorshipSite* site)
	: CitadelPart(site->GetTotemPos(), site->GetInfo(), site->GetCitadel(), site->GetYAngle(), site->GetScale(), 0.0f,
                  site->UnderConstruction)
{
	Site = site;
	site->show_needs = ShowNeeds::Create(this);
	SpecularColor = 0;
}

void WorshipTotem::ToBeDeleted(bool32_t delete_now)
{
	if (Site.Get() != NULL && Site->IsAvailable())
	{
		Site->totem = NULL;
		Site->ToBeDeleted(delete_now);
		Site = NULL;
	}
	CitadelPart::ToBeDeleted(delete_now);
}

WorshipTotem* WorshipTotem::Create(WorshipSite* site)
{
	WorshipTotem* totem = NEW(59) WorshipTotem(site);
	if (totem != NULL)
	{
		totem->CallVirtualFunctionsForCreation(totem->Pos);
	}
	return totem;
}

#ifndef VERSION_BW1W100
float WorshipTotem::GetMaxSinkDepth()
{
	float scale = GetScale();
	return (1.0f - AlwaysVisibleFraction) * Game3dObject->GetMesh()->BoundingBox.size.y * scale * 2.0f;
}

void WorshipTotem::SetSinkFromWorshipSpeed()
{
	float depth = GetMaxSinkDepth();
	Pos.SetAltitude(Site->GetWorshipSpeed() * depth - depth);
}

void WorshipTotem::SetWorshipSpeedFromSink()
{
	float altitude = (float)(double)Pos.Altitude();
	float depth = GetMaxSinkDepth();
	float speed = (depth - fabsf(altitude)) / depth;
	if (speed < 0.0f)
	{
		speed = 0.0f;
	}
	else if (speed > 1.0f)
	{
		speed = 1.0f;
	}
	Site->dance->SetWorshipSpeed(speed);
}
#endif // VERSION_BW1W100

const GWorshipSiteInfo* WorshipTotem::GetInfo() const
{
	return Site->GetInfo();
}

MESH_LIST WorshipTotem::GetMesh() const
{
	return GetInfo()->mesh;
}

float WorshipTotem::CalculateDesireForFood()
{
	return Site->CalculateDesireForFood();
}

float WorshipTotem::CalculateDesireForRest()
{
	return Site->CalculateDesireForRest();
}

float WorshipTotem::CalculatePeopleHidingIndicator()
{
	return Site->CalculatePeopleHidingIndicator();
}

void WorshipTotem::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
}

float WorshipTotem::GetPSysPower() const
{
	return Site->GetChantStore() * (1.0f / WORSHIP_TOTEM_CHANTS_FOR_FULL_PSYS_POWER);
}

WorshipTotem::TChargingData::TChargingData()
{
	PulseObject = NULL;
	SheetInitialised = false;
}

WorshipTotem::TChargingData::~TChargingData()
{
	if (PulseObject != NULL)
	{
		PulseObject->Release();
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
}

void WorshipTotem::TChargingData::Init()
{
	PulseObject = LH3DObject::Create(LH3DObject::STATIC);
	if (PulseObject != NULL)
	{
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.AlphaBlend = false;
		props.cull = true;
		PulseObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_S_PULSE_OUT), NULL, NULL);
		GJUtils::SetMaterialProperties(PulseObject->GetMesh(), props);
		PulseObject->SetDynamicLighting(false);
		PulseObject->SetCastDynamicShadow(false);
		PulseObject->SetShadowOnTexture(false);
	}
}

void WorshipTotem::TChargingData::Draw(WorshipTotem* totem)
{
	LHPTR<WorshipSite> site = totem->Site;
	if (site.Get() == NULL)
	{
		return;
	}

	unsigned long colour = totem->GetPlayer()->GetPlayerColour();
	MapCoords     coords;
	site->GetDancePos(&coords);
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	LHMatrix matrix;
	matrix.Translation(pos);

	if (PulseObject == NULL)
	{
		Init();
		if (PulseObject == NULL)
		{
			return;
		}
	}

	float charge = site->GetChantStore() / site->GetChantBatteryMax();
	charge = boundf(0.0f, charge, 1.0f);

	site->GetIsSupplyingChants();

	LightSheet& sheet = Sheet;
	if (!SheetInitialised)
	{
		SheetInitialised = true;
		sheet.Init(WORSHIP_TOTEM_CHARGE_RING_POINTS);
		for (int i = 0; i < WORSHIP_TOTEM_CHARGE_RING_POINTS; i++)
		{
			float   angle = (float)(i * TWO_PI) * (1.0f / 9.0f);
			LHPoint point(cos(angle), 0.0f, sin(angle));
			point *= ChargeRingRadius;
			matrix.TransformPoint(point);
			sheet.Points[i] = point;
		}
		sheet.SetWaveHeight(ChargeRingWaveHeight);
		sheet.SetScaleFac(ChargeRingScale);
	}

	unsigned long sheetColour = colour;
	if (site->IsWorshipSiteOverloaded())
	{
		uint8_t pulse = (uint8_t)(site->OverloadPulse * 255.0f);
		sheetColour = ScaleColor(colour, pulse);
	}
	sheet.Colour = sheetColour & 0xffffff;
	sheet.PulseLevel = charge;
	sheet.ScrollSpeed = -site->GetOverloadedValue();
	sheet.Update((float)LH3DTech::g_delta_time * 0.001f);
	sheet.Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(&sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(sheet.Centre), 0);
	}
}

void WorshipTotem::DrawMagicSystem()
{
	ChargingData.Draw(this);
	LH3DObject::g_b_last_on_screen = true;
}

void WorshipTotem::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t WorshipTotem::Load(GameOSFile& file)
{
	if (CitadelPart::Load(file))
	{
		file.ReadIt(SpecularColor);
		file.ReadPtr((GameThing**)&Site);
		return true;
	}
	return false;
}

bool32_t WorshipTotem::Save(GameOSFile& file)
{
	if (CitadelPart::Save(file))
	{
		file.WriteIt(SpecularColor);
		file.WritePtr(Site.Get());
		return true;
	}
	return false;
}

void WorshipTotem::DiscipleInHandNear(Villager& villager, GInterfaceStatus& status)
{
	Pos.GetDistance(villager.Pos);
}
