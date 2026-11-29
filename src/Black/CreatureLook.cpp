#include "MaxFloat.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureLook.h"

#include "ColourConstants.h" /* For White */

#include "Abode.h"
#include "Animal.h"
#include "AnimalDove.h"
#include "Citadel.h"
#include "CreatureMentalBelief.h"
#include "Creature.h"
#include "StoragePit.h"
#include "CitadelHeart.h"
#include "Town.h"
#include "Player.h"
#include "Map.h"
#include "CreatureActionInfo.h"
#include "Creature3D.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "GameInfo.h"
#include "Utils.h"
#include "MapCoordsMeters.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include "Rand.h"
#include "Fixed.h"
#include "Game3DObject.h"
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "Game.h"
#include "Object.h"
#include "MobileStatic.h"
#include "Tree.h"
#include "Villager.h"
#include "GameThingWithPos.h"
#include <math.h>

static const float MountainLookPriority = 0.5f;
static const float WaterLookPriority = 0.5f;
static const float MaxSecondsLookingAtThing = 20.0f;

#define CREATURE_LOOK_AT_FEET_DISTANCE         4.0f
#define CREATURE_LOOK_SQUARES_DIVISOR          9
#define CREATURE_LOOK_MAX_SQUARES              9
#define CREATURE_LOOK_TOWARDS_POS_MIN_DISTANCE 8.0f
#define CREATURE_LOOK_AT_POSITION_MIN_DISTANCE 10.0f

CreatureVisionState::CreatureVisionState()
{
	Clear();
	SquaresLeftToLook = 0;
}

void CreatureVisionState::Clear()
{
	LookedAtPosOfObjectToUse = false;
	SeenObjectToUse = false;
	LookedAtPosOfObjectToActOn = false;
	SeenObjectToActOn = false;
	field_0x38 = 0;
}

void Creature::UpdateLongRangeVision()
{
	Town*         town;
	unsigned long distance;
	if (Pos.GetNearestTown(&town, &distance, LastNearestTown, TRIBE_TYPE_NONE) && town != NULL &&
	    town != LastNearestTown)
	{
		LastNearestTown = town;
		mind->AddBeliefAboutObject(this, town);
		StoragePit* storagePit = town->GetStoragePit();
		if (storagePit != NULL)
		{
			mind->AddBeliefAboutObject(this, storagePit);
		}
	}
	Citadel* citadel = Pos.GetNearestCitadel(MaxFloat);
	if (citadel != NULL && citadel != LastNearestCitadel)
	{
		LastNearestCitadel = citadel;
		mind->AddBeliefAboutObject(this, citadel);
		CitadelHeart* heart = citadel->heart.Get();
		if (heart != NULL)
		{
			mind->AddBeliefAboutObject(this, heart);
		}
	}
}

void Creature::Look()
{
	unsigned short cellX = Pos.CellX;
	unsigned short cellZ = Pos.CellZ;
	LookAtSquaresInSpiral(cellX, cellZ, physical->GetVisionRange());
	Pos.CellX = cellX;
	Pos.CellZ = cellZ;
	if (physical->ObjectCarried != NULL)
	{
		if (physical->ObjectCarried->IsAvailable())
		{
			mind->AddBeliefAboutObject(this, physical->ObjectCarried);
		}
		else
		{
			physical->ObjectCarried = NULL;
			physical->Creature3d->HeldObject = NULL;
			mind->agenda.Clear();
		}
	}
	mind->VisionState.ThingToLookAt.Process(this);
}

