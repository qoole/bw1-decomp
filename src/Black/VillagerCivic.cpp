#include "TimerConstants.h"
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "VillagerStates.h"
#include "Villager.h"

#include "BigForest.h"
#include "BuildingSite.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "MultiMapFixed.h"
#include "Rand.h"
#include "Reaction.h"
#include "ReactionInfo.h"
#include "StoragePit.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "Workshop.h"

static float BuildingSiteFootpathDistance = 40.0f;

// BW1W120 00758180 BW1M119 01098ee0
bool32_t Villager::CheckNeededForCivic()
{
	if (GetTown() != NULL && CheckNeededForTownDesire() == 1)
		return true;
	return false;
}

// BW1W120 007581a0 BW1M119 01080060
uint32_t Villager::CheckNeededForTownDesire()
{
	// TODO: the success path deliberately falls off the end (C4715): the target returns
	// whatever eax CheckVillagerNeededForTownDesire left behind (declared void but really
	// returns a value — see TownDesire.h).
	if (GetTown() != NULL)
	{
		float trigger = GetOwnDesiresTrigger();
		GetTown()->desire.CheckVillagerNeededForTownDesire(this, trigger);
		Flags &= ~VILLAGER_FLAG_AFTER_TAP_ON_ABODE;
	}
	else
		return 0;
}

float Villager::GetOwnDesiresTrigger()
{
	if (Flags & VILLAGER_FLAG_AFTER_TAP_ON_ABODE)
		return 0.0f;
	float foodDesire = IsHungry() ? GetDesireForFood() : 0.0f;
	float lifeDesire = max(GetDesireForLife() - GetInfo()->OwnDesireThreshold, 0.0f);
	float trigger = max(foodDesire, lifeDesire) + min(foodDesire, lifeDesire) * 0.5f;
	if (IsChild() && trigger <= 0.11f)
		trigger = 0.11f;
	return min(trigger, 1.0f);
}

// BW1W120 007582f0 BW1M119 0157eeb0
bool32_t Villager::CheckNeededForHarvest()
{
	// TODO: 99.7% -- target does `test eax,eax` on IsHarvestTime()'s result, ours
	// does `test al,al`. IsHarvestTime is _N (1-byte bool); target treats the return
	// as full-eax. Declaring it bool32_t would fix the width but change the call reloc
	// (_N->I). Caller-side mirror of CHEATSHEET bool-return-mask-needs-callee-defined.
	if (GetTown()->IsHarvestTime())
	{
		Field* field = GetTown()->FindClosesFieldToWithFood(Pos);
		if (field != NULL && SetFarmerGotoField(field, 0))
			return true;
	}
	return false;
}

// BW1W120 00758340 BW1M119 0109a540
bool32_t Villager::CheckNeededForBuilding()
{
	if (GetTown()->IsBuildingHappening())
	{
		int           isDisciple = (DiscipleType == VILLAGER_DISCIPLE_BUILDER);
		BuildingSite* site = GetTown()->GetBestBuildingSite(Pos, isDisciple);
		if (site != NULL && SetupBuildingObject(site) == 1)
			return true;
	}
	return false;
}

// BW1W120 00758390 BW1M119 0157ec70
bool32_t Villager::RunAwayFromObjectReaction()
{
	GameThingWithPos* runFrom = ReactionObject.Get();
	if (runFrom != NULL && runFrom->IsAvailable())
	{
		float dist = GUtils::GetDistanceInMetres(&Pos, &runFrom->Pos);
		if (dist < GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject)
		{
			uint16_t angle;
			if (Pos.x == runFrom->Pos.x && Pos.z == runFrom->Pos.z)
				angle = GameAngle;
			else
				angle = GUtils::GetAngleFromXZ(runFrom->Pos, Pos);
			MapCoords runPos = runFrom->Pos;
			runPos.x +=
				GUtils::GetXByAngleMetersDistance(angle, GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject);
			runPos.z +=
				GUtils::GetZByAngleMetersDistance(angle, GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject);
			if (runPos.InBounds())
			{
				SetupMoveToWithHug(runPos, VILLAGER_STATE_RUN_AWAY_FROM_OBJECT_REACTION);
				return true;
			}
		}
	}
	StopReactingAndSetState();
	return true;
}

