#include "TownCentre.h"

static float unused[2] = {0.0f, 0.0f};

#include "GameTimeConstants.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>   /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>     /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DText.h>     /* For CHAR2WCHAR */
#include <Lionhead/LHLib/ver5.0/LHWin.h>               /* For NEW */

#include "AbodeInfo.h"            /* For class GAbodeInfo */
#include "BuildingSite.h"         /* For class BuildingSite */
#include "GJUtils.h"              /* For GJUtils::SetMaterialProperties */
#include "Game.h"                 /* For class GGame */
#include "Game3DObject.h"         /* For class Game3DObject */
#include "GameOSFile.h"           /* For class GameOSFile */
#include "Landscape.h"            /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "PSysGlobal.h"           /* For PSysGlobal::TownCentreBeamMesh */
#include "PlannedTownCentre.h"    /* For class PlannedTownCentre */
#include "Player.h"               /* For class GPlayer */
#include "Scaffold.h"             /* For class Scaffold */
#include "Script.h"               /* For enum SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"                /* For class GSetup */
#include "SpellIconInfo.h"        /* For class GSpellIconInfo */
#include "SpellSeedInfo.h"        /* For class GSpellSeedInfo */
#include "TotemStatue.h"          /* For class TotemStatue */
#include "Town.h"                 /* For class Town */
#include "TownSpellIcon.h"        /* For class TownCentreSpellIcon */
#include "VarSpeedValueSpinner.h" /* For class VarSpeedValueSpinner */
#include "Villager.h"             /* For class Villager */
#include "WorshipSite.h"          /* For class WorshipSite */

TownCentre::TownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	SetToZero();
	GGame::g_game->GameLists.TownCentres.Add(this);
}

TownCentre::~TownCentre()
{
	if (GameObject != NULL)
	{
		GameObject->Release();
		GameObject = NULL;
	}
}

void TownCentre::SetToZero()
{
	GameObject = NULL;
	psys = NULL;
	totem_statue = NULL;
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		icons[i] = NULL;
	}
}

void TownCentre::ToBeDeleted(bool32_t delete_now)
{
	DeletePSys();
	DeleteDependancys();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->ToBeDeleted(delete_now);
	}
	GGame::g_game->GameLists.TownCentres.Remove(this);
	Abode::ToBeDeleted(delete_now);
}

bool TownCentre::InteractsWithPhysicsObjects()
{
	return true;
}

void TownCentre::SetPlayersCreature()
{
	if (totem_statue.Get() != NULL)
	{
		totem_statue->SetPlayersCreature();
	}
}

void TownCentre::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		Abode* replacement = NULL;
		if (GetTown()->town_centre == this)
		{
			for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
			{
				if (replacement->GetInfo()->AbodeType == ABODE_TYPE_TOWN_CENTRE && replacement->IsFunctional() &&
				    this != replacement)
				{
					break;
				}
			}
		}
		GetTown()->town_centre = (TownCentre*)replacement;
	}
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		TownCentreSpellIcon* icon = icons[i];
		if (icon != NULL)
		{
			icons[i] = NULL;
			icon->Centre = NULL;
			if ((icon->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
			{
				icon->ToBeDeleted(0);
			}
		}
	}
	Abode::DeleteDependancys();
}

TownCentre* TownCentre::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
{
	TownCentre* result = NEW(124) TownCentre(coords, info, town, y_angle, scale, food, wood);
	if (result != NULL)
	{
		result->CallVirtualFunctionsForCreation();
	}
	return result;
}

void TownCentre::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
	GameObject = LH3DObject::Create(LH3DObject::STATIC);
	GameObject->SetMesh(LH3DMesh::GetPackedMesh(PSysGlobal::TownCentreBeamMesh), NULL, NULL);
	LH3DMesh*          mesh = GameObject->GetMesh();
	MaterialProperties props;
	props.ApplyToMesh = true;
	props.Transparent = true;
	props.Additive = true;
	props.AlphaBlend = false;
	props.cull = false;
	GJUtils::SetMaterialProperties(mesh, props);
	GameObject->SetDisappear(false);
}

void TownCentre::CallVirtualFunctionsForCreation()
{
	CallVirtualFunctionsForCreation(Pos);
}

bool TownCentre::CreateTotemIfNecessary()
{
	if (town.Get() != NULL && town->IsAvailable() && totem_statue.Get() == NULL && IsBuilt())
	{
		totem_statue = TotemStatue::Create(this);
	}
	return totem_statue.Get() != NULL;
}

uint32_t TownCentre::Process()
{
	Abode::Process();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->Process();
	}
	Town* town = GetTown();
	if (town != NULL && town->ZeroBaseInfluence)
	{
		if (building_site != NULL && building_site->ScaffoldList.GetHead() != NULL &&
		    building_site->ScaffoldList.GetHead()->ValidForPlaceInHand(NULL) == true)
		{
			return 1;
		}
		town->ZeroBaseInfluence = false;
		GGame::g_game->ForceNeedUpdateInfluence();
	}
	return 1;
}

void TownCentre::DebugText(int unused) {}