void Creature::LookAtSquaresInSpiral(unsigned short cell_x, unsigned short cell_z, unsigned short vision_range)
{
	if (mind->VisionState.SquaresLeftToLook == 0)
	{
		mind->VisionState.SquaresLeftToLook = vision_range;
		mind->VisionState.SpiralRing = 1;
		mind->VisionState.SpiralIndex = 0;
		if (CreatureActionInfo::g_CreatureActionInfos[mind->agenda.CurrentPlan.creature_action].NeedsToSeeObjects)
		{
			mind->CheckIfIHaveSeenTheMostImportantObjects();
		}
		mind->VisionState.Clear();
	}
	MapCoords pos;
	int       numSquares = min(vision_range / CREATURE_LOOK_SQUARES_DIVISOR, CREATURE_LOOK_MAX_SQUARES);
	for (int i = 0; i < numSquares; i++)
	{
		mind->VisionState.CalculatePosToLookAt(cell_x, cell_z, &pos);
		if (pos.InBounds() && CanSeePos(pos))
		{
			LookAtObjectsOnMapcell(pos.CellX, pos.CellZ);
		}
		mind->VisionState.SquaresLeftToLook--;
		if (mind->VisionState.SquaresLeftToLook == 0)
		{
			break;
		}
		mind->VisionState.SpiralIndex++;
		if (mind->VisionState.SpiralRing == 1 || mind->VisionState.SpiralIndex >= mind->VisionState.SpiralRing * 8 - 8)
		{
			mind->VisionState.SpiralRing++;
			mind->VisionState.SpiralIndex = 0;
		}
	}
}

void CreatureVisionState::CalculatePosToLookAt(unsigned short cell_x, unsigned short cell_z, MapCoords* pos)
{
	if (SpiralRing > 1)
	{
		unsigned long distance = SpiralRing - 1;
		unsigned long offset = SpiralIndex % (SpiralRing * 2 - 2);
		switch (SpiralIndex * 4 / (distance * 8))
		{
		case 0:
			pos->CellX = cell_x + offset - distance;
			pos->CellZ = cell_z - distance;
			break;
		case 1:
			pos->CellX = cell_x + distance;
			pos->CellZ = cell_z + offset - distance;
			break;
		case 2:
			pos->CellX = cell_x + distance - offset;
			pos->CellZ = cell_z + distance;
			break;
		case 3:
			pos->CellX = cell_x - distance;
			pos->CellZ = cell_z + distance - offset;
			break;
		}
	}
	else
	{
		pos->CellX = cell_x;
		pos->CellZ = cell_z;
	}
}