// BW1W120 007584b0 BW1M119 0157eb40
bool32_t Villager::SetupBuildingObject(BuildingSite* building_site)
{
	if (GetTown() != NULL)
	{
		MultiMapFixed* building = building_site->GetBuilding();
		if (building != NULL)
		{
			if (building->IsBuilt() == 1 && building->IsRepaired())
				return false;
			if (CheckForClearArea(building->Pos, building_site->GetClearAreaRadius()) == 1)
				return true;
			if (SetupGetBuildingSupplies(building_site) == 1)
				return true;
		}
	}
	return false;
}

// BW1W120 00758530 BW1M119 0157e990
bool32_t Villager::SetupBuildingObject(MultiMapFixed* building)
{
	if (GetTown() == NULL)
		return false;
	BuildingSite* site = GetTown()->GetBuildingSiteInList(building);
	while (site == NULL)
	{
		if (GetTown()->AddBuildingSite(building) == NULL)
			return false;
		site = GetTown()->GetBuildingSiteInList(building);
	}
	return SetupBuildingObject(site) == 1;
}

// BW1W120 007585a0 BW1M119 0157e820
bool32_t Villager::SetupWaitForWood(BuildingSite* building_site)
{
	LHPoint dir = Pos.Get3DPoint() - building_site->GetBuilding()->Pos.Get3DPoint();
	dir *= (GAME_FLOAT_RAND(202, 2.0f) + 2.0f) / (float)sqrt(dir.DotProductInline(dir));
	LHPoint   dest = Pos.Get3DPoint() + dir;
	MapCoords waitPos(dest);
	return SetupMoveToWithHug(waitPos, VILLAGER_STATE_WAIT_FOR_WOOD);
}

// BW1W120 007586b0 BW1M119 0157e780
bool32_t Villager::WaitForWood()
{
	if (IsReadyForNewAnimation(1) && ResourceHeld[RESOURCE_TYPE_WOOD] != 0)
		SetTopState(VILLAGER_STATE_REENTER_BUILDING_STATE);
	return true;
}

// BW1W120 007586e0 BW1M119 0157e5b0
bool32_t Villager::SetupGetBuildingSupplies(BuildingSite* building_site)
{
	BigForest* bigForest;
	Forest*    forest;

	if (GetTown() == NULL)
		return false;
	if (!GetTown()->IsBuildingSiteValid(building_site))
		return false;
	if (!building_site->ShouldIGetWood(this))
		return GotoBuildingSite(building_site);
	if (GGame::g_game->GameFlags & GAME_FLAG_WAIT_FOR_BUILDING_WOOD)
		SetupWaitForWood(building_site);
	switch (DecideHowToGetWood(1, &bigForest, &forest))
	{
	case 1:
		return GotoStoragePitForBuildingMaterials(building_site);
	case 2:
		this->building_site = building_site;
		SetupMoveToOnFootpath(*bigForest, bigForest->GetArrivePos(this), VILLAGER_STATE_ARRIVES_AT_BIG_FOREST);
		return true;
	case 3:
		this->building_site = building_site;
		return VillagerGotoForest(forest, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
	}
	return false;
}

// BW1W120 007587d0 BW1M119 0157e340
bool32_t Villager::GotoStoragePitForBuildingMaterials(BuildingSite* building_site)
{
	if (GetTown() == NULL)
		return false;
	if (!GetTown()->IsBuildingSiteValid(building_site))
		return false;
	MapCoords pos;
	if (GetWoodCapacity() <= 0)
		return GotoBuildingSite(building_site);
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL && storagePit->IsFunctional())
		pos = storagePit->GetResourceNearestEdge(RESOURCE_TYPE_WOOD, this, 0);
	else
		pos = GetResourceDropoffPos(RESOURCE_TYPE_WOOD);
	if (!building_site->BuildingWorkerList.IsThisInList(this))
	{
		if (!building_site->IsBuilderNeeded() && DiscipleType != VILLAGER_DISCIPLE_BUILDER)
			return false;
		if (VillagerStateTableEntry::StateTable[action.GetState(LIVING_ACTION_INDEX_TOP)].ExitState !=
		    &Villager::ExitBuilding)
			this->building_site = building_site;
	}
	if (storagePit != NULL)
		SetupMoveToOnFootpath(*storagePit, pos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_BUILDING_MATERIALS);
	else
		SetupMoveToWithHug(pos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_BUILDING_MATERIALS);
	return true;
}

