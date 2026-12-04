#include "GameTimeConstants.h"
#include "Scaffold.h"
#include <chlasm/HelpTextEnums.h>                  /* For HELP_TEXT_* */
#include "PhysicsConstantsType.h"                  /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PlannedAbode.h"                          /* For PlannedAbode */
#include "ScaffoldInfo.h"                          /* For GScaffoldInfo */
#include "BuildingSite.h"                          /* For BuildingSite */
#include "Game.h"                                  /* For GGame */
#include "Game3DObject.h"                          /* For Game3DObject */
#include "AbodeInfo.h"                             /* For GAbodeInfo */
#include "InterfaceStatus.h"                       /* For GInterfaceStatus */
#include "GameOSFile.h"                            /* For GameOSFile */
#include "Workshop.h"                              /* For Workshop */
#include "PhysicsObject.h"                         /* For PhysicsObject */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For LH3DMesh */

Scaffold::Scaffold(const MapCoords& coords, const GScaffoldInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	SetToZero();
}

Scaffold::~Scaffold() {}

void Scaffold::ToBeDeleted(bool32_t delete_now)
{
	if (building_site != NULL)
	{
		building_site->RemoveScaffold(this);
		building_site = NULL;
	}
	RemoveFromWorkshop();
	HandObject->Release();
	HandObject = NULL;
	if (Planned != NULL)
	{
		Planned->ToBeDeleted(delete_now);
	}
	if (SecondPlanned != NULL)
	{
		SecondPlanned->ToBeDeleted(delete_now);
	}
	if (building_site != NULL && building_site->GetPercentBuilt() == 0.0f)
	{
		building_site->ToBeDeleted(false);
	}
	MobileObject::ToBeDeleted(delete_now);
}

Scaffold* Scaffold::Create(const MapCoords& coords, const GScaffoldInfo* info, Town* town, Object* parent,
                           float y_angle, float scale)
{
	Scaffold* scaffold = NEW(66) Scaffold(coords, info, parent, y_angle, scale);
	if (scaffold != NULL)
	{
		scaffold->town = town;
		scaffold->CallVirtualFunctionsForCreation(coords);
		scaffold->SetPlannedAbode(PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f));
		scaffold->SecondPlanned = PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f);
	}
	return scaffold;
}

void Scaffold::SetToZero()
{
	building_site = NULL;
	Planned = NULL;
	SecondPlanned = NULL;
	HandObject = NULL;
	FadeTime = 0;
	HandPlayer = NULL;
	HandAngle = 0.0f;
	HandScale = 0.0f;
	ScaffoldFlags = 0;
	town = NULL;
	BuildingType = ABODE_NUMBER_INVALID;
	PlacedTurn = 0;
}

void Scaffold::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		HandObject = Game3DObject::Create(LH3DObject::MORPHABLE);
	}
}

PHYSICS_CONSTANTS_TYPE Scaffold::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_MOVABLE_SCAFFOLD;
}

void Scaffold::ForceBuildBuilding(GPlayer* player)
{
	if (BuildBuilding(player, true))
	{
		SetPhantomMeshAndPosition();
		PlacedTurn = GGame::g_game->data.GameTurn;
	}
}

bool32_t Scaffold::IsAvailableToBeBuiltWith()
{
	return building_site == NULL;
}

void Scaffold::SwapPlannedAbodes()
{
	PlannedAbode* first = Planned;
	SetPlannedAbode(SecondPlanned);
	SecondPlanned = first;
}

Scaffold* Scaffold::GetTouchingScaffold()
{
	if (HandPlayer != NULL)
	{
		Object* touching = Pos.FindObject(&Object::IsScaffold, SCAFFOLD_TOUCH_SEARCH_RADIUS, this);
		if (touching != NULL && IsTouching(touching, SCAFFOLD_TOUCH_DISTANCE) && BuildingType == ABODE_NUMBER_INVALID &&
		    ((Scaffold*)touching)->BuildingType == ABODE_NUMBER_INVALID &&
		    (IsAvailableToBeBuiltWith() || (OnlyRecentlyPlaced() && building_site->GetPercentBuilt() == 0.0f)))
		{
			return (Scaffold*)touching;
		}
	}
	return NULL;
}