void TownCentre::MakeFunctional()
{
	Abode::MakeFunctional();
	Town* town = GetTown();
	if (town != NULL)
	{
		CreateTotemIfNecessary();
		if (town->town_centre == NULL)
		{
			town->town_centre = this;
		}
		for (int i = 0; i < MAGIC_TYPE_LAST; i++)
		{
			if (town->IsMagicTypeHeld((MAGIC_TYPE)i))
			{
				SPELL_SEED_TYPE seedType = GSpellSeedInfo::GetFirstSpellSeedForMagicType((MAGIC_TYPE)i);
				AddSpell(seedType);
				POWER_UP_TYPE powerUp = GSpellSeedInfo::Infos[seedType].GetPowerUpFromMagicType((MAGIC_TYPE)i);
				if (powerUp != POWER_UP_TYPE_NONE)
				{
					AddPowerUp(seedType, powerUp);
				}
			}
		}
		WorshipSite* site = town->GetWorshipSite();
		if (site != NULL)
		{
			site->AddTownSpells(town);
		}
		CreatePSys();
	}
}

MapCoords TownCentre::GetTotemPos()
{
	MapCoords pos;
	pos.Clear();
	GetSpecialPos(TOWN_CENTRE_SPECIAL_POS_TOTEM, &pos);
	return pos;
}

bool32_t TownCentre::GetSpellIconPos(MapCoords& coords, float& y_angle)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] == NULL)
		{
			return Game3dObject->GetSpecialPos(i, coords, y_angle) != false;
		}
	}
	return false;
}

TownCentreSpellIcon* TownCentre::FindSpellIcon(SPELL_SEED_TYPE type)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] != NULL && icons[i]->seed_info.Get() == &GSpellSeedInfo::Infos[type])
		{
			return icons[i];
		}
	}
	return NULL;
}

int TownCentre::GetSpellIconIndex(SpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] == icon)
		{
			return i;
		}
	}
	return 0;
}

void TownCentre::AddPowerUp(SPELL_SEED_TYPE seed_type, POWER_UP_TYPE power_up_type)
{
	TownCentreSpellIcon* icon = FindSpellIcon(seed_type);
	if (icon != NULL)
	{
		icon->SetPULevel(power_up_type, true);
	}
}

void TownCentre::RemovePowerUp(SPELL_SEED_TYPE seed_type, POWER_UP_TYPE power_up_type)
{
	TownCentreSpellIcon* icon = FindSpellIcon(seed_type);
	if (icon != NULL)
	{
		icon->SetPULevel(power_up_type, false);
	}
}

bool32_t TownCentre::AddSpell(SPELL_SEED_TYPE seed_type)
{
	MapCoords pos;
	pos.Clear();
	int i;
	for (i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] != NULL && icons[i]->GetSpellSeedType() == seed_type)
		{
			return false;
		}
	}
	for (i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		float yAngle;
		if (icons[i] == NULL && GetSpellIconPos(pos, yAngle))
		{
			icons[i] =
				TownCentreSpellIcon::Create(pos, &GSpellIconInfo::Infos[SPELL_ICON_INFO_TOWN_CENTRE],
			                                &GSpellSeedInfo::Infos[seed_type], this, yAngle, GetScale(), 1.0f, 0);
			return true;
		}
	}
	return false;
}

int TownCentre::GetNumberOfSpells()
{
	int count = 0;
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] != NULL)
		{
			count++;
		}
	}
	return count;
}

uint32_t TownCentre::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];
	char abodeText[100];

	if (UnderConstruction)
	{
		return Abode::SaveObject(file, coords);
	}
	bool32_t saved = CheckAndSetSaved();
	if (saved == true)
	{
		MapCoords    relative = (coords != NULL) ? (Pos - *coords) : Pos;
		int          townId = (GetTown() != NULL) ? GetTown()->ID : -1;
		TotemStatue* totem = totem_statue.Get();
		float        scale = GetScale();
		float        yAngle = GetYAngle();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_TOWN_CENTRE), townId,
		        relative.ConvertToText(coordText), GetAbodeText(abodeText), (int)(yAngle * TOWN_CENTRE_SCRIPT_SCALE),
		        (int)(scale * TOWN_CENTRE_SCRIPT_SCALE), (int)(totem->WorshipSpeed * TOWN_CENTRE_SCRIPT_SCALE));
		GSetup::WriteToFile(this, file, text, strlen(text));
		return true;
	}
	return saved;
}

void TownCentre::RemoveSpellFromArray(TownCentreSpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icon == icons[i])
		{
			icons[i] = NULL;
		}
	}
}

void TownCentre::RemoveSpell(SPELL_SEED_TYPE seed_type)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		TownCentreSpellIcon* icon = icons[i];
		if (icon != NULL && icon->seed_info.Get() == &GSpellSeedInfo::Infos[seed_type])
		{
			icons[i] = NULL;
			icon->Centre = NULL;
			if ((icon->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
			{
				icon->ToBeDeleted(0);
			}
		}
	}
}

