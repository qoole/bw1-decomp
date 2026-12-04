#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "TotemStatue.h"

#include <Lionhead/LH3DLib/development/LH3DColor.h>        /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>       /* For class LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>         /* For HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>         /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObjectInline.h> /* For LH3DObject::SetPosition */
#include <Lionhead/LH3DLib/development/LH3DTech.h>         /* For class LH3DTech */
#include <Lionhead/LHLib/ver5.0/LHTimer.inl>               /* For LHTimer */

#include "Audio.h"                /* For class GAudio */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_TOOLTIP_PEOPLE_WORSHIPPING */

#include "Citadel.h"         /* For class Citadel */
#include "CitadelHeart.h"    /* For class CitadelHeart */
#include "ControlHand.h"     /* For struct ControlHandUpdateInfo */
#include "Creature.h"        /* For class Creature */
#include "Game.h"            /* For class GGame */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Global.h"          /* For struct GGlobal */
#include "Interface.h"       /* For class GInterface */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Packet.h"          /* For enum PACKET_TYPE */
#include "Player.h"          /* For class GPlayer */
#include "Reaction.h"        /* For class Reaction */
#include "SoundGuidance.h"   /* For class GGuidance */
#include "SoundTag.h"        /* For class SoundTag */
#include "ToolTips.h"        /* For class ToolTips */
#include "TotemStatueInfo.h"
#include "Town.h"
#include "TownCentre.h"
#include "Utils.h"       /* For class GUtils */
#include "WorshipSite.h" /* For class WorshipSite */

#include "ColourConstants.h" /* For White */

#include <float.h> /* For FLT_MAX */
#include <math.h>  /* For fabs */

const float TotemStatueNoValue = FLT_MAX;
const float TotemStatueWorshipZoomTime = 5200.0f;
const float TotemStatueBaseHeight = 2.7288f;

GTotemStatueInfo GTotemStatueInfo::Infos[TRIBE_TYPE_LAST];

MESH_LIST GTotemStatueInfo::GetMesh() const
{
	return Mesh;
}

GBaseInfo* GTotemStatueInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}

TotemStatue::TotemStatue(TownCentre* tc, const GTotemStatueInfo* info)
	: MultiMapFixed(tc->GetTotemPos(), info, tc->GetYAngle(), tc->GetScale(), 1.0f,
                    (tc->FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
{
	town_centre = tc;
	AppliedLevel = 0.0f;
	WorshipChanging = false;
	zoomer.SetPosition(WorshipSpeed);
	LastUpdateTime = 0;
}

TotemStatue::~TotemStatue()
{
	if (StatueObject != NULL)
	{
		StatueObject->Release();
		StatueObject = NULL;
	}
}

void TotemStatue::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

void TotemStatue::DeleteDependancys()
{
	if (town_centre.Get())
	{
		town_centre->totem_statue.Clear();
	}
}

float TotemStatue::IncreaseLife(float value)
{
	if (town_centre.Get())
	{
		return town_centre->IncreaseLife(value);
	}
	return Object::IncreaseLife(value);
}

float TotemStatue::ReduceLife(float value, GPlayer* player)
{
	if (town_centre.Get())
	{
		return town_centre->ReduceLife(value, player);
	}
	return MultiMapFixed::ReduceLife(value, player);
}

TotemStatue* TotemStatue::Create(TownCentre* town_centre)
{
	TRIBE_TYPE   tribe = town_centre->GetTribeType();
	TotemStatue* statue = NEW(104) TotemStatue(town_centre, &GTotemStatueInfo::Infos[tribe]);
	if (statue != NULL)
	{
		MapCoords coords = town_centre->GetTotemPos();
		statue->CallVirtualFunctionsForCreation(coords);
		statue->AddToPlayer();
	}
	return statue;
}

bool TotemStatue::InteractsWithPhysicsObjects()
{
	return false;
}

void TotemStatue::ReactToPhysicsImpact(PhysicsObject* physics, bool transferred_damage) {}

void TotemStatue::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MapCoords specialPos;
	StatueObject = Game3DObject::Create(Get3DType());
	StatueObject->SetShadowOnTexture(false);
	float            scale = GetScale();
	float            yAngle = GetYAngle();
	const MapCoords& pos = Pos;
	LH3DObject*      object3d = StatueObject;
	{
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(pos, position);
		object3d->LH3DObject::SetPosition(position, yAngle, scale);
	}
	StatueObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
	StatueObject->SetDynamicLighting(true);
	if (StatueObject->GetSpecialPos(0, specialPos) == true)
	{
		MultiMapFixed::CallVirtualFunctionsForCreation(specialPos);
		Game3dObject->SetShadowOnTexture(false);
	}
	else
	{
		InitialiseIsFixedForMapList();
	}
	LastBaseLevel = LastLevel = WorshipSpeed2 = zoomer.GetCurrentValue();
	SuppressToolTip = false;
}

uint32_t TotemStatue::Process()
{
	uint32_t now = LH3DTech::g_timer.MSeconds();
	zoomer.Update((float)(now - LastUpdateTime));
	LastUpdateTime = now;
	if (fabs(zoomer.GetCurrentValue() - zoomer.GetDestination()) < 0.005f && WorshipChanging)
	{
		WorshipChanging = false;
		SoundTag::Remove(this, LH_SAMPLE_G_TOTUMMOVE, AUDIO_SFX_BANK_TYPE_IN_GAME, true);
		LH_SamplePlayOptions options;
		LHPoint              pos = GetPos().GetLHPoint();
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_VILLAGEBELL;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return 1;
}

void TotemStatue::AddToPlayer()
{
	if (GetTown())
	{
		if (GetTown()->GetWorshipSite())
		{
			float angle = GUtils::Get3DAngleFromXZ(Pos, GetTown()->GetWorshipSite()->Pos) + HALF_PI_F;
			SetYAngle(angle);
		}
		SetPlayersCreature();
		GetTown()->SetWorshipPercentage(0.0f);
	}
	else
	{
		SetWorshipPercentage(0.0f);
	}
}

void TotemStatue::SetPlayersCreature()
{
	if (Game3dObject != NULL)
	{
		RemoveMapObject();
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetPlayer()->GetPlayerTotemForTown()), NULL, NULL);
		InsertMapObject();
		LastLevel = TotemStatueNoValue;
		LastBaseLevel = TotemStatueNoValue;
		SuppressToolTip = true;
	}
}