bool32_t Scaffold::TryToCreatePlannedAbode(Town* town)
{
	if (town != NULL && !town->IsScaffoldAwayFromWorkshops(this))
	{
		return false;
	}
	Scaffold* touching = GetTouchingScaffold();
	uint32_t  numScaffolds = GetScaffoldValue();
	Object*   ignore = NULL;
	if (touching != NULL)
	{
		numScaffolds += touching->GetScaffoldValue();
		if (!touching->IsAvailableToBeBuiltWith())
		{
			ignore = touching->building_site->GetBuilding();
		}
	}
	if (town != NULL)
	{
		TRIBE_TYPE tribe = GetTown() != NULL ? GetTown()->tribe_type : town->tribe_type;
		return town->TryToCreateNewBuildingAt(&SecondPlanned, Pos, numScaffolds, tribe, ignore, BuildingType,
		                                      DestroyWhenFinished);
	}
	if (GetTown() == NULL)
	{
		return false;
	}
	GAbodeInfo* abodeInfo = GAbodeInfo::Find(GetTown()->tribe_type, ABODE_NUMBER_TOWN_CENTRE);
	if (abodeInfo->ScaffoldsRequired <= 0 || abodeInfo->ScaffoldsRequired > numScaffolds)
	{
		return false;
	}
	Game3DObject* mesh = abodeInfo->GetTemporaryMesh();
	float         angle = 0.0f;
	for (uint32_t i = 0; i < SCAFFOLD_ANGLE_TRIES; i++)
	{
		if (Pos.IsSuitableForAbodeBuildFixed(mesh, angle, 1.0f, ignore))
		{
			SecondPlanned->info = abodeInfo;
			SecondPlanned->Pos.Set(Pos);
			SecondPlanned->YAngle = angle;
			SecondPlanned->scale = 1.0f;
			TownCentrePlanned = true;
			return true;
		}
		angle += SCAFFOLD_ANGLE_STEP;
	}
	return false;
}

bool32_t Scaffold::CheckPosForTownBuild(Town* town)
{
	bool32_t result = TryToCreatePlannedAbode(town);
	UpdatePhantomBuildingPointers();
	return result;
}

Town* Scaffold::GetCombinedTown(Scaffold* other)
{
	Town* thisTown = GetTown();
	Town* otherTown = other->GetTown();
	if (thisTown == NULL)
	{
		return otherTown;
	}
	if (otherTown == NULL)
	{
		return thisTown;
	}
	if (GetScaffoldValue() == other->GetScaffoldValue())
	{
		if (HandPlayer == thisTown->GetPlayer())
		{
			return thisTown;
		}
		return otherTown;
	}
	if (GetScaffoldValue() > other->GetScaffoldValue())
	{
		return thisTown;
	}
	return otherTown;
}

void Scaffold::SetCombinedTown(Scaffold* other)
{
	Town* combined = GetCombinedTown(other);
	town = combined;
	other->town = combined;
}

PlannedAbode* Scaffold::GetPlannedAbodeForBuilding(Town* town)
{
	if (IsPlannedValid(PLANNED_TYPE_1))
	{
		SwapPlannedAbodes();
	}
	return Planned;
}

void Scaffold::RemoveOldBuildingSite()
{
	if (building_site != NULL)
	{
		building_site->RemoveScaffold(this);
		building_site->GetBuilding()->ToBeDeleted(false);
		building_site = NULL;
		if (Planned == NULL || Planned->IsAvailable() != true)
		{
			SetPlannedAbode(PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f));
		}
		if (SecondPlanned == NULL || SecondPlanned->IsAvailable() != true)
		{
			SecondPlanned = PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f);
		}
	}
}

bool32_t Scaffold::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return IsAvailableToBeBuiltWith() || (OnlyRecentlyPlaced() && building_site->GetPercentBuilt() == 0.0f);
}

bool32_t Scaffold::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	bool32_t result = Object::InterfaceSetInMagicHand(status);
	if (result)
	{
		HandPlayer = status->GetPlayer();
		PlacedTurn = 0;
		MultiMapFixed* building = NULL;
		if (building_site != NULL)
		{
			building = building_site->GetRootBuilding();
		}
		bool32_t restore = false;
		if (building != NULL)
		{
			restore = !building->GetShouldNotBeAddedToPlanned();
			building->SetShouldNotBeAddedToPlanned(true);
		}
		RemoveOldBuildingSite();
		if (restore)
		{
			building->SetShouldNotBeAddedToPlanned(false);
		}
		if (object.Get() != NULL)
		{
			object->ScaffoldMoved(this);
		}
	}
	return result;
}

uint32_t Scaffold::GetOverwriteDropToolTip()
{
	if (IsPlannedValid(PLANNED_TYPE_0) == true)
	{
		return Planned->GetInfo()->ToolTipsForBuild;
	}
	return HELP_TEXT_TOOLTIP_126;
}

void Scaffold::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		Game3dObject->matrix.Translation(point);
		Game3dObject->scale = 1.0f;
		Game3dObject->y_angle = 0.0f;
	}
}

uint32_t Scaffold::GetScaffoldValue()
{
	return (GetScale() - SCAFFOLD_BASE_SCALE) / SCAFFOLD_VALUE_SCALE_STEP + 0.5f;
}

int Scaffold::GetDefaultResource()
{
	return GetInfo()->WoodValue * GetScaffoldValue();
}

void Scaffold::SetScaffoldValue(uint32_t value)
{
	SetScale(value * SCAFFOLD_VALUE_SCALE_STEP + SCAFFOLD_BASE_SCALE);
}

uint32_t Scaffold::InterfaceValidToTap(GInterfaceStatus* status)
{
	return GetScaffoldValue() > 1 && (Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) == 0 &&
	       (IsAvailableToBeBuiltWith() || OnlyRecentlyPlaced()) && BuildingType == ABODE_NUMBER_INVALID;
}