float TownCentre::IncreaseLife(float value)
{
	float life = 0.0f;
	if (GetLife() < 1.0f)
	{
		life = Abode::IncreaseLife(value);
		if (totem_statue.Get() != NULL)
		{
			totem_statue->SetLife(life);
		}
	}
	return life;
}

void TownCentre::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

void TownCentre::AddToPlayer()
{
	if (totem_statue.Get() != NULL)
	{
		totem_statue.Get()->AddToPlayer();
	}
}

PlannedMultiMapFixed* TownCentre::ConvertToPlanned()
{
	PlannedTownCentre* planned = NEW(471) PlannedTownCentre(this);
	if (planned != NULL)
	{
		planned->Init(GetTown());
		ToBeDeleted(0);
	}
	return planned;
}

PlannedTownCentre::PlannedTownCentre(TownCentre* town_centre)
	: PlannedAbode(town_centre->Pos, town_centre->GetInfo(), town_centre->GetTown(), town_centre->GetYAngle(),
                   town_centre->GetScale())
{
}

PlannedTownCentre::PlannedTownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                     float scale)
	: PlannedAbode(coords, info, town, y_angle, scale)
{
}

PlannedTownCentre* PlannedTownCentre::CreateNoInit(const MapCoords& coords, const GAbodeInfo* info, Town* town,
                                                   float y_angle, float scale)
{
	return NEW(497) PlannedTownCentre(coords, info, town, y_angle, scale);
}

PlannedTownCentre* PlannedTownCentre::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                             float scale)
{
	PlannedTownCentre* planned = NEW(505) PlannedTownCentre(coords, info, town, y_angle, scale);
	planned->Init(town);
	return planned;
}

bool PlannedTownCentre::IsMagicTypeHeld(MAGIC_TYPE type)
{
	return GetTown()->MagicTypesHeld[type] > 0;
}

MultiMapFixed* PlannedTownCentre::CreatePlannedNoFixedCheck(float food)
{
	float       yAngle = YAngle;
	TownCentre* centre = TownCentre::Create(Pos, GetInfo(), GetTown(), yAngle, GetScale(), food, 1);
	if (centre != NULL)
	{
		PostCreatePlanned(*centre);
		ToBeDeleted(0);
		return centre;
	}
	return NULL;
}

void TownCentre::DebugDraw() {}

float TownCentre::ReduceLife(float value, GPlayer* player)
{
	float life = Abode::ReduceLife(value, player);
	if (totem_statue.Get() != NULL)
	{
		totem_statue->SetLife(life);
	}
	return life;
}

void TownCentre::ShowBeliefInPlayers()
{
	Town* town = GetTown();
	int   numPlayers = town->GetNumPlayersWithBelief();
	for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; i++)
	{
		GPlayer* player = GGame::g_game->GetPlayer(i);
		float    belief = town->GetBeliefInPlayer(player);
		if (belief > 0.0f)
		{
			belief *= 100.0f;
			int                   order = town->GetBeliefOrderForPlayer(i);
			VarSpeedValueSpinner* spinner = NEW(662) VarSpeedValueSpinner;
			spinner->Speed += (numPlayers - order) * 2.0f;
			LHPoint pos;
			GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
			pos.y += GetHeight();
			LH3DColor color = player->GetPlayer3DColor();
			char      text[64];
			sprintf(text, "%d", (int)belief);
			spinner->Init(pos, CHAR2WCHAR(text), color);
		}
	}
}

void TownCentre::DrawAll()
{
	for (LHLinkedNode<TownCentre*>* node = GGame::g_game->GameLists.TownCentres.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->IsAvailable() == true)
		{
			node->payload->ProcessPSys();
			node->payload->DrawPSys();
		}
	}
}

bool32_t TownCentre::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(totem_statue.Get());
		file.WritePtrArray((GameThing**)icons, MAX_TOWN_CENTRE_SPELLS);
		return true;
	}
	return false;
}

bool32_t TownCentre::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&totem_statue);
		file.ReadPtrArray((GameThing**)icons);
		return true;
	}
	return false;
}

void TownCentre::ResolveLoad()
{
	Abode::ResolveLoad();
	if (IsFunctional())
	{
		CreatePSys();
	}
}

uint32_t TownCentre::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state != VILLAGER_DISCIPLE_MISSIONARY && state != VILLAGER_DISCIPLE_BUILDER && GetTown() != villager->GetTown())
	{
		return GetTown()->IsSpaceForNewVillager() ? VILLAGER_DISCIPLE_CHANGE_HOUSE : VILLAGER_DISCIPLE_NONE;
	}
	return state;
}

MapCoords TownCentre::GetDoorPos()
{
	LHPoint pos(2.0f, 0.0f, -12.0f);
	Game3dObject->matrix.TransformPoint(pos);
	MapCoords coords(pos);
	return coords;
}

MapCoords TownCentre::GetArrivePos()
{
	return Pos;
}

void TownCentre::StopBeingFunctional(GPlayer* player)
{
	Abode::StopBeingFunctional(player);
	if (GetTown() != NULL)
	{
		GetTown()->SetWorshipPercentage(0.0f);
	}
}