float TotemStatue::GetWorshipSpeed()
{
	return WorshipSpeed;
}

void TotemStatue::SetWorshipPercentage(float percentage)
{
	float previous = WorshipSpeed;
	WorshipSpeed = percentage;
	zoomer.SetDestination(percentage, fabs(previous - percentage) * TotemStatueWorshipZoomTime);
	WorshipChanging = true;
	GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, LH_SAMPLE_G_VILLAGEBELL, AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundTag::Create(this, LH_SAMPLE_G_TOTUMMOVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
}

float TotemStatue::GetWorshipPercentage()
{
	return WorshipSpeed;
}

Town* TotemStatue::GetTown()
{
	if (town_centre.Get() != NULL)
	{
		return town_centre.Get()->GetTown();
	}
	return NULL;
}

GPlayer* TotemStatue::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return GGame::g_game->GetNeutralPlayer();
}

WorshipSite* TotemStatue::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

bool32_t TotemStatue::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	if (GetPlayer() == status->GetPlayer() && IsFunctional())
	{
		Citadel* citadel = GetPlayer()->GetCitadel();
		if (citadel != NULL && citadel->heart.Get() != NULL && citadel->heart.Get()->IsBuilt())
		{
			Town* town = GetTown();
			if (town != NULL)
			{
				WorshipSite* site = town->GetWorshipSite();
				if (site != NULL && site->IsBuilt())
				{
					return true;
				}
			}
		}
	}
	return false;
}

bool32_t TotemStatue::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	Creature* creature = status->GetPlayer()->creature.Get();
	if (creature != NULL)
	{
		creature->UpdateDesiresAfterObservingPlayerAction(CREATURE_DESIRE_TO_IMPRESS);
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_USING_TOTEM, status->GetPlayer(), true);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyStartLockedSelect()
{
	WorshipSpeed2 = GetWorshipSpeed();
	GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_HEAVY, IMM_EFFECT_DONT_CHANGE);
	GGuidance::StartRaiseTotemSFX(*GGame::g_game->MyInterface()->GetStatus(), WorshipSpeed2);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyEndLockedSelect()
{
	GGame::g_game->SetPacket(PACKET_TYPE_SET_WORSHIP_PERCENTAGE, GetIndexOffset(), WorshipSpeed2);
	GGuidance::EndRaiseTotemSFX(*GGame::g_game->MyInterface()->GetStatus(), WorshipSpeed2);
	GGame::g_game->MyInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_HEAVY);
	return true;
}

bool32_t TotemStatue::NetworkFriendlyEndLockedSelect(GInterfaceStatus* param_1)
{
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (Flags & GAME_THING_FLAG_PSYS_FLYING)
	{
		float percentage = WorshipSpeed2 + info->HeightChange / TOTEM_STATUE_HEIGHT_CHANGE_DIVISOR;
		if (percentage < 0.0f)
		{
			percentage = 0.0f;
		}
		else if (percentage > 1.0f)
		{
			percentage = 1.0f;
		}
		WorshipSpeed2 = percentage;
	}
	return true;
}