bool32_t Scaffold::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr((GameThing*)building_site);
		file.WritePtr((GameThing*)Planned);
		file.WritePtr((GameThing*)SecondPlanned);
		file.WriteIt(FadeTime);
		file.WritePtr((GameThing*)HandPlayer);
		file.WriteIt(HandAngle);
		file.WriteIt(HandScale);
		file.WriteIt(ScaffoldFlags);
		file.WritePtr((GameThing*)town);
		file.WriteIt(BuildingType);
		return true;
	}
	return false;
}

bool32_t Scaffold::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&building_site);
		file.ReadPtr((GameThing**)&Planned);
		file.ReadPtr((GameThing**)&SecondPlanned);
		file.ReadIt(FadeTime);
		file.ReadPtr((GameThing**)&HandPlayer);
		file.ReadIt(HandAngle);
		file.ReadIt(HandScale);
		file.ReadIt(ScaffoldFlags);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(BuildingType);
		PlacedTurn = 1;
		return true;
	}
	return false;
}
void Scaffold::ResolveLoad()
{
	Object::ResolveLoad();
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		if (building_site != NULL)
		{
			SetPhantomMeshAndPosition();
		}
		else if (IsPlannedValid(PLANNED_TYPE_0))
		{
			HandObject->SetMesh(LH3DMesh::GetPackedMesh(Planned->GetInfo()->GetMesh()), NULL, NULL);
		}
	}
}

PhysicsInitialisation Scaffold::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                  Object* thrower, bool create_physics, GInterfaceStatus* status)
{
	PhysicsInitialisation init = Object::InitialisePhysics(velocity, angular_velocity, thrower, create_physics, status);
	if (init.Physics != NULL && object.Get() != NULL)
	{
		object->ScaffoldMoved(this);
	}
	return init;
}

PhysicsObject* Scaffold::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
                                                   GInterfaceStatus* status, Object* thrower, bool32_t dont_replant)
{
	if (DestroyWhenFinished)
	{
		DestroyThingsInWay();
	}
	PhysicsObject* physics =
		Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics != NULL)
	{
		ThrownFromHand = (physics->Flags & PHYSICS_OBJECT_FLAG_LANDED) != 0 && !dont_replant;
	}
	return physics;
}

bool32_t Scaffold::CanBecomeAPhysicsObject()
{
	if (object.Get() != NULL && ((Workshop*)object.Get())->ScaffoldSlots[GetWorkshopPosition()] == WORKSHOP_SCAFFOLD_SLOT_2)
	{
		return false;
	}
	if (building_site != NULL)
	{
		return false;
	}
	return MobileObject::CanBecomeAPhysicsObject();
}

void Scaffold::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage) {}

bool32_t Scaffold::IsPlannedValid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_0)
	{
		return Planned != NULL && Planned->IsAvailable() && Planned->GetInfo() != NULL;
	}
	return SecondPlanned != NULL && SecondPlanned->IsAvailable() && SecondPlanned->GetInfo() != NULL;
}

void Scaffold::SetPlannedInvalid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_0)
	{
		Planned->info = NULL;
	}
	if (SecondPlanned != NULL)
	{
		SecondPlanned->info = NULL;
	}
}

uint32_t Scaffold::GetOverwritePickUpToolTip()
{
	return HELP_TEXT_TOOLTIP_SCAFFOLD_VALUE;
}

float Scaffold::GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor)
{
	return -1.0f;
}

void Scaffold::SetPlannedAbode(PlannedAbode* planned)
{
	Planned = planned;
	if (IsPlannedValid(PLANNED_TYPE_0))
	{
		HandObject->SetMesh(LH3DMesh::GetPackedMesh(Planned->GetInfo()->GetMesh()), NULL, NULL);
	}
}

bool32_t Scaffold::OnlyRecentlyPlaced()
{
	uint32_t elapsed;
	if (PlacedTurn > 0)
	{
		elapsed = GGame::g_game->data.GameTurn - PlacedTurn;
	}
	else
	{
		elapsed = 0;
	}
	return elapsed < ((GScaffoldInfo*)info)->RecentlyPlacedTime || BuildingType != ABODE_NUMBER_INVALID;
}

SCRIPT_OBJECT_TYPE Scaffold::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SCAFFOLD;
}

uint32_t Scaffold::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	return Object::ThrowObjectFromHand(status, dont_replant);
}

bool32_t Scaffold::IsResourceStore(RESOURCE_TYPE type)
{
	return type == RESOURCE_TYPE_WOOD && !IsAvailableToBeBuiltWith();
}

bool32_t Scaffold::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	if (building_site != NULL)
	{
		DoDeleteObjectAndTakeResource(object, status);
		return true;
	}
	return false;
}

uint32_t Scaffold::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                               const MapCoords* coords, int from_other_player)
{
	if (building_site != NULL)
	{
		return building_site->AddResource(type, amount, status, poisoned, coords, from_other_player);
	}
	return 0;
}
