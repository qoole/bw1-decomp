#include "GameTimeConstants.h"
#include "Workshop.h"

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "AbodeInfo.h"
#include "Audio.h"
#include "BuildingSite.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "Pot.h"
#include "PotInfo.h"
#include "Scaffold.h"
#include "ScaffoldInfo.h"
#include "PotStructure.h"
#include "ShowNeedsInfo.h"
#include "ShowNeedsVisuals.h"
#include "SoundTag.h"
#include "Town.h"
#include "Utils.h"
#include "WorkshopBuildingSite.h"

Workshop::Workshop() : next(), Scaffolds()
{
	NeedsVisuals = NULL;
}

LH3DObject::ObjectType Workshop::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t Workshop::IsWorkshop()
{
	return true;
}

bool32_t Workshop::IsWorkshop(Creature* creature)
{
	return true;
}

bool32_t Workshop::CanActAsAContainer(Creature* creature)
{
	return false;
}

bool32_t Workshop::IsStoragePit(Creature* creature)
{
	return false;
}

uint32_t Workshop::GetSaveType()
{
	return GAME_THING_TYPE_WORKSHOP;
}

char* Workshop::GetDebugText()
{
	return "WorkShop:";
}

Workshop::Workshop(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
                   int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood), next(), Scaffolds()
{
	SetToZero();
	NeedsVisuals = NULL;
}

Workshop::~Workshop()
{
	if (ScaffoldPreview != NULL)
	{
		ScaffoldPreview->Release();
		ScaffoldPreview = NULL;
	}
}

void Workshop::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	ScaffoldPreview = Game3DObject::Create(LH3DObject::STATIC);
	if (NeedsVisuals == NULL && !(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		NeedsVisuals =
			NEW(69) ShowNeedsVisuals(coords, this, &GShowNeedsInfo::GetInfo()[SHOW_NEEDS_INFO_WORKSHOP_WOOD]);
	}
	Abode::CallVirtualFunctionsForCreation(coords);
	Game3dObject->UpdateMelting();
}

void Workshop::SetToZero()
{
	memset(ScaffoldSlots, 0, WORKSHOP_MAX_SCAFFOLDS);
	ProductionTimeLeft = 0;
	WoodPile = NULL;
	NumScaffolds = 0;
}

void Workshop::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	if (WoodPile != NULL)
	{
		WoodPile->SetMultiMapFixed(NULL);
		WoodPile->ToBeDeleted(delete_now);
		WoodPile = NULL;
	}
	if (NeedsVisuals != NULL)
	{
		NeedsVisuals->ToBeDeleted(delete_now);
		NeedsVisuals = NULL;
	}
	Abode::ToBeDeleted(delete_now);
}

void Workshop::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		GetTown()->RemoveWorkshop(this);
	}
	LHLinkedNode<Scaffold*>* node;
	while ((node = Scaffolds.head.Get()) != NULL)
	{
		Scaffold* scaffold = node->payload;
		if (scaffold == NULL)
		{
			break;
		}
		if (scaffold->IsAvailable())
		{
			scaffold->object = NULL;
		}
		Scaffolds.Remove(scaffold);
	}
	Abode::DeleteDependancys();
}

Workshop* Workshop::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                           float food, int wood)
{
	Workshop* workshop = NEW(130) Workshop(coords, info, town, y_angle, scale, food, wood);
	if (workshop != NULL)
	{
		workshop->CallVirtualFunctionsForCreation(coords);
		workshop->CreatePileWood();
	}
	return workshop;
}

uint32_t Workshop::GetNumScaffolds()
{
	return NumScaffolds;
}

uint32_t Workshop::GetNextScaffoldIndex()
{
	for (uint32_t i = 0; i < WORKSHOP_MAX_SCAFFOLDS; i++)
	{
		if (!ScaffoldSlots[i])
		{
			return i;
		}
	}
	return 0;
}

void Workshop::CreatePileWood()
{
	if (WoodPile == NULL)
	{
		float     yAngle = 0.0f;
		MapCoords position = GetResourcePosAndYAngle(RESOURCE_TYPE_WOOD, -1, &yAngle);
		WoodPile =
			Pot::Create(position, &GPotInfo::GetInfo()[POT_INFO_MAGIC_WOOD], 0, this, NULL, false, yAngle, 1.0f, false);
	}
}

MapCoords Workshop::GetResourcePosAndYAngle(RESOURCE_TYPE type, unsigned long index, float* y_angle)
{
	if (type == RESOURCE_TYPE_WOOD && Game3dObject != NULL)
	{
		MapCoords pos;
		if (Game3dObject->GetSpecialPos(4, pos, *y_angle))
		{
			return pos;
		}
	}
	*y_angle = 0.0f;
	return Pos;
}

