#include "MobileStatic.h"
#include "MobileStaticInfo.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h> /* For struct LH3DJustFootPrint */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LHMatrix.h>          /* For struct LHMatrix */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "AnimatedStatic.h" /* For class AnimatedStatic */
#include "AnimatedStaticInfo.h"
#include "Bonfire.h"
#include "CreatureBeliefType.h"
#include "Game.h"
#include "Artifact.h" /* For class TownArtifact */
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "GameReturns.h"
#include "Landscape.h" /* For GLandscape */
#include "MapCoords.h"
#include "PhysicsConstantsType.h"
#include "PhysicsObject.h"
#include "Player.h"
#include "Rock.h"
#include "Script.h"
#include "Setup.h"

GMobileStaticInfo GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_LAST];

GBaseInfo* GMobileStaticInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MOBILE_STATIC_INFO_LAST;
	return Infos;
}

bool32_t MobileStatic::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&Parent);
		file.ReadIt(XAngle);
		file.ReadIt(ZAngle);
		return true;
	}
	return false;
}

bool32_t MobileStatic::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WritePtr(Parent);
		file.WriteIt(XAngle);
		file.WriteIt(ZAngle);
		return true;
	}
	return false;
}

MobileStatic::MobileStatic(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, float y_angle,
                           float scale)
	: MultiMapFixed(coords, info, y_angle, scale, 0.0f, 0)
{
	Parent = parent;
}

MobileStatic::~MobileStatic() {}

void MobileStatic::ToBeDeleted(bool32_t delete_now)
{
	MultiMapFixed::ToBeDeleted(delete_now);
}

MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float y_angle, float scale)
{
	if (info == &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_BONFIRE])
	{
		return Bonfire::Create(coords, BONFIRE_DEFAULT_TEMPERATURE, y_angle, scale);
	}
	MobileStatic* mobileStatic;
	if (info->BaseOnlyType == MOBILE_STATIC_INFO_ROCK)
	{
		mobileStatic = NEW(88) Rock(coords, info, parent, player, y_angle, scale);
	}
	else if (info == &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
	{
		return NULL;
	}
	else
	{
		mobileStatic = NEW(97) MobileStatic(coords, info, parent, y_angle, scale);
	}
	if (mobileStatic == NULL)
	{
		return NULL;
	}
	mobileStatic->CallVirtualFunctionsForCreation(coords);
	return mobileStatic;
}

MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float x_angle, float y_angle, float z_angle, float scale)
{
	MobileStatic* mobileStatic = NULL;
	if (info == &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
	{
		mobileStatic = (MobileStatic*)GBaseOnly::Create(coords, info);
	}
	else if (info != &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_STREET_LANTERN])
	{
		mobileStatic = Create(coords, info, parent, player, y_angle, scale);
	}
	if (mobileStatic != NULL)
	{
		mobileStatic->SetXYZAnglesAndScale(x_angle, y_angle, z_angle, scale);
	}
	return mobileStatic;
}

GPlayer* MobileStatic::GetPlayer()
{
	if (Parent != NULL)
	{
		return Parent->GetPlayer();
	}
	return &GGame::g_game->players[GGame::g_game->NeutralPlayerIndex];
}

static inline bool IsSamePosition(const MapCoords& a, const MapCoords& b)
{
	return a.WholeX() == b.WholeX() && a.WholeZ() == b.WholeZ() && a.Altitude() == b.Altitude();
}

uint32_t MobileStatic::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		if (Parent == NULL)
		{
			float altitude = relative.altitude;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MOBILE_STATIC),
			        relative.ConvertToText(coordText), GetInfo() - GMobileStaticInfo::Infos, altitude, GetXAngle(),
			        GetYAngle(), GetZAngle(), GetScale());
			GSetup::WriteToFile(this, file, text, strlen(text));
			if (IsTownArtifact() && GetTownArtifact() != NULL)
			{
				static_cast<TownArtifact*>(GetTownArtifact())->SaveObject(file, *origin);
			}
			for (MobileStatic* other = dynamic_cast<MobileStatic*>(Pos.FindType(OBJECT_TYPE_MOBILE_STATIC, NULL));
			     other != NULL; other = dynamic_cast<MobileStatic*>(Pos.FindType(OBJECT_TYPE_MOBILE_STATIC, other)))
			{
				if (IsSamePosition(Pos, other->Pos) && other != this && info == other->info)
				{
					other->CheckAndSetSaved();
				}
			}
			saved = CheckAndSetSaved();
		}
		else
		{
			saved = 0;
		}
	}
	return saved;
}

void MobileStatic::AddToRoutePlan(RPHolder* holder, Creature* creature, int update,
                                  void(__cdecl* add_function)(int object_id, Point2D position, float radius,
                                                              int update))
{
	if (IsFence())
	{
		Object::AddToRoutePlan(holder, creature, update, add_function);
		return;
	}
	SimpleAddToRoutePlan(holder, creature, update, add_function);
}

uint32_t MobileStatic::GetCreatureBeliefType()
{
	return IsRock() ? CREATURE_BELIEF_TYPE_ROCK : CREATURE_BELIEF_TYPE_MOBILE_OBJECT;
}