bool32_t TotemStatue::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WritePtr(town_centre.Get());
		file.WriteIt(WorshipSpeed);
		file.WriteIt(field_0x84);
		file.WriteIt(WorshipSpeed2);
		return true;
	}
	return false;
}

bool32_t TotemStatue::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&town_centre);
		file.ReadIt(WorshipSpeed);
		zoomer.SetPosition(WorshipSpeed);
		file.ReadIt(field_0x84);
		file.ReadIt(WorshipSpeed2);
		StatueObject = NULL;
		return true;
	}
	return false;
}

void TotemStatue::ResolveLoad()
{
	Object::ResolveLoad();
	SetPlayersCreature();
}

static inline void SetObjectPosition(LH3DObject* object, const MapCoords& coords, float y_angle, float scale)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	object->LH3DObject::SetPosition(point, y_angle, scale);
}

void TotemStatue::Draw()
{
	uint32_t now = LH3DTech::g_timer.MSeconds();
	zoomer.Update((float)(now - LastUpdateTime));
	LastUpdateTime = now;
	if (IsBuilt() && GetLife() > 0.0f)
	{
		float level = WorshipSpeed2 * TOTEM_STATUE_LEVEL_COUNT;
		float zoomLevel = zoomer.GetCurrentValue() * TOTEM_STATUE_LEVEL_COUNT;
		if (Flags & GAME_THING_FLAG_PSYS_FLYING)
		{
			float temp = level;
			level = zoomLevel;
			zoomLevel = temp;
		}
		LHPoint position = StatueObject->matrix.GetPos();
		bool    moved = false;
		if (level != zoomLevel)
		{
			position.z += level - AppliedLevel;
			MapCoords coords(position);
			float     scale = GetScale();
			float     yAngle = GetYAngle();
			SetObjectPosition(StatueObject, coords, yAngle, scale);
			coords.SetAltitude(coords.Altitude() + TotemStatueBaseHeight);
			scale = GetScale();
			yAngle = GetYAngle();
			SetObjectPosition(Game3dObject, coords, yAngle, scale);
			Game3DObject* statue = StatueObject;
			Game3DObject* base = Game3dObject;
			LastBaseLevel = zoomLevel;
			Game3dObject = statue;
			statue->SetDrawWithGlobalAlpha(true);
			((LH3DColor*)&statue->color)->a = TOTEM_STATUE_BLEND_ALPHA;
			Game3dObject->AddForDrawing(NULL);
			Game3dObject->SetDrawWithGlobalAlpha(false);
			Game3dObject = base;
			base->SetDrawWithGlobalAlpha(true);
			((LH3DColor*)&Game3dObject->color)->a = TOTEM_STATUE_BLEND_ALPHA;
			Game3dObject->AddForDrawing(NULL);
			Game3dObject->SetDrawWithGlobalAlpha(false);
			position.z += AppliedLevel - level;
			moved = true;
		}
		if (zoomLevel != LastLevel || moved)
		{
			if (!SuppressToolTip && GetPlayer() == GGame::g_game->MyPlayer())
			{
				ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_PEOPLE_WORSHIPPING, WorshipSpeed2 * 100.0f);
			}
			SuppressToolTip = false;
			position.z += zoomLevel - AppliedLevel;
			MapCoords coords(position);
			float     scale = GetScale();
			float     yAngle = GetYAngle();
			SetObjectPosition(StatueObject, coords, yAngle, scale);
			coords.SetAltitude(coords.Altitude() + TotemStatueBaseHeight);
			scale = GetScale();
			yAngle = GetYAngle();
			SetObjectPosition(Game3dObject, coords, yAngle, scale);
			AppliedLevel = zoomLevel;
			LastLevel = zoomLevel;
		}
		Game3DObject* base = Game3dObject;
		Game3DObject* statue = StatueObject;
		Game3dObject = statue;
		LH3DIsland::GetColorAndSpecularWithFog(&statue->matrix.GetPos(), &statue->color, &statue->specular);
		statue->AddForDrawing(this);
		bool32_t onScreen = LH3DObject::g_b_last_on_screen;
		Game3dObject = base;
		LH3DIsland::GetColorAndSpecularWithFog(&base->matrix.GetPos(), &base->color, &base->specular);
		base->AddForDrawing(this);
		LH3DObject::g_b_last_on_screen |= onScreen;
	}
}

SCRIPT_OBJECT_TYPE TotemStatue::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_TOTEM_STATUE;
}