MapCoords Workshop::GetResourcePos(RESOURCE_TYPE type, uint32_t index)
{
	float yAngle = 0.0f;
	return GetResourcePosAndYAngle(type, index, &yAngle);
}

void Workshop::RemovePotFromStructure(PotStructure* structure)
{
	if (WoodPile == structure)
	{
		DoResourceRemoving(structure->GetResourceType(), structure->ResourceAmount, NULL, NULL);
		WoodPile = NULL;
	}
	MultiMapFixed::RemovePotFromStructure(structure);
}

void Workshop::UnreferencedEmptyFunction(int value) {}

void Workshop::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		Town* town = GetTown();
		town->DesireDirty = true;
		town->DesireDirtyTimer = 0;
		GetTown()->AddWorkshop(this);
	}
}

uint32_t Workshop::Process()
{
	if (IsFunctional())
	{
		if (ProductionTimeLeft != 0)
		{
			if (--ProductionTimeLeft == 0)
			{
				CompleteProduction();
			}
		}
		else if (GetSpaceInStore() != 0)
		{
			if (GetResource(RESOURCE_TYPE_WOOD) >= GetProduceInfo()->WoodValue)
			{
				StartProduction();
			}
		}
	}
	Scaffold* scaffold = Scaffolds.GetHead();
	while (scaffold != NULL)
	{
		Scaffold* next = scaffold->next.Get();
		if (!scaffold->OnlyRecentlyPlaced())
		{
			scaffold->RemoveFromWorkshop();
		}
		scaffold = next;
	}
	NeedsVisuals->Process(GetVisualWoodDesire());
	return Abode::Process();
}

