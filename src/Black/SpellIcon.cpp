#include "GameTimeConstants.h"
#include "SpellIcon.h"
#include "SpellSeedGraphic.h"
#include "SpellIconInfo.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h>     /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>         /* For LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h> /* For LH3DMesh::GetVerticesCount */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>    /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>      /* For struct LH3DSubMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h>         /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>              /* For LHListHead */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                   /* For NEW */

#include "Base.h"         /* For Base::operator new */
#include "Game.h"         /* For class GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "GJUtils.h"      /* For GJUtils::GetSharedMesh */
#include "Interface.h"    /* For class GInterface */
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "Player.h"
#include "SpellSeedInfo.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

static const float SpellIconSpellPosRaise = 1.0f;

static LHListHead<SpellSeedGraphic> SpellSeedGraphics;

void* SpellSeedGraphic::operator new(size_t size, const char* file_name, uint32_t line)
{
	return Base::operator new(size);
}

SpellSeedGraphic::SpellSeedGraphic() : Player(NULL)
{
	SetToZero();
	SpellSeedGraphics.AddToFirst(this);
}

SpellSeedGraphic::SpellSeedGraphic(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                   POWER_UP_TYPE power_up)
	: Player(NULL)
{
	SetToZero();
	SeedType = type;
	power_up_type = power_up;
	SpellSeedGraphics.AddToFirst(this);
	Size = size;
	PSys = NULL;
	Pos = coords;
	Player = player;
}

uint32_t SpellSeedGraphic::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED_GRAPHIC;
}

char* SpellSeedGraphic::GetDebugText()
{
	return "SpellSeedGraphic:";
}

const char* SpellSeedGraphic::GetText()
{
	return "Seed Graphics";
}

void SpellSeedGraphic::SetToZero()
{
	power_up_type = POWER_UP_TYPE_NONE;
	SeedType = SPELL_SEED_TYPE_NONE;
	InterpolateParticles = true;
	BandScale = 1.0f;
	Size = 1.0f;
	PSys = NULL;
	Player = NULL;
	Game3dObject = NULL;
	PUBand = NULL;
	BandPos.z = 0.0f;
	BandPos.y = 0.0f;
	BandPos.x = 0.0f;
	BandAngle = 0.0f;
	BandSpinAngle = 0.0f;
	YAngle = 0.0f;
	PulsePhase = 0.0f;
	UVFrame = 0.0f;
	BandAlpha = 60;
}

void SpellSeedGraphic::ToBeDeleted(bool32_t delete_now)
{
	SpellSeedGraphics.Remove(this);
	if (Game3dObject)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (PUBand)
	{
		PUBand->Release();
		PUBand = NULL;
	}
	if (PSys)
	{
		delete PSys;
		PSys = NULL;
	}
	GameThingWithPos::ToBeDeleted(false);
}

void SpellSeedGraphic::SetPowerUpType(POWER_UP_TYPE type)
{
	power_up_type = type;
	if (type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

void SpellSeedGraphic::CreatePUBand()
{
	if (PUBand == NULL)
	{
		PUBand = Game3DObject::Create(LH3DObject::STATIC);
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.cull = true;
		props.AlphaBlend = false;
		LH3DMesh* mesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
		PUBand->SetMesh(mesh, NULL, NULL);
	}
}

float SpellSeedGraphic::GetScale()
{
	return Size;
}

void SpellSeedGraphic::UpdateOnly(int game_time_inc)
{
	if (PSys)
	{
		PSysProcessInfo info;
		PSys->Process(info, game_time_inc);
	}
}

void SpellSeedGraphic::SetAutoUpdate(bool auto_update)
{
	InterpolateParticles = false;
}

GPlayer* SpellSeedGraphic::GetPlayer()
{
	return Player;
}

void SpellSeedGraphic::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	Player = player;
	if (PSys)
	{
		PSys->SetPlayer(player);
	}
}

GSpellSeedInfo* SpellSeedGraphic::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SeedType];
}

int SpellSeedGraphic::ForDrawFXGetNumVertices()
{
	if (Game3dObject != NULL)
	{
		return Game3dObject->GetMesh()->GetVerticesCount();
	}
	return 0;
}

bool SpellSeedGraphic::ForDrawFXGetVertexPos(int index, LHPoint* pos)
{
	if (Game3dObject != NULL)
	{
		LH3DMesh* mesh = Game3dObject->GetMesh();
		if (mesh != NULL)
		{
			if (index > mesh->GetVerticesCount())
			{
				return false;
			}
			LH3DSubMesh** submesh = mesh->GetListPtrSubmesh();
			LH3DSubMesh** submeshEnd = submesh + mesh->GetSubmeshCount();
			for (; submesh < submeshEnd; submesh++)
			{
				LH3DPrimitive** primitive = (*submesh)->GetListPtrPrimitive();
				LH3DPrimitive** primitiveEnd = primitive + (*submesh)->GetPrimitiveCount();
				for (; primitive < primitiveEnd; primitive++)
				{
					int count = (*primitive)->GetVerticesCount();
					if (index < count)
					{
						LH3DVertex* vertex = (*primitive)->GetListVertex() + index;
						pos->Set(vertex->position);
						Game3dObject->matrix.TransformPoint(*pos);
						return true;
					}
					index -= count;
				}
			}
		}
	}
	return false;
}

bool32_t SpellSeedGraphic::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(BandAlpha);
		file.ReadIt(BandScale);
		file.ReadIt(BandPos);
		file.ReadIt(InterpolateParticles);
		file.ReadIt(SeedType);
		file.ReadPtr((GameThing**)&Player);
		file.ReadIt(Size);
		file.ReadIt(power_up_type);
		return true;
	}
	return false;
}