uint32_t MobileStatic::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                           GestureSystemPacketData* data)
{
	if (IsFence())
	{
		MultiMapFixed* site = Pos.IsWithinBuilingSite();
		if (site != NULL && site->IsResourceStore(GetResourceType()) && site->DeleteObjectAndTakeResource(this, status))
		{
			return GAME_RETURNS_RESOURCE_TAKEN;
		}
	}
	ThrowObjectFromHand(status, false);
	return GAME_RETURNS_REMOVE_FROM_HAND;
}

uint32_t MobileStatic::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	if (GetInfo()->BaseOnlyType == MOBILE_STATIC_INFO_GATE_TOTEM_APE)
	{
		AnimatedStatic* animated = dynamic_cast<AnimatedStatic*>(object);
		if (animated != NULL && (const GAnimatedStaticInfo*)animated->GetInfo() - GAnimatedStaticInfo::Infos ==
		                            ANIMATED_STATIC_INFO_GATE_STONE_PLINTH)
		{
			return 1;
		}
		return 0;
	}
	if (IsFence() && object != NULL && object->IsResourceStore(RESOURCE_TYPE_WOOD))
	{
		return 1;
	}
	return 0;
}

uint32_t MobileStatic::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* data)
{
	if (GetInfo()->BaseOnlyType == MOBILE_STATIC_INFO_GATE_TOTEM_APE)
	{
		AnimatedStatic* animated = dynamic_cast<AnimatedStatic*>(object);
		if (animated != NULL)
		{
			animated->AddGateStone(GetInfo()->GetMesh());
			GoolooGooloo(this);
			ToBeDeleted(false);
			return GAME_RETURNS_RESOURCE_TAKEN;
		}
		return 0;
	}
	if (IsFence() && object != NULL && object->IsResourceStore(RESOURCE_TYPE_WOOD) &&
	    !(Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE) && object->DeleteObjectAndTakeResource(this, status))
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return 0;
}

void MobileStatic::SetXYZAngles(float x_angle, float y_angle, float z_angle)
{
	bool32_t inMap = IsObjectInMap();
	if (inMap)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, GetScale());
	}
	if (inMap)
	{
		InsertMapObject();
	}
}

void MobileStatic::SetXYZAnglesAndScale(float x_angle, float y_angle, float z_angle, float scale)
{
	bool32_t inMap = IsObjectInMap();
	if (inMap)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	SetJustScale(scale);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, scale);
	}
	if (inMap)
	{
		InsertMapObject();
	}
}

void MobileStatic::GetWorldMatrix(LHMatrix* matrix)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
	float scale = GetScale();
	if (scale != 1.0f)
	{
		matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
		matrix->PreScale(scale, scale, scale);
		matrix->SetTranslateOnly(pos);
		return;
	}
	matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
	matrix->SetTranslateOnly(pos);
}

void MobileStatic::GetBoundingSphere(LHPoint& center, float& radius)
{
	float halfHeight = GetHeight() * 0.5f;
	float radius2D = Get2DRadius() * 0.5f;
	radius = (float)sqrt(radius2D * radius2D + halfHeight * halfHeight);
	const MapCoords& pos = Pos;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, center);
	center.y = center.y + halfHeight;
}

void MobileStatic::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (IsFence() && !(Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE))
	{
		Object* hitter = physics_object->GetGameObjectWhoHitMe();
		if (hitter != NULL && hitter->IsResourceStore(RESOURCE_TYPE_WOOD))
		{
			hitter->DeleteObjectAndTakeResource(this, physics_object->status);
		}
	}
}

bool32_t MobileStatic::CreatureMustAvoid(Creature* creature)
{
	return Object::CreatureMustAvoid(creature);
}

bool32_t MobileStatic::IsToy(Creature* creature)
{
	MESH_LIST mesh = GetInfo()->GetMesh();
	return mesh >= MSH_O_TOY_BALL && mesh <= MSH_O_TOY_SKITTLE;
}

bool32_t MobileStatic::IsToyBall(Creature* creature)
{
	return GetInfo()->GetMesh() == MSH_O_TOY_BALL;
}

bool32_t MobileStatic::IsToyDie(Creature* creature)
{
	return GetInfo()->GetMesh() == MSH_O_TOY_DIE;
}

bool32_t MobileStatic::IsToyCuddly(Creature* creature)
{
	return GetInfo()->GetMesh() == MSH_O_TOY_CUDDLY;
}

bool MobileStatic::InteractsWithPhysicsObjects()
{
	if (IsToy(NULL) || IsOlmechead() || IsFence() || IsSingingStone() ||
	    GetInfo()->BaseOnlyType == MOBILE_STATIC_INFO_ROCK || GetInfo()->BaseOnlyType == MOBILE_STATIC_INFO_IDOL)
	{
		return true;
	}
	return MultiMapFixed::InteractsWithPhysicsObjects();
}

bool32_t MobileStatic::IsFence()
{
	MESH_LIST mesh = GetInfo()->GetMesh();
	return mesh == MSH_B_AMCN_FENCE || (mesh > MSH_B_CELT_CRECHE && mesh <= MSH_B_CELT_FENCE_TALL);
}