void Workshop::StartProduction()
{
	if (GetResource(RESOURCE_TYPE_WOOD) >= GetProduceInfo()->WoodValue)
	{
		RemoveResource(RESOURCE_TYPE_WOOD, GetProduceInfo()->WoodValue, NULL, NULL);
		ProductionTimeLeft = (int)GetInfo()->TimeEachMobileObjectTakesToProduce;
		SoundTag::Create(this, LH_SAMPLE_G_WORKSHOP, false, 2, -1, 0, 1, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	}
}

void Workshop::CompleteProduction()
{
	uint32_t  index = GetNextScaffoldIndex();
	float     xAngle;
	float     yAngle;
	float     zAngle;
	MapCoords pos = GetScaffoldCreatePos(index, xAngle, yAngle, zAngle);
	Scaffold* scaffold = Scaffold::Create(pos, GetProduceInfo(), GetTown(), this, yAngle, 1.0f);
	if (scaffold != NULL)
	{
		scaffold->SetScaffoldValue(1);
		AddScaffold(scaffold);
		scaffold->WorkshopPosition = (uint8_t)index;
		ScaffoldSlots[index] = WORKSHOP_SCAFFOLD_SLOT_2;
		LHPoint              point = GetPos().GetLHPoint();
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_SCAFFOLDREADY_01;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = point.x;
		options.YPos = point.y;
		options.ZPos = point.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	ProductionTimeLeft = 0;
	SoundTag::Remove(this, LH_SAMPLE_G_WORKSHOP, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

GScaffoldInfo* Workshop::GetProduceInfo()
{
	return GScaffoldInfo::GetInfo();
}

MapCoords Workshop::GetScaffoldCreatePos(unsigned long position, float& x_angle, float& y_angle, float& z_angle)
{
	unsigned long index;
	switch (position)
	{
	case 0:
		index = WORKSHOP_EP_SCAFFOLD_0;
		break;
	case 1:
		index = WORKSHOP_EP_SCAFFOLD_1;
		break;
	case 2:
		index = WORKSHOP_EP_SCAFFOLD_2;
		break;
	default:
		index = position;
		break;
	}
	MapCoords pos;
	Game3dObject->GetSpecialPos(index, pos, y_angle, x_angle, z_angle);
	pos.altitude = 0.0f;
	return pos;
}

int Workshop::GetSpaceInStore()
{
	return WORKSHOP_MAX_SCAFFOLDS - (ProductionTimeLeft != 0) - GetNumScaffolds();
}

uint32_t Workshop::GetWoodNeedToProduce()
{
	int space = GetSpaceInStore();
	if (space > 0)
	{
		uint32_t wood = GetResource(RESOURCE_TYPE_WOOD);
		uint32_t need = GetProduceInfo()->WoodValue * space - wood;
		return need > 0 ? need : 0;
	}
	return 0;
}

float Workshop::GetDesireToBeSupplied()
{
	if (GetSpaceInStore() == 0 && GetVisualWoodDesire() <= 0.0f)
	{
		return 0.0f;
	}
	return 1.0f;
}

float Workshop::GetVisualWoodDesire()
{
	float wood = (float)GetResource(RESOURCE_TYPE_WOOD);
	float desire =
		(wood + WORKSHOP_WOOD_DESIRE_EPSILON) / ((float)GetProduceInfo()->WoodValue + WORKSHOP_WOOD_DESIRE_EPSILON);
	if (desire >= 1.0f)
	{
		desire = 1.0f;
	}
	return 1.0f - desire;
}

void Workshop::AddScaffold(Scaffold* scaffold)
{
	if (scaffold != NULL)
	{
		Scaffolds.Add(scaffold);
	}
	NumScaffolds++;
}

void Workshop::RemoveScaffold(Scaffold* scaffold)
{
	if (Scaffolds.IsThisInList(scaffold))
	{
		Scaffolds.Remove(scaffold);
		NumScaffolds--;
		ScaffoldSlots[scaffold->GetWorkshopPosition()] = WORKSHOP_SCAFFOLD_SLOT_EMPTY;
		if (NumScaffolds == WORKSHOP_MAX_SCAFFOLDS - 1 && GetTown() != NULL)
		{
			Town* town = GetTown();
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
		}
	}
}

void Workshop::ClearScaffoldSlot(uint32_t position)
{
	if (position < WORKSHOP_MAX_SCAFFOLDS)
	{
		ScaffoldSlots[position] = WORKSHOP_SCAFFOLD_SLOT_EMPTY;
	}
}

Scaffold* Workshop::GetNearestScaffold(GameThingWithPos* thing)
{
	Scaffold* nearest = NULL;
	float     nearestDistance = 1000000.0f;
	for (LHLinkedNode<Scaffold*>* node = Scaffolds.head.Get(); node != NULL; node = node->next.Get())
	{
		Scaffold* scaffold = dynamic_cast<Scaffold*>(node->payload);
		float     distance = GUtils::GetDistanceInMetres(thing->Pos, scaffold->Pos);
		if (distance < nearestDistance)
		{
			nearestDistance = distance;
			nearest = scaffold;
		}
	}
	return nearest;
}

bool32_t Workshop::HasScaffold(Scaffold* scaffold)
{
	return Scaffolds.IsThisInList(scaffold);
}

uint32_t Workshop::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                               const MapCoords* coords, int from_other_player)
{
	uint32_t added = 0;
	if (amount > 0)
	{
		if (GetResource(type) == 0 && GetTown() != NULL)
		{
			Town* town = GetTown();
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
		}
		if (type == RESOURCE_TYPE_WOOD)
		{
			if (WoodPile == NULL)
			{
				CreatePileWood();
			}
			if (WoodPile != NULL && WoodPile->IsAvailable())
			{
				added = WoodPile->JustAddResource(RESOURCE_TYPE_WOOD, amount, poisoned);
			}
		}
		DoResourceAdding(type, added, NULL, poisoned, *coords, from_other_player);
	}
	return added;
}

uint32_t Workshop::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	if (type == RESOURCE_TYPE_WOOD && WoodPile != NULL)
	{
		uint32_t removed = WoodPile->JustRemoveResource(RESOURCE_TYPE_WOOD, amount, NULL);
		return DoResourceRemoving(RESOURCE_TYPE_WOOD, removed, status, poisoned);
	}
	return DoResourceRemoving(type, amount, status, poisoned);
}

bool32_t Workshop::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	DoDeleteObjectAndTakeResource(object, status);
	return true;
}

bool32_t Workshop::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(WoodPile);
		file.WritePtr(NeedsVisuals);
		file.WriteIt(ProductionTimeLeft);
		file.WriteIt(NumScaffolds);
		file.WriteArray(ScaffoldSlots, WORKSHOP_MAX_SCAFFOLDS);
		file.WriteSafe(Scaffolds);
		return true;
	}
	return false;
}

bool32_t Workshop::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&WoodPile);
		file.ReadPtr((GameThing**)&NeedsVisuals);
		file.ReadIt(ProductionTimeLeft);
		file.ReadIt(NumScaffolds);
		file.ReadArray(ScaffoldSlots);
		file.ReadSafe(Scaffolds);
		return true;
	}
	return false;
}

void Workshop::ResolveLoad()
{
	Object::ResolveLoad();
}

uint32_t Workshop::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state == VILLAGER_DISCIPLE_NONE && status->GetPlayer() == villager->GetPlayer() && GetTown() != NULL &&
	    !GetTown()->Uninhabitable)
	{
		return VILLAGER_DISCIPLE_CRAFTSMAN;
	}
	return state;
}