void Creature::LookAtObjectsOnMapcell(long cell_x, long cell_z)
{
	CreatureBelief* objectToActOn = mind->agenda.CurrentPlan.ObjectToActOn;
	if (objectToActOn != NULL && objectToActOn->Pos.CellX == cell_x && objectToActOn->Pos.CellZ == cell_z)
	{
		mind->VisionState.LookedAtPosOfObjectToActOn = true;
	}
	CreatureBelief* objectToUse = mind->agenda.CurrentPlan.ObjectToUse;
	if (objectToUse != NULL && objectToUse->Pos.CellX == cell_x && objectToUse->Pos.CellZ == cell_z)
	{
		mind->VisionState.LookedAtPosOfObjectToUse = true;
	}
	for (MapCellIterator it = GGame::g_game->map.ToMap(cell_x, cell_z)->GetFirstIterator(); it.object != NULL;
	     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
	{
		if (!(it.object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
		{
			CreatureBelief* belief = mind->AddBeliefAboutObject(this, it.object);
			mind->VisionState.ThingToLookAt.ConsiderNewObjectToLookAt(it.object, this);
			mind->VisionState.field_0x38++;
			if (GetPlayer() != NULL && GetPlayer()->GetCitadel() != NULL &&
			    it.object == GetPlayer()->GetCitadel()->heart.Get())
			{
				mind->CitadelHeartBelief = belief;
			}
		}
	}
}

CreatureLookState::CreatureLookState(const CreatureInfo* info)
{
	GameTurn = 0;
	Priority = 0.0f;
	TurnsInLookPhase = 0;
	LookPhase = CREATURE_LOOK_PHASE_AT_POSITION;
	SideLookHeading = 0.0f;
	SideLookHeadingSpeed = info->SideLookHeadingSpeed;
	SideLookDistance = info->SideLookMinDistance;
	SideLookDistanceSpeed = info->SideLookDistanceSpeed;
	LookingBackWhileRunningAway = false;
	TurnsSinceRunAwayLookSwitch = 0;
	ScriptFocus = false;
}

int Creature::LookWhileGoingTowardsObject(MapCoords* destination)
{
	CreatureSubActionAgenda& subActionAgenda = mind->agenda.SubActionAgenda;
	CreatureBelief*          belief = subActionAgenda.SubActions[subActionAgenda.CurrentSubAction].Belief;
	Object*                  object = dynamic_cast<Object*>(belief->Pointer);
	MapCoords*               pos = object != NULL ? &object->Pos : &belief->Pos;
	LHPoint                  point;
	GLandscape::ConvertMapCoordToLandscapePoint(*pos, point);
	if (object != NULL)
	{
		point.y += object->GetHeight();
	}
	return LookTowardsPos(&point, destination);
}

int Creature::LookWhileGoingTowardsPoint(MapCoords* destination)
{
	CreatureSubActionAgenda& subActionAgenda = mind->agenda.SubActionAgenda;
	LHPoint                  point = subActionAgenda.SubActions[subActionAgenda.CurrentSubAction].Point;
	return LookTowardsPos(&point, destination);
}

int Creature::LookTowardsPos(LHPoint* point, MapCoords* destination)
{
	MapCoords pos;
	GLandscape::ConvertLandscapePointToMapCoord(*point, pos);
	float distance = GUtils::GetDistanceInMetres(&Pos, &pos);
	if (distance <= CREATURE_LOOK_TOWARDS_POS_MIN_DISTANCE)
	{
		return false;
	}
	if (distance <= GetInfo()->LookTowardsPosMaxDistance)
	{
		*destination = pos;
		return true;
	}
	if (mind->LookState.Priority == 1.0f)
	{
		LookAtInterestingThingsEnRoute(destination);
		return true;
	}
	switch (mind->LookState.LookPhase)
	{
	case CREATURE_LOOK_PHASE_AT_POSITION:
		*destination = pos;
		break;
	case CREATURE_LOOK_PHASE_EN_ROUTE:
		if (!LookAtInterestingThingsEnRoute(destination))
		{
			*destination = pos;
		}
		break;
	case CREATURE_LOOK_PHASE_SIDE_TO_SIDE:
		LookFromSideToSide(destination);
		break;
	}
	mind->LookState.TurnsInLookPhase++;
	if (mind->LookState.TurnsInLookPhase > (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * 2.0f))
	{
		mind->LookState.TurnsInLookPhase = 0;
		mind->LookState.LookPhase++;
		if (mind->LookState.LookPhase == CREATURE_LOOK_PHASE_LAST)
		{
			mind->LookState.LookPhase = CREATURE_LOOK_PHASE_AT_POSITION;
		}
	}
	return true;
}

int Creature::LookAtInterestingThingsEnRoute(MapCoords* destination)
{
	if (mind->VisionState.ThingToLookAt.IsSet)
	{
		*destination = mind->VisionState.ThingToLookAt.GetPosToLookAt();
		return true;
	}
	if (GGame::g_game->data.GameTurn - mind->LookState.GameTurn <
	    (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * 2.0f))
	{
		*destination = mind->LookState.coords;
		return true;
	}
	mind->LookState.Priority = 0.0f;
	return false;
}

int Creature::LookFromSideToSide(MapCoords* destination)
{
	mind->LookState.SideLookHeading += mind->LookState.SideLookHeadingSpeed;
	if (!(-GetInfo()->SideLookMaxHeading < mind->LookState.SideLookHeading) ||
	    !(mind->LookState.SideLookHeading < GetInfo()->SideLookMaxHeading))
	{
		mind->LookState.SideLookHeadingSpeed = -mind->LookState.SideLookHeadingSpeed;
		mind->LookState.SideLookDistance += mind->LookState.SideLookDistanceSpeed;
		if (!(mind->LookState.SideLookDistance < GetInfo()->SideLookMaxDistance))
		{
			mind->LookState.SideLookDistance = GetInfo()->SideLookMinDistance;
		}
	}
	uint32_t angle =
		GUtils::ConvertScawenAngleToGameAngle(physical->Creature3d->Heading + mind->LookState.SideLookHeading);
	*destination = Pos;
	destination->SetWholeX(
		(long)((destination->MetersX() + GUtils::GetXByAngle(angle, mind->LookState.SideLookDistance)) *
	           MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
	destination->SetWholeZ(
		(long)((destination->MetersZ() + GUtils::GetZByAngle(angle, mind->LookState.SideLookDistance)) *
	           MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
	return true;
}

int Creature::LookDown(MapCoords* destination)
{
	*destination = Pos;
	destination->altitude = 0.0f;
	return true;
}

int Creature::LookStoned(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_WIDE;
	return LookAround(destination);
}

int Creature::LookJustWokenUp(MapCoords* destination)
{
	GetCreature3D()->EyeLidLevel = -0.7f;
	GetCreature3D()->BlinkPeriod = 2500;
	return LookAround(destination);
}

int Creature::LookAtPartner(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.Partner != NULL)
	{
		destination->x = mind->agenda.SubActionAgenda.Partner->Pos.x;
		destination->z = mind->agenda.SubActionAgenda.Partner->Pos.z;
		destination->altitude = mind->agenda.SubActionAgenda.Partner->GetHeight();
		return true;
	}
	return false;
}

int Creature::LookAtDependents(MapCoords* destination)
{
	if (ControlledVillagers.count > 0)
	{
		Villager* villager = ControlledVillagers.GetAtPosition(GAME_RAND(515, ControlledVillagers.count));
		destination->x = villager->Pos.x;
		destination->z = villager->Pos.z;
		destination->altitude = villager->GetHeight();
		return true;
	}
	return false;
}

int Creature::LookAtObjectFlutteringEyelids(MapCoords* destination)
{
	GetCreature3D()->BlinkPeriod = 1250;
	return LookAtObjectArgument(destination);
}

int Creature::LookFrightened(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_NEUTRAL;
	return LookAround(destination);
}

int Creature::LookWhileRunningAwayFromObject(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_NEUTRAL;
	mind->LookState.TurnsSinceRunAwayLookSwitch++;
	if (mind->LookState.LookingBackWhileRunningAway)
	{
		if (mind->LookState.TurnsSinceRunAwayLookSwitch >
		    (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * GetInfo()->SecondsLookingBackWhileRunningAway))
		{
			mind->LookState.LookingBackWhileRunningAway = false;
			mind->LookState.TurnsSinceRunAwayLookSwitch = 0;
		}
		return LookAtObjectArgument(destination);
	}
	if (mind->LookState.TurnsSinceRunAwayLookSwitch >
	    (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * GetInfo()->SecondsLookingAheadWhileRunningAway))
	{
		mind->LookState.LookingBackWhileRunningAway = true;
		mind->LookState.TurnsSinceRunAwayLookSwitch = 0;
	}
	return false;
}

int Creature::LookWhileRunningAwayFromHand(MapCoords* destination)
{
	mind->LookState.TurnsSinceRunAwayLookSwitch++;
	if (mind->LookState.LookingBackWhileRunningAway)
	{
		if (mind->LookState.TurnsSinceRunAwayLookSwitch >
		    (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * GetInfo()->SecondsLookingBackWhileRunningAway))
		{
			mind->LookState.LookingBackWhileRunningAway = false;
			mind->LookState.TurnsSinceRunAwayLookSwitch = 0;
		}
		return LookAtHand(destination);
	}
	if (mind->LookState.TurnsSinceRunAwayLookSwitch >
	    (unsigned long)((1000 / GameInfo.MillisecondsPerGameTurn) * GetInfo()->SecondsLookingAheadWhileRunningAway))
	{
		mind->LookState.LookingBackWhileRunningAway = true;
		mind->LookState.TurnsSinceRunAwayLookSwitch = 0;
	}
	return false;
}

int Creature::LookAtPlayer(MapCoords* destination)
{
	if (mind->AttitudeToPlayer.HandMovement > 30.0f)
	{
		return LookAtHand(destination);
	}
	return LookAtCamera(destination);
}

int Creature::LookAtPosition(MapCoords* destination)
{
	CreatureSubActionAgenda& subActionAgenda = mind->agenda.SubActionAgenda;
	MapCoords                pos;
	GLandscape::ConvertLandscapePointToMapCoord(subActionAgenda.SubActions[subActionAgenda.CurrentSubAction].Point,
	                                            pos);
	*destination = pos;
	float distance = GUtils::GetDistanceInMetres(&Pos, destination);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_AT_POSITION_MIN_DISTANCE)
	{
		return false;
	}
	return true;
}

int Creature::LookAtObjectArgumentTop(MapCoords* destination)
{
	CreatureBelief* belief = mind->agenda.CurrentPlan.ObjectToActOn;
	Object*         object = dynamic_cast<Object*>(belief->Pointer);
	float           distance = GUtils::GetDistanceInMetres(&Pos, &object->Pos);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_AT_POSITION_MIN_DISTANCE)
	{
		return false;
	}
	destination->x = belief->Pos.x;
	destination->z = belief->Pos.z;
	Creature* creature = dynamic_cast<Creature*>(object);
	if (creature != NULL)
	{
		if (creature->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
		{
			destination->altitude = creature->GetHeight();
		}
		else
		{
			float altitude = destination->altitude;
			destination->altitude = creature->physical->Creature3d->GetHeadPos()->y - altitude;
		}
		return true;
	}
	if (object->Game3dObject != NULL)
	{
		float scale = object->GetScale();
		destination->altitude = scale * object->Game3dObject->GetMesh()->BoundingBox.size.y * 2.0f;
	}
	else
	{
		destination->altitude = 0.0f;
	}
	return true;
}

int Creature::LookAtObjectArgumentBottom(MapCoords* destination)
{
	float distance = GUtils::GetDistanceInMetres(&Pos, &mind->agenda.CurrentPlan.ObjectToActOn->Pointer->Pos);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_AT_POSITION_MIN_DISTANCE)
	{
		return false;
	}
	destination->x = mind->agenda.CurrentPlan.ObjectToActOn->Pos.x;
	destination->z = mind->agenda.CurrentPlan.ObjectToActOn->Pos.z;
	return true;
}

int Creature::LookAtObjectArgument(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].Belief != NULL)
	{
		CreatureBelief* belief =
			mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].Belief;
		Object* object = dynamic_cast<Object*>(belief->Pointer);
		if (object != physical->ObjectCarried)
		{
			float distance = GUtils::GetDistanceInMetres(&Pos, &belief->Pos);
			if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_AT_POSITION_MIN_DISTANCE)
			{
				return false;
			}
			destination->x = object != NULL ? object->Pos.x : belief->Pos.x;
			destination->z = object != NULL ? object->Pos.z : belief->Pos.z;
			if (object != NULL)
			{
				float altitude = object->Pos.altitude;
				destination->altitude = altitude + object->GetHeight();
			}
			else
			{
				destination->altitude = 0.0f;
			}
			return true;
		}
	}
	return false;
}