bool32_t MobileStatic::IsOlmechead()
{
	MOBILE_STATIC_INFO type = (MOBILE_STATIC_INFO)(GetInfo() - GMobileStaticInfo::Infos);
	return type == MOBILE_STATIC_INFO_GATE_TOTEM_APE || type == MOBILE_STATIC_INFO_GATE_TOTEM_BLANK ||
	       type == MOBILE_STATIC_INFO_GATE_TOTEM_COW || type == MOBILE_STATIC_INFO_GATE_TOTEM_TIGER ||
	       type == MOBILE_STATIC_INFO_WEEPING_STONE || type == MOBILE_STATIC_INFO_WEEPING_STONE_REWARD;
}

bool32_t MobileStatic::IsSingingStone()
{
	return GetInfo() - GMobileStaticInfo::Infos == MOBILE_STATIC_INFO_SINGING_STONE_1;
}

HOLD_TYPE MobileStatic::GetHoldType()
{
	if (IsOlmechead() || IsSingingStone())
	{
		return HOLD_TYPE_SIDE;
	}
	if (IsToy(NULL) && (GetInfo()->GetMesh() == MSH_O_TOY_CUDDLY || GetInfo()->GetMesh() == MSH_O_TOY_SKITTLE))
	{
		return HOLD_TYPE_SIDE;
	}
	return HOLD_TYPE_ABOVE;
}

bool MobileStatic::PhysicallyDestroysAbodes()
{
	PHYSICS_CONSTANTS_TYPE type = GetPhysicsConstantsType();
	return type == PHYSICS_CONSTANTS_TYPE_ROCK || type == PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
}

float MobileStatic::GetHoldLoweringMultiplier()
{
	if (IsOlmechead())
	{
		return 0.7f;
	}
	if (IsSingingStone())
	{
		return 0.4f;
	}
	return Object::GetHoldLoweringMultiplier();
}

bool MobileStatic::ChecksVerticesVObjects()
{
	return true;
}

PHYSICS_CONSTANTS_TYPE MobileStatic::GetPhysicsConstantsType()
{
	if (!IsOlmechead() && !IsSingingStone() && GetInfo()->BaseOnlyType != MOBILE_STATIC_INFO_ROCK)
	{
		if (IsFence())
		{
			return PHYSICS_CONSTANTS_TYPE_FENCE;
		}
		if (IsToy(NULL))
		{
			switch (GetInfo()->GetMesh())
			{
			case MSH_O_TOY_BALL:
				return PHYSICS_CONSTANTS_TYPE_TOY_BALL;
			case MSH_O_TOY_DIE:
				return PHYSICS_CONSTANTS_TYPE_TOY_DIE;
			case MSH_O_TOY_CUDDLY:
				return PHYSICS_CONSTANTS_TYPE_TOY_CUDDLY;
			case MSH_O_TOY_BOWLING_BALL:
				return PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
			case MSH_O_TOY_SKITTLE:
				return PHYSICS_CONSTANTS_TYPE_SKITTLE;
			}
		}
		else
		{
			return Object::GetPhysicsConstantsType();
		}
	}
	return PHYSICS_CONSTANTS_TYPE_ROCK;
}

bool32_t MobileStatic::CanBecomeAPhysicsObject()
{
	return true;
}

SCRIPT_OBJECT_TYPE MobileStatic::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MOBILE_STATIC;
}

#ifdef VERSION_BW1WCI
GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale)
{
	GBaseOnly* base = NEW(700) GBaseOnly(coords, info, y_angle, scale);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#else
GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info)
{
	GBaseOnly* base = NEW(583) GBaseOnly(coords, info);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#endif

void GBaseOnly::Release()
{
	if (FootPrint != NULL)
	{
		FootPrint->Release();
		FootPrint = NULL;
	}
	GBaseOnly* previous = NULL;
	GBaseOnly* current = AllBases.Get();
	while (current != this)
	{
		previous = current;
		current = current->next;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		AllBases.Set(next);
	}
}

void GBaseOnly::ReleaseAll()
{
	for (GBaseOnly* base = AllBases.Get(); base != NULL; base = base->next)
	{
		base->Release();
	}
}

void GBaseOnly::ToBeDeleted(bool32_t delete_now)
{
	Release();
	Game3dObject = NULL;
	Object::ToBeDeleted(delete_now);
}

uint32_t GBaseOnly::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		int       baseType = info - GMobileStaticInfo::Infos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_BASE), relative.ConvertToText(coordText),
		        baseType);
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return 0;
}

bool32_t MobileStatic::BlocksTownClearArea() const
{
	return false;
}

RESOURCE_TYPE MobileStatic::GetResourceType()
{
	return IsFence() ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_NONE;
}

int MobileStatic::GetDefaultResource()
{
	if (IsFence())
	{
		return (int)GetWoodValue();
	}
	return 0;
}

void MobileStatic::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(*(LHPoint*)&Game3dObject->matrix._41, GetXAngle(), GetYAngle(), GetZAngle(),
		                          GetScale());
	}
}