bool32_t Workshop::IsPosWithinScaffoldAreas(MapCoords& pos)
{
	if (GUtils::GetDistanceInMetres(Pos, pos) > WORKSHOP_SCAFFOLD_AREA_RADIUS)
	{
		return false;
	}
	return IsCloseToEP(WORKSHOP_EP_STORE, pos, WORKSHOP_EP_STORE_RADIUS) |
	       IsCloseToEP(WORKSHOP_EP_SCAFFOLD_0, pos, WORKSHOP_EP_SCAFFOLD_RADIUS) |
	       IsCloseToEP(WORKSHOP_EP_SCAFFOLD_1, pos, WORKSHOP_EP_SCAFFOLD_RADIUS) |
	       IsCloseToEP(WORKSHOP_EP_SCAFFOLD_2, pos, WORKSHOP_EP_SCAFFOLD_RADIUS);
}

bool32_t Workshop::IsCloseToEP(uint32_t index, MapCoords& pos, float radius)
{
	MapCoords special;
	Game3dObject->GetSpecialPos(index, special);
	return GUtils::GetDistanceInMetres(pos, special) < radius;
}

bool32_t Workshop::CheckSnapToPoint(Scaffold* scaffold)
{
	bool32_t isClose = IsCloseToEP(WORKSHOP_EP_SCAFFOLD_0, scaffold->Pos, WORKSHOP_EP_SNAP_RADIUS);
	isClose |= IsCloseToEP(WORKSHOP_EP_SCAFFOLD_1, scaffold->Pos, WORKSHOP_EP_SNAP_RADIUS);
	isClose |= IsCloseToEP(WORKSHOP_EP_SCAFFOLD_2, scaffold->Pos, WORKSHOP_EP_SNAP_RADIUS);
	if (isClose)
	{
		if (scaffold->object.Get() != this)
		{
			if (GetSpaceInStore() == 0)
			{
				return false;
			}
			scaffold->RemoveFromWorkshop();
			AddScaffold(scaffold);
			scaffold->object = this;
			scaffold->WorkshopPosition = (uint8_t)GetNextScaffoldIndex();
		}
		SnapToEP(scaffold);
		return true;
	}
	return false;
}

void Workshop::SnapToEP(Scaffold* scaffold)
{
	unsigned long index;
	switch (scaffold->GetWorkshopPosition())
	{
	case 0:
		index = WORKSHOP_EP_SCAFFOLD_0;
		break;
	case 1:
		index = WORKSHOP_EP_SCAFFOLD_1;
		break;
	case 2:
		index = WORKSHOP_EP_SCAFFOLD_2;
		break;
	default:
		index = WORKSHOP_EP_SCAFFOLD_2;
		break;
	}
	MapCoords pos;
	float     yAngle = 0.0f;
	float     xAngle = 0.0f;
	float     zAngle = 0.0f;
	Game3dObject->GetSpecialPos(index, pos, yAngle, xAngle, zAngle);
	pos.altitude = 0.0f;
	scaffold->RemoveMapObject();
	scaffold->SetPos(pos);
	scaffold->SetXYZAngles(xAngle, yAngle, zAngle);
	scaffold->InsertMapObject();
	ScaffoldSlots[scaffold->GetWorkshopPosition()] = WORKSHOP_SCAFFOLD_SLOT_2;
}

void Workshop::ScaffoldMoved(Scaffold* scaffold)
{
	ScaffoldSlots[scaffold->GetWorkshopPosition()] = WORKSHOP_SCAFFOLD_SLOT_MOVED;
}

uint32_t Workshop::GetShowNeedsPos(uint32_t need, MapCoords* pos)
{
	Game3dObject->GetSpecialPos(WORKSHOP_EP_NEEDS, *pos);
	return 1;
}

bool32_t Workshop::IsResourceStore(RESOURCE_TYPE type)
{
	return MultiMapFixed::IsResourceStore(type) || type == RESOURCE_TYPE_WOOD || type == RESOURCE_TYPE_ANY;
}

bool32_t Workshop::DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status)
{
	if (!MultiMapFixed::DoCreatureMimicAfterAddingResource(type, status))
	{
		if (type == RESOURCE_TYPE_WOOD)
		{
			status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(&status, DETECTED_PLAYER_ACTION_PUT_WOOD_IN_WORKSHOP,
			                                                      this, MAGIC_TYPE_NONE);
			return true;
		}
		return false;
	}
	return true;
}

BuildingSite* Workshop::CreateBuildingSite()
{
	return NEW(687) WorkshopBuildingSite(this);
}
