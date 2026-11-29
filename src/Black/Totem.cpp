#include "GameTimeConstants.h"
#include "Totem.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMesh */

#include "ColourConstants.h" /* For White */
#include "ControlHand.h"     /* For struct ControlHandUpdateInfo */
#include "Creature.h"        /* For class Creature */
#include "Game.h"            /* For class GGame */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Packet.h"          /* For enum PACKET_TYPE */
#include "Player.h"          /* For class GPlayer */
#include "Reaction.h"        /* For class Reaction */

const float TotemMinHeightScale = 0.35f;

Totem::Totem(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
             int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	StartPos = Pos;
}

void Totem::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

void Totem::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

void Totem::DeleteDependancys()
{
	if (GetTown() != NULL && GetTown()->GetTotem() == this)
	{
		GetTown()->SetTotem(NULL);
	}
	Abode::DeleteDependancys();
}

void Totem::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(coords);
	LH3DMesh* mesh = Game3dObject->GetMesh();
	mesh->flags |= LH3D_MESH_FLAGS_UNKNOWN_15;
}

Totem* Totem::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                     float food, int wood)
{
	Totem* totem = NEW(60) Totem(coords, info, town, y_angle, scale, food, wood);
	if (totem != NULL)
	{
		totem->CallVirtualFunctionsForCreation(coords);
	}
	return totem;
}

bool32_t Totem::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	if (GetPlayer() == status->GetPlayer() && IsFunctional() && IsBuilt())
	{
		return true;
	}
	return false;
}

bool32_t Totem::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	Creature* creature = status->GetPlayer()->creature.Get();
	if (creature != NULL)
	{
		creature->UpdateDesiresAfterObservingPlayerAction(CREATURE_DESIRE_TO_IMPRESS);
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_USING_TOTEM, status->GetPlayer(), true);
	return true;
}

bool32_t Totem::NetworkUnfriendlyStartLockedSelect()
{
	InteractPos = Pos;
	return true;
}

bool32_t Totem::NetworkUnfriendlyEndLockedSelect()
{
	GGame::g_game->SetPacket(PACKET_TYPE_MOVE_TOTEM, GetIndexOffset(), InteractPos);
	return true;
}

bool32_t Totem::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	return true;
}

bool32_t Totem::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (Flags & 0x10)
	{
		float height = InteractPos.Altitude();
		float startHeight = StartPos.Altitude();
		float range = GetTotemRange();
		float offset = height - startHeight + info->HeightChange;
		if (offset < -range)
		{
			offset = -range;
		}
		else if (offset > 0.0f)
		{
			offset = 0.0f;
		}
		InteractPos.SetAltitude(StartPos.Altitude() + offset);
	}
	return true;
}

void Totem::InitWorshipPercentageOnTotemHeight()
{
	float height = Pos.Altitude();
	float startHeight = StartPos.Altitude();
	float range = GetTotemRange();
	float percentage = (range - (float)fabs(height - startHeight)) / range;
	if (percentage < 0.0f)
	{
		percentage = 0.0f;
	}
	else if (percentage > 1.0f)
	{
		percentage = 1.0f;
	}
	SetWorshipPercentage(percentage);
}

float Totem::GetTotemHeightOnWorshipPercentage()
{
	float range = GetTotemRange();
	return GetWorshipPercentage() * range - range;
}

void Totem::InitTotemPosFromWorshipPercentage()
{
	float height = GetTotemHeightOnWorshipPercentage();
	Pos.SetAltitude(StartPos.Altitude() + height);
}

void Totem::DebugText(int param_1) {}

float Totem::GetTotemRange()
{
	float scale = GetScale();
	return (1.0f - TotemMinHeightScale) * Game3dObject->GetMesh()->GetBoundingBox().size.y * scale * 2.0f;
}

void Totem::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		GetTown()->SetTotem(this);
	}
}

bool32_t Totem::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadIt(InteractPos);
		file.ReadIt(StartPos);
		return true;
	}
	return false;
}

bool32_t Totem::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteIt(InteractPos);
		file.WriteIt(StartPos);
		return true;
	}
	return false;
}