// BW1W120 00758960 BW1M119 0157e270
bool32_t Villager::GotoWorkshopForBuildingMaterials(BuildingSite* building_site)
{
	if (GetTown() != NULL)
		GetTown()->IsBuildingSiteValid(building_site);
	return false;
}

// BW1W120 00758990 BW1M119 0157e160
bool32_t Villager::ArrivesAtStoragePitForBuildingMaterials()
{
	BuildingSite* site = building_site;
	if (site != NULL && GetTown()->IsBuildingSiteValid(site))
	{
		int woodCapacity = GetWoodCapacity();
		if (woodCapacity == 0)
		{
			if (GotoBuildingSite(site) == 1)
				return 1;
		}
		else
			return ArrivesAtStoragePitForResource(RESOURCE_TYPE_WOOD, woodCapacity,
			                                      VILLAGER_STATE_REENTER_BUILDING_STATE,
			                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return 1;
}

// BW1W120 00758a00 BW1M119 0157df60
bool32_t Villager::GotoBuildingSite(BuildingSite* building_site)
{
	if (GetTown() != NULL && GetTown()->IsBuildingSiteValid(building_site))
	{
		if (building_site->BuildingWorkerList.IsThisInList(this) || building_site->IsBuilderNeeded() ||
		    DiscipleType == VILLAGER_DISCIPLE_BUILDER)
		{
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			this->building_site = building_site;
			MapCoords buildPos = building_site->GetRandomBuildPos(this, &BuildPosIndex);
			if (GUtils::GetDistanceInMetres(Pos, buildPos) > BuildingSiteFootpathDistance)
				SetupMoveToOnFootpath(*building_site->GetBuilding(), buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
			else
				SetupMoveToWithHug(buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
			return true;
		}
	}
	return false;
}

// BW1W120 00758af0 BW1M119 0157dca0
bool32_t Villager::ArrivesAtBuildingSite()
{
	if (GetTown()->IsBuildingSiteValid(GetBuildingSite()))
	{
		int index = (int)TargetThing;
		if (index >= 0 && index < POS_BUILDER_POSITION_COUNT)
		{
			LHPoint*  buildPoint = &building_site->BuilderPositions.Positions[index];
			MapCoords buildPos;
			buildPos.SetX(buildPoint->x);
			buildPos.SetZ(buildPoint->z);
			buildPos.altitude = 0.0f;
			if (Pos.GetDistance(buildPos) > 0.2f)
			{
				SetupMoveToWithHug(buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
				return 1;
			}
			if (LookAtObject(building_site->GetBuilding(), LIVING_LOOK_AT_SPEED_NORMAL) == true)
			{
				int16_t wood = ResourceHeld[RESOURCE_TYPE_WOOD];
				if (wood != 0)
				{
					building_site->AddResource(RESOURCE_TYPE_WOOD, wood, NULL, false, &Pos, 0);
					DropWood(0);
					SetStateCarriedObject();
				}
				uint16_t turns = action.TurnsSinceStateChange;
				PlayAnimThenSetState(VILLAGER_STATE_BUILDING, 1);
				action.TurnsSinceStateChange = turns;
			}
			return 1;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return 1;
}

// BW1W120 00758c40 BW1M119 0157d950
bool32_t Villager::Building()
{
	BuildingSite* site = building_site;
	if (GetTown() == NULL)
		return false;
	if (IsReadyForNewAnimation(1))
	{
		action.TurnsSinceStateChange = 0;
		if (GetTown()->IsBuildingSiteValid(site))
		{
			float scale = 1.0f - Pos.GetAlignment() * 0.2f;
			if (scale < 1.0f)
				scale = 1.0f;
			else if (scale > 1.2f)
				scale = 1.2f;
			uint32_t       wood = min(site->GetResource(RESOURCE_TYPE_WOOD), (uint32_t)(GetWoodUsedPerBuild() * scale));
			MultiMapFixed* building = site->GetBuilding();
			if (wood != 0)
			{
				float amount = (float)wood / site->GetWoodValue();
				site->RemoveResource(RESOURCE_TYPE_WOOD, wood, NULL, NULL);
				site->BuildBy(amount);
				GetTown()->UseWood(wood);
			}
			if (site->IsAvailable() && !(building->IsBuilt() && building->IsRepaired()))
			{
				if (site->GetResource(RESOURCE_TYPE_WOOD) != 0)
				{
					MapCoords buildPos = site->GetNextPosFromIndex(&BuildPosIndex);
					SetupMoveToWithHug(buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
					return true;
				}
				return SetupGetBuildingSupplies(site);
			}
		}
		building_site = NULL;
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	return true;
}

// BW1W120 00758e20 BW1M119 0157d8f0
float Villager::GetWoodUsedPerBuild()
{
	return ((const GVillagerInfo*)info)->WoodUsedPerBuildCycle;
}

// BW1W120 00758e30 BW1M119 0109a440
bool32_t Villager::CheckSatisfyAbodesDesire()
{
	if (CheckNeededForBuilding() == true)
		return true;
	if (GetTown()->BuildingRequested == false)
	{
		GetTown()->BuildingRequested = TRUE;
		if (GetTown()->RequestANewAbode(ABODE_TYPE_LIVING_QUARTERS) == true && CheckNeededForBuilding() == true)
			return true;
	}
	return false;
}

// BW1W120 00758e90 BW1M119 0157d760
bool32_t Villager::CheckSatisfyCivicBuildings()
{
	if (CheckNeededForBuilding() == true)
		return true;
	if (GetTown()->BuildingRequested == false)
	{
		GetTown()->BuildingRequested = TRUE;
		if (GetTown()->RequestBestPlanned() == true && CheckNeededForBuilding() == true)
			return true;
	}
	return false;
}

// BW1W120 00758ef0 BW1M119 0157d720
bool32_t Villager::ArrivesAtRockForWood()
{
	return true;
}

// BW1W120 00758f00 BW1M119 0157d5c0
bool32_t Villager::GotWoodFromRock()
{
	BuildingSite* site = building_site;
	if (GetTown()->IsBuildingSiteValid(site))
	{
		site->GetBuilding()->GetNearestEdgeOfObject(this);
		if (GotoBuildingSite(site))
			return true;
	}
	return GotoStoragePitForDropOff();
}

// BW1W120 00758f60 BW1M119 0157d370
bool32_t Villager::ReenterBuildingState()
{
	BuildingSite* site = building_site;
	if (GetTown() != NULL && GetTown()->IsBuildingSiteValid(site))
	{
		if (!site->ShouldIGetWood(this))
		{
			MapCoords buildPos = site->GetRandomBuildPos(this, &BuildPosIndex);
			if (IsTouching(site->GetBuilding(), 0.001f))
			{
				SetTopState(VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
				return true;
			}
			if (GUtils::GetDistanceInMetres(Pos, buildPos) > BuildingSiteFootpathDistance)
				SetupMoveToOnFootpath(*site->GetBuilding(), buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
			else
				SetupMoveToWithHug(buildPos, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
			return true;
		}
		if (SetupGetBuildingSupplies(site) == 1)
			return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

static ClearAreaPoint g_ClearAreaPoint;

// BW1W120 007590a0 BW1M119 0157cfc0
bool32_t Villager::CheckForClearArea(const MapCoords& pos, float radius)
{
	g_ClearAreaPoint.BestDist = 99999.0f;
	g_ClearAreaPoint.BestObject = NULL;
	g_ClearAreaPoint.SearchVillager = this;
	LHPoint centre;
	centre.y = LH3DIsland::GetAltitude(pos) + pos.Altitude();
	centre.x = pos.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	centre.z = pos.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	GUtils::Circle::Process(centre, radius, ClearAreaPoint::ProcessPoint, MetresPerMapCell, true);
	if (g_ClearAreaPoint.BestObject != NULL)
	{
		if (g_ClearAreaPoint.BestDist < 2.0f)
		{
			float angle = GUtils::Get3DAngleFromXZ(pos, g_ClearAreaPoint.BestObject->Pos);
			SetGameAngle(GUtils::ConvertAngle3DToGame(angle));
			SetTopState(VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT);
			PlayAnimThenSetState(VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT, 1);
			g_ClearAreaPoint.BestObject->PushObject(this);
			return true;
		}
		SetupMoveToWithHug(g_ClearAreaPoint.BestPos, VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT);
		((JustWholeMapXZ*)ClearAreaPos)->Init(pos);
		ClearAreaRadius = radius;
		return true;
	}
	return false;
}

// BW1W120 007591e0 BW1M119 0157d1a0
bool32_t ClearAreaPoint::ProcessPoint(const LHPoint& point)
{
	MapCoords mc;
	mc.SetX(point.x);
	mc.SetZ(point.z);
	mc.altitude = 0.0f;
	for (Object* obj = mc.FindType(OBJECT_TYPE_ANY, NULL); obj != NULL; obj = mc.FindType(OBJECT_TYPE_ANY, obj))
	{
		if (obj->IsPushable() && obj->CalculateForceAppliedBy(g_ClearAreaPoint.SearchVillager) > 0.05f)
		{
			MapCoords edge = obj->GetNearestEdgeToPos(mc);
			float     dist = GUtils::GetDistanceInMetres(g_ClearAreaPoint.SearchVillager->Pos, edge);
			if (dist < g_ClearAreaPoint.BestDist)
			{
				g_ClearAreaPoint.BestDist = dist;
				g_ClearAreaPoint.BestObject = obj;
				g_ClearAreaPoint.BestPos = edge;
			}
		}
	}
	return 1;
}

// BW1W120 007592e0 BW1M119 0157cf30
bool32_t Villager::ArriveAtPushObject()
{
	MapCoords pushPos((JustWholeMapXZ*)ClearAreaPos);
	float     radius = ClearAreaRadius;
	if (CheckForClearArea(pushPos, radius) == 1)
		return true;
	return ReenterBuildingState();
}

// BW1W120 00759330 BW1M119 0157cdc0
bool32_t Villager::CheckSatisfyToBuild()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		int           isDisciple = (DiscipleType == VILLAGER_DISCIPLE_BUILDER);
		BuildingSite* site = (BuildingSite*)town->GetBestBuildingSite(Pos, isDisciple);
		if (site != NULL && SetupBuildingObject(site) == 1)
			return true;
	}
	return false;
}

// BW1W120 00759370 BW1M119 0157cc70
bool32_t Villager::CheckSatisfyToRepair()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		BuildingSite* site = (BuildingSite*)town->GetBestRepairBuildingSite();
		if (site != NULL && SetupBuildingObject(site) == 1)
			return true;
	}
	return false;
}

// BW1W120 007593a0 BW1M119 0157cb10
bool32_t Villager::CheckSatisfySupplyWorkshop()
{
	// TODO: 87.7% -- semantics/vtable slots (GetResource@0x98, GetArrivePos@0x104)/states
	// all correct. Remaining diffs are MSVC6 prologue scheduling: target defers `push edi`
	// (callee-save) until after `mov eax,[esi]`, ours emits it eagerly, which shifts the
	// shared GetArrivePos retbuf frame offset (esp+0xc vs esp+8) and the coords `lea`
	// arg-eval order. Scheduler tie-break family (CHEATSHEET save-across-call-spill).
	Town* town = GetTown();
	if (town != NULL)
	{
		Workshop* workshop = town->GetBestWorkshop(Pos, 1, 1);
		if (workshop != NULL)
		{
			if (ResourceHeld[RESOURCE_TYPE_WOOD] != 0)
			{
				SetupMoveToOnFootpath(*workshop, workshop->GetArrivePos(),
				                      VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF);
				return true;
			}
			StoragePit* storagePit = GetStoragePit();
			if (storagePit != NULL && (int)storagePit->GetResource(RESOURCE_TYPE_WOOD) > 0)
			{
				SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
				                      VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_WORKSHOP_MATERIALS);
				return true;
			}
		}
	}
	return false;
}

// BW1W120 00759450 BW1M119 0157c990
bool32_t Villager::ArrivesAtStoragePitForWorkshopMaterials()
{
	// TODO: 92.6% -- all semantics correct (IsFunctional@0xd4, AreWeThere(float),
	// GetBestWorkshop, GetWoodCapacity truncated to short, ArrivesAtStoragePitForResource,
	// GetArrivePos@0x104, SetTopState). Remaining are the scheduler ties: eager vs lazy
	// `push edi`, coords `lea` arg-eval order, GetArrivePos retbuf frame offset
	// (esp+0xc vs esp+0x10). Same family as CheckSatisfySupplyWorkshop.
	Town* town = GetTown();
	if (town == NULL)
		return false;
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL && storagePit->IsFunctional())
	{
		if (AreWeThere(0.0f))
		{
			Workshop* workshop = town->GetBestWorkshop(Pos, 1, 1);
			if (workshop != NULL)
			{
				int woodCapacity = (short)GetWoodCapacity();
				if (woodCapacity != 0)
				{
					ArrivesAtStoragePitForResource(RESOURCE_TYPE_WOOD, woodCapacity,
					                               VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF,
					                               VILLAGER_STATE_DECIDE_WHAT_TO_DO);
					return true;
				}
			}
		}
		else
		{
			SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
			                      VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_WORKSHOP_MATERIALS);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00759520 BW1M119 0157c800
bool32_t Villager::ArrivesAtWorkshopForDropOff()
{
	// TODO: 73.4% here, but 89.1% with the correct signature (semantics all verified:
	// GetArrivePos@0x104, AreWeThere@0x85c, AddResource@0x9c, SetTopState@0x8e8, DropWood,
	// states). DISPATCHER: MobileWallHug::AreWeThere is really `bool AreWeThere(const
	// MapCoords&, float)` (symbol ABUMapCoords, Rule 1), which lets the inline temp
	// `AreWeThere(workshop->GetArrivePos(), 0.0f)` share ONE retbuf with the else-branch
	// GetArrivePos (sub esp,0xc). But VillagerStates.cpp calls `AreWeThere(storePos,..)`
	// with a pointer, so the header can't be flipped without also fixing that unit -- a
	// coordinated cross-TU change. With the pointer header, the named-local `&arrivePos`
	// forces a 2nd buffer (sub esp,0x18), costing the frame-offset match. Residual after
	// the ref fix = save-across-call-spill scheduler ties (push edi, lea arg-eval).
	Town* town = GetTown();
	if (town == NULL)
		return false;
	Workshop* workshop = town->GetBestWorkshop(Pos, 1, 1);
	if (workshop != NULL)
	{
		if (AreWeThere(workshop->GetArrivePos(), 0.0f))
		{
			int amount = ResourceHeld[RESOURCE_TYPE_WOOD];
			DropWood(amount);
			workshop->AddResource(RESOURCE_TYPE_WOOD, amount, NULL, false, NULL, 0);
		}
		else
		{
			SetupMoveToOnFootpath(*workshop, workshop->GetArrivePos(), VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 007595e0 BW1M119 0157c7a0
uint32_t Villager::CheckForScaffoldForBuildingSite(BuildingSite* param_1)
{
	return 0x2b;
}

// BW1W120 007595f0 BW1M119 0157c760
bool Villager::IsScaffoldValid()
{
	// TODO: target emits narrow `xor al,al` (byte) but this uint-mangled (?..@@QAEIXZ)
	// function constant-folds `return false;` to `xor eax,eax` no matter the phrasing
	// (tried `0 != 0`, bool local). Mirror of CHEATSHEET bool-return-full-eax-epilogue.
	return false;
}

// BW1W120 00759600 BW1M119 0157c710
bool32_t Villager::ExitBringScaffoldToBuildingSite(unsigned char param_1)
{
	return true;
}

// BW1W120 00759610 BW1M119 0157c490
MapCoords Villager::GetPosForPushObject(Object* object, MapCoords& pos)
{
	float   objectRadius;
	LHPoint objectPos;
	LHPoint centre;
	centre.y = LH3DIsland::GetAltitude(pos) + pos.Altitude();
	centre.x = pos.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	centre.z = pos.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	object->GetBoundingSphere(objectPos, objectRadius);
	LHPoint dir = objectPos - centre;
	dir.SetLength(GetRadius() + objectRadius);
	objectPos += dir;
	MapCoords pushPos;
	pushPos.SetX(objectPos.x);
	pushPos.SetZ(objectPos.z);
	pushPos.altitude = 0.0f;
	return pushPos;
}

// BW1W120 00759750 BW1M119 0157c3b0
bool32_t Villager::EnterBuilding(unsigned char current, unsigned char destination)
{
	BuildingSite* site = building_site;
	if (!GetTown()->IsBuildingSiteValid(site))
		return false;
	if (!IsStateEntryFunctionSameAs(current, destination))
		site->AddToBuildingWorkers(this);
	return true;
}

// BW1W120 007597b0 BW1M119 0157c2c0
bool32_t Villager::ExitBuilding(unsigned char state)
{
	if (!IsStateExitFunctionSameAs(state))
	{
		if (GetTown() != NULL && GetTown()->IsBuildingSiteValid(GetBuildingSite()))
			building_site->RemoveFromBuildingWorkers(this);
		building_site = NULL;
	}
	return true;
}