int Creature::LookAtFlyingObject(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].Belief != NULL)
	{
		CreatureBelief* belief =
			mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].Belief;
		Object* object = dynamic_cast<Object*>(belief->Pointer);
		if (object != physical->ObjectCarried)
		{
			MapCoords* pos = object != NULL ? &object->Pos : &belief->Pointer->Pos;
			*destination = *pos;
			return true;
		}
	}
	return false;
}

int Creature::LookAround(MapCoords* destination)
{
	if (mind->VisionState.ThingToLookAt.IsSet)
	{
		*destination = mind->VisionState.ThingToLookAt.GetPosToLookAt();
	}
	else
	{
		*destination = DestPos;
	}
	return true;
}

int Creature::LookAtHand(MapCoords* destination)
{
	if (GetPlayer() != NULL)
	{
		LHPoint handPos = GetNearestHandInterfaceStatus()->ReportedHandPos;
		GLandscape::ConvertLandscapePointToMapCoord(handPos, *destination);
		destination->altitude = handPos.y - LH3DIsland::GetAltitude(handPos);
		return true;
	}
	return false;
}

int Creature::LookAtFeet(MapCoords* destination)
{
	float    heading = physical->Creature3d->Heading;
	uint32_t angle = GUtils::ConvertScawenAngleToGameAngle(heading);
	float    x = Pos.MetersX() + GUtils::GetXByAngle(angle, CREATURE_LOOK_AT_FEET_DISTANCE);
	destination->SetWholeX((long)(x * MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
	float z = Pos.MetersZ() + GUtils::GetZByAngle(angle, CREATURE_LOOK_AT_FEET_DISTANCE);
	destination->SetWholeZ((long)(z * MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
	return true;
}

int Creature::LookAtCamera(MapCoords* destination)
{
	if (GetPlayer() != NULL)
	{
		LHPoint cameraPos = GetNearestCameraInterfaceStatus()->CameraPos;
		GLandscape::ConvertLandscapePointToMapCoord(cameraPos, *destination);
		destination->altitude = cameraPos.y - LH3DIsland::GetAltitude(cameraPos);
		return true;
	}
	return false;
}

float MobileStatic::GetHowMuchCreatureWantsToLookAtMe()
{
	return IsToy(NULL) ? 0.9f : 0.4f;
}

float Dove::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.9f;
}

float Animal::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.7f;
}

float Creature::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.85f;
}

float Villager::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.5f;
}