bool32_t SpellSeedGraphic::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(BandAlpha);
		file.WriteIt(BandScale);
		file.WriteIt(BandPos);
		file.WriteIt(InterpolateParticles);
		file.WriteIt(SeedType);
		file.WritePtr(Player);
		file.WriteIt(Size);
		file.WriteIt(power_up_type);
		return true;
	}
	return false;
}

SpellIcon::TChargingData::TChargingData()
{
	PulseObject = NULL;
	LightSheetInitialised = false;
	field_0x74 = 0;
	field_0x70 = -1;
}

SpellIcon::TChargingData::~TChargingData()
{
	if (PulseObject)
	{
		PulseObject->Release();
	}
	if (LightSheetInitialised)
	{
		light_sheet.Close();
	}
}

SpellIcon::SpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info,
                     float y_angle, float scale, float percent_built, int under_construction)
	: MultiMapFixed(coords, icon_info, y_angle, scale, percent_built, under_construction)
{
	SetToZero();
	this->seed_info = seed_info;
	SpellCoords = Pos;
}

SpellIcon::~SpellIcon() {}

void SpellIcon::ToBeDeleted(bool32_t delete_now)
{
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (graphic.Get())
	{
		graphic.Get()->ToBeDeleted(false);
		graphic = NULL;
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

bool SpellIcon::InteractsWithPhysicsObjects()
{
	return false;
}

void SpellIcon::SetToZero()
{
	field_0x84 = 0;
	graphic = NULL;
	SpecularColor = 0;
	SpellCoords.x = 0;
	SpellCoords.z = 0;
	SpellCoords.altitude = 0.0f;
}

int SpellIcon::GetSpellIconPlacementIndex()
{
	return 0;
}

void SpellIcon::GetSpellPos(MapCoords* pos)
{
	GetSpecialPos(0, pos);
	pos->altitude += SpellIconSpellPosRaise;
}

void SpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	LH3DMesh* mesh = Game3dObject->GetMesh();
	mesh->flags |= LH3D_MESH_FLAGS_UNKNOWN_15;
	Game3dObject->SetShadowOnTexture(true);
}

void SpellIcon::Create3DObject()
{
	Game3dObject = Game3DObject::Create(Pos, LH3DObject::STATIC, info->GetMesh(), GetYAngle(), GetScale());
	if (Game3dObject)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		Create3DSpellObject();
	}
}

void SpellIcon::Create3DSpellObject()
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		MapCoords coords;
		GetSpellPos(&coords);
		graphic = SpellSeedGraphic::Create(coords, GetSpellSeedType(), GetPlayer(), 1.0f, POWER_UP_TYPE_NONE);
		if (graphic.Get())
		{
			graphic.Get()->SetAutoUpdate(false);
		}
	}
}

GMagicEffectInfo* SpellIcon::GetMagicEffectInfo(GESTURE_TYPE gesture)
{
	return GetMagicInfo(gesture)->GetMagicEffectInfo();
}

GMagicInfo* SpellIcon::GetMagicInfoFromPULevel(POWER_UP_TYPE power_up)
{
	return seed_info->GetMagicInfoFromPULevel(power_up);
}

GMagicInfo* SpellIcon::GetMagicInfo(GESTURE_TYPE gesture)
{
	return seed_info->GetMagicInfo(gesture);
}

bool32_t SpellIcon::GetInteract()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		if (GGame::g_game->MyInterface()->GetInteractObject() == this)
		{
			return true;
		}
	}
	return false;
}

GSpellSeedInfo* SpellIcon::GetSpellSeedInfo() const
{
	return (GSpellSeedInfo*)seed_info.Get();
}

SPELL_SEED_TYPE SpellIcon::GetSpellSeedType()
{
	return (SPELL_SEED_TYPE)(seed_info.Get() - GSpellSeedInfo::Infos);
}

MAGIC_TYPE SpellIcon::GetMagicType()
{
	return seed_info->GetFirstMagicType();
}

uint32_t SpellIcon::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (IsFunctional())
	{
		if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
		{
			return 1;
		}
		if (GetPlayer() == status->GetPlayer())
		{
			return 1;
		}
	}
	return 0;
}

GPlayer* SpellIcon::GetPlayer()
{
	if (GetWorshipSite())
	{
		return GetWorshipSite()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

void SpellIcon::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	if (graphic.Get())
	{
		graphic.Get()->SetPlayer(player);
	}
}

uint32_t SpellIcon::Process()
{
	return 1;
}

int SpellIcon::MoveMapObject(const MapCoords& coords)
{
	int result = Object::MoveMapObject(coords);
	if (Game3dObject)
	{
		SetPositionOnMap(Game3dObject, coords, GetYAngle(), GetScale());
	}
	if (graphic.Get())
	{
		MapCoords pos;
		GetSpellPos(&pos);
		graphic.Get()->MoveMapObject(pos);
	}
	return result;
}

void SpellIcon::DrawSpellSeedGraphic(uint8_t alpha)
{
	if (graphic.Get() && IsDrawSeedGraphic())
	{
		graphic.Get()->UpdateOnly(LH3DTech::g_game_time_inc);
		graphic.Get()->DrawSpellGraphic(this, false, true, alpha);
	}
}

bool32_t SpellIcon::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteInfo(seed_info.Get());
		file.WriteIt(SpellCoords);
		file.WriteIt(SpecularColor);
		return true;
	}
	return false;
}

bool32_t SpellIcon::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadInfo((const GBaseInfo**)&seed_info);
		file.ReadIt(SpellCoords);
		file.ReadIt(SpecularColor);
		return true;
	}
	return false;
}

GBaseInfo* GSpellIconInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_ICON_INFO_LAST;
	return Infos;
}
