#include "GameTimeConstants.h"
#include "CitadelPart.h"

#include "Citadel.h"
#include "CitadelHeart.h"
#include "CitadelPartInfo.h"
#include "Game3DObject.h"
#include "PlannedCitadelPart.h"
#include "PlannedMultiMapFixed.h"
#include "GameOSFile.h"

CitadelPart::CitadelPart(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* parent_citadel, float y_angle,
                         float scale, float food, int wood)
	: MultiMapFixed(coords, info, y_angle, scale, food, wood)
{
	citadel.Set(parent_citadel);
	SetLife(((const GCitadelPartInfo*)this->info)->life);
	Influence = ((const GCitadelPartInfo*)this->info)->influence;
	if (citadel.Get() != NULL)
	{
		citadel.Get()->PartList.AddToFirst(this);
	}
}

CitadelPart::~CitadelPart() {}

void CitadelPart::ToBeDeleted(int param_1)
{
	if (GetCitadel() != NULL)
	{
		GetCitadel()->PartList.Remove(this);
	}
	MultiMapFixed::ToBeDeleted(param_1);
}

uint32_t CitadelPart::DestroyedByEffect(GPlayer* param_1, float param_2)
{
	return 0;
}

bool32_t CitadelPart::CanBeDestroyedBySpell(Spell* spell)
{
	return false;
}

bool32_t GCitadelPartInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale,
                                             Citadel* citadel) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != 0;
}

PlannedCitadelPart::PlannedCitadelPart(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* parent_citadel,
                                       float y_angle, float scale)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	citadel.Set(parent_citadel);
	if (parent_citadel != NULL)
	{
		parent_citadel->PlannedPartList.AddToFirst(this);
	}
}

void PlannedCitadelPart::ToBeDeleted(int param_1)
{
	if (citadel.Get() != NULL)
	{
		citadel->PlannedPartList.Remove(this);
	}
	GameThingWithPos::ToBeDeleted(param_1);
}

bool32_t PlannedCitadelPart::Save(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Save(file))
	{
		file.WritePtr(citadel.Get());
		return true;
	}
	return false;
}

bool32_t PlannedCitadelPart::Load(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&citadel);
		return true;
	}
	return false;
}

GPlayer* CitadelPart::GetPlayer()
{
	return citadel.Get()->owner.Get();
}

void CitadelPart::CallVirtualFunctionsForCreation(const MapCoords& param_1)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(param_1);
	Game3dObject->UpdateMelting();
}

void* CitadelPart::GetActualObjectToEffect(GPlayer* param_1, bool param_2)
{
	Citadel* parent = GetCitadel();
	if (parent != NULL)
	{
		CitadelHeart* heart = parent->heart.Get();
		if (heart != NULL)
		{
			void* result = heart->GetActualObjectToEffect(param_1, param_2);
			if (result == heart && GetLife() > 0.0f)
			{
				return this;
			}
			return result;
		}
	}
	return Object::GetActualObjectToEffect(param_1, param_2);
}

void CitadelPart::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2)
{
	Citadel* parent = GetCitadel();
	if (parent != NULL)
	{
		CitadelHeart* heart = parent->heart.Get();
		if (heart != NULL)
		{
			heart->ReactToPhysicsImpact(param_1, true);
			return;
		}
	}
	Object::ReactToPhysicsImpact(param_1, param_2);
}

bool32_t CitadelPart::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteIt(Influence);
		file.WritePtr(citadel.Get());
		file.WritePtr(GameThing0x88.Get());
		return true;
	}
	return false;
}

bool32_t CitadelPart::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadIt(Influence);
		file.ReadPtr((GameThing**)&citadel);
		file.ReadPtr((GameThing**)&GameThing0x88);
		return true;
	}
	return false;
}