float Citadel::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.9f;
}

float Abode::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.4f;
}

float Tree::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.3f;
}

float Fixed::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.25f;
}

CreatureInterestingThingToLookAt::CreatureInterestingThingToLookAt()
{
	IsSet = false;
	Thing = NULL;
	Priority = 0.0f;
	TurnsLookedAt = 0;
}

MapCoords CreatureInterestingThingToLookAt::GetPosToLookAt()
{
	if (Type == THING_TO_LOOK_AT_TYPE_OBJECT && Thing != NULL)
	{
		MapCoords pos = Thing->Pos;
		float     height = Thing->GetHeight();
		pos.altitude = height;
		return pos;
	}
	return coords;
}

float CreatureInterestingThingToLookAt::CalculateDistance(Creature* creature)
{
	MapCoords creaturePos = creature->Pos;
	MapCoords pos;
	if (IsSet)
	{
		if (Type == THING_TO_LOOK_AT_TYPE_OBJECT && Thing != NULL)
		{
			pos = Thing->Pos;
		}
		else
		{
			pos = coords;
		}
		return GUtils::GetDistanceInMetres(creaturePos, pos);
	}
	return MaxFloat;
}

float CreatureInterestingThingToLookAt::CalculateOverallPriority(Creature* creature)
{
	if (IsSet)
	{
		float distance = CalculateDistance(creature);
		float range = (float)sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		CLAMP(distance, 0.0f, range);
		float visionFactor = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		return creature->mind->InnatePersonality.InterestInThingToLookAt[Type] * Priority * visionFactor;
	}
	return 0.0f;
}

