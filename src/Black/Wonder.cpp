#include "GameTimeConstants.h"
#include "Wonder.h"
#include "AbodeInfo.h"    /* For class GAbodeInfo */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "Player.h"       /* For class GPlayer */
#include "TribeInfo.h"    /* For class GTribeInfo */

Wonder::Wonder(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
               int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	SetToZero();
}

void Wonder::ToBeDeleted(int delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

void Wonder::DeleteDependancys()
{
	RemoveFromPlayer();
	Abode::DeleteDependancys();
}

Wonder* Wonder::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
{
	Wonder* wonder = NEW(37) Wonder(coords, info, town, y_angle, scale, food, wood);
	if (wonder != NULL)
	{
		wonder->SetPower(scale);
		wonder->CallVirtualFunctionsForCreation(coords);
		if (wonder->IsBuilt())
		{
			wonder->AddToPlayer();
		}
	}
	return wonder;
}

void Wonder::SetFunctional(bool32_t functional) {}

void Wonder::MakeFunctional()
{
	Abode::MakeFunctional();
}

bool32_t Wonder::Built()
{
	bool32_t result = Abode::Built();
	AddToPlayer();
	return result;
}

void Wonder::RemoveFromPlayer()
{
	if (GetPlayer() != NULL)
	{
		GTribeInfo* tribe = GetTribe();
		if (tribe != NULL && IsBuilt())
		{
			GetPlayer()->MaxTribalPower[tribe->GetTribeType()] -= GetPower();
		}
	}
}

void Wonder::AddToPlayer()
{
	if (GetPlayer() != NULL)
	{
		GTribeInfo* tribe = GetTribe();
		if (tribe != NULL && IsBuilt())
		{
			GetPlayer()->MaxTribalPower[tribe->GetTribeType()] += GetPower();
		}
	}
}

float Wonder::GetPower()
{
	return power;
}

GTribeInfo* Wonder::GetTribe()
{
	return &GTribeInfo::GetInfo()[GetInfo()->tribe_type];
}

void Wonder::SetToZero()
{
	power = 0.0f;
}

void Wonder::SetPower(float new_power)
{
	power = new_power;
}

bool32_t Wonder::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteIt(power);
		return true;
	}
	return false;
}

bool32_t Wonder::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadIt(power);
		return true;
	}
	return false;
}

void Wonder::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	if (Game3dObject->IsStaticMorphable())
	{
		Game3dObject->UpdateMelting();
	}
}

LH3DObject::ObjectType Wonder::Get3DType()
{
	switch (GetInfo()->tribe_type)
	{
	case TRIBE_TYPE_AFRICAN:
	case TRIBE_TYPE_AZTEC:
	case TRIBE_TYPE_EGYPTIAN:
	case TRIBE_TYPE_GREEK:
		return LH3DObject::STATIC;
	case TRIBE_TYPE_CELTIC:
	case TRIBE_TYPE_JAPANESE:
	case TRIBE_TYPE_INDIAN:
	case TRIBE_TYPE_NORSE:
		return LH3DObject::MORPHABLE;
	}
	return LH3DObject::MORPHABLE;
}

void Wonder::ReactToPhysicsImpact(PhysicsObject* physics)
{
	Abode::ReactToPhysicsImpact(physics, false);
}