void CreatureInterestingThingToLookAt::ConsiderNewObjectToLookAt(GameThingWithPos* object, Creature* creature)
{
	if (object != creature && creature->CanSeePos(object->Pos) && creature->IsHeadingTowardsPos(object->Pos, 6))
	{
		float wantsToLook = object->GetHowMuchCreatureWantsToLookAtMe();
		float distance = GUtils::GetDistanceInMetres(object->Pos, creature->Pos);
		float range = (float)sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float visionFactor = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float interest = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_OBJECT];
		float seconds = (float)(TurnsLookedAt / (1000 / GameInfo.MillisecondsPerGameTurn));
		CLAMP(seconds, 0.0f, MaxSecondsLookingAtThing);
		float newPriority = (1.0f - seconds / MaxSecondsLookingAtThing) * interest * visionFactor * wantsToLook;
		float overallPriority = CalculateOverallPriority(creature);
		if (!IsSet || newPriority > overallPriority)
		{
			IsSet = true;
			Type = THING_TO_LOOK_AT_TYPE_OBJECT;
			Thing = object;
			Priority = wantsToLook;
			TurnsLookedAt = 0;
		}
	}
}

void CreatureInterestingThingToLookAt::ConsiderNewMountainsToLookAt(Creature* creature)
{
	MapCoords nearest;
	if (creature->mind->ExplorationMap.FindNearest(REGION_TYPE_HILL, creature->Pos, &nearest,
	                                               PREFERENCE_THAT_REGION_HAS_NOT_BEEN_VISITED_0, true))
	{
		float priority = MountainLookPriority;
		float distance = GUtils::GetDistanceInMetres(nearest, creature->Pos);
		float range = (float)sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float visionFactor = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float interest = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_MOUNTAIN];
		float seconds = (float)(TurnsLookedAt / (1000 / GameInfo.MillisecondsPerGameTurn));
		CLAMP(seconds, 0.0f, MaxSecondsLookingAtThing);
		float newPriority = (1.0f - seconds / MaxSecondsLookingAtThing) * interest * visionFactor * priority;
		float overallPriority = CalculateOverallPriority(creature);
		if (!IsSet || newPriority > overallPriority)
		{
			IsSet = true;
			Type = THING_TO_LOOK_AT_TYPE_MOUNTAIN;
			coords = nearest;
			Priority = priority;
			TurnsLookedAt = 0;
		}
	}
}

void CreatureInterestingThingToLookAt::ConsiderNewWaterToLookAt(Creature* creature)
{
	MapCoords nearest;
	if (creature->mind->ExplorationMap.FindNearest(REGION_TYPE_WATER, creature->Pos, &nearest,
	                                               PREFERENCE_THAT_REGION_HAS_NOT_BEEN_VISITED_0, true))
	{
		float priority = WaterLookPriority;
		float distance = GUtils::GetDistanceInMetres(nearest, creature->Pos);
		float range = (float)sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float visionFactor = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float interest = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_SEA];
		float seconds = (float)(TurnsLookedAt / (1000 / GameInfo.MillisecondsPerGameTurn));
		CLAMP(seconds, 0.0f, MaxSecondsLookingAtThing);
		float newPriority = (1.0f - seconds / MaxSecondsLookingAtThing) * interest * visionFactor * priority;
		float overallPriority = CalculateOverallPriority(creature);
		if (!IsSet || newPriority > overallPriority)
		{
			IsSet = true;
			Type = THING_TO_LOOK_AT_TYPE_SEA;
			coords = nearest;
			Priority = priority;
			TurnsLookedAt = 0;
		}
	}
}

void CreatureInterestingThingToLookAt::Process(Creature* creature)
{
	if (IsSet)
	{
		if (Type == THING_TO_LOOK_AT_TYPE_OBJECT)
		{
			if (Thing == NULL)
			{
				IsSet = false;
				return;
			}
			if ((Thing->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) || !creature->CanSeePos(Thing->Pos) ||
			    !creature->IsHeadingTowardsPos(Thing->Pos, 6))
			{
				IsSet = false;
				Thing = NULL;
				return;
			}
		}
		else if (!creature->CanSeePos(coords) || !creature->IsHeadingTowardsPos(coords, 6))
		{
			IsSet = false;
			return;
		}
		TurnsLookedAt++;
	}
}
