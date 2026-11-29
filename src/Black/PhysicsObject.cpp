#include "GameTimeConstants.h"
#include "PhysicsObject.h"

#include "ColourConstants.h" /* For White */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Abode.h"
#include "ViscousLiquid.h" /* For struct FragMesh */
#include "DeadTree.h"
#include "FireEffect.h"
#include "Fragment.h"
#include "Game.h"
#include "Game3DObject.h"
#include "Landscape.h"
#include "Object.h"
#include "Reaction.h"
#include "Villager.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <string.h> /* For memcpy */

#define FAKE_OBJECT_MAX_COUNT 0xf
#define FAKE_OBJECT_STEPS     0x14

static LHMatrix FakeObjectMatrices[FAKE_OBJECT_MAX_COUNT + 1];
static long     FakeObjectCount;
static long     FakeObjectIndex;

static PhysicsObject* PhysicsObjects;
static long           NumPhysicsObjects;
static long           MaxPhysicsObjects;
static long           NumSoundEvents;
static long           UpdatingPhysics;

PhysOb   PhysicsObject::PredictionPhysOb;
uint32_t PhysicsObject::PredictionActive;
Object*  PhysicsObject::PredictionObject;

PhysicsObject::PhysicsObject()
{
	Matrix.SetIdentity();
}

PhysicsObject::~PhysicsObject() {}

void PhysicsObject::DeleteAll()
{
	for (long i = 0; i < NumPhysicsObjects; i++)
	{
		PhysicsObjects[i].Physics.DeInitialise();
	}
	delete[] PhysicsObjects;
	PhysicsObjects = NULL;
	NumPhysicsObjects = 0;
	MaxPhysicsObjects = 0;
	NumSoundEvents = 0;
	if (PredictionActive)
	{
		PredictionActive = false;
		PredictionPhysOb.DeInitialise();
		PredictionObject = NULL;
	}
}

Object* PhysicsObject::GetGameObjectWhoHitMe()
{
	if (WhoHitMe != NULL)
	{
		return WhoHitMe->object;
	}
	return NULL;
}

GInterfaceStatus* PhysicsObject::GetInterfaceStatusWhoHitMe()
{
	if (WhoHitMe != NULL)
	{
		return WhoHitMe->status;
	}
	return NULL;
}

void PhysicsObject::UpdateFakeObject(long count)
{
	long i;
	if (count >= FAKE_OBJECT_MAX_COUNT)
	{
		count = FAKE_OBJECT_MAX_COUNT;
	}
	FakeObjectCount = count;
	for (i = 0; i < count; i++)
	{
		FakeObjectMatrices[i] = PredictionPhysOb.Matrix;
		for (long step = 0; step < FAKE_OBJECT_STEPS; step++)
		{
			PredictionPhysOb.ZeroForces();
			PredictionPhysOb.CheckVGround();
			PredictionPhysOb.UpdateForces();
			PredictionPhysOb.UpdateMotion();
		}
	}
	FakeObjectMatrices[i] = PredictionPhysOb.Matrix;
	FakeObjectIndex = 0;
}

PhysicsObject* PhysicsObject::SearchForPhysicsObject(Object* object)
{
	PhysicsObject* physics_object = PhysicsObjects;
	for (long i = 0; i < NumPhysicsObjects; i++)
	{
		if (physics_object->object == object)
		{
			return physics_object;
		}
		physics_object++;
	}
	return NULL;
}

Object* PhysicsObject::FindObject(bool32_t(__cdecl* check)(GameThingWithPos* thing, SCRIPT_OBJECT_TYPE type,
                                                           uint32_t subtype),
                                  SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	PhysicsObject* physics_object = PhysicsObjects;
	for (long i = 0; i < NumPhysicsObjects; i++, physics_object++)
	{
		if (check(physics_object->object, type, subtype))
		{
			return physics_object->object;
		}
	}
	return NULL;
}

GPlayer* PhysicsObject::GetPlayer()
{
	if (status == NULL)
	{
		return NULL;
	}
	return status->GetPlayer();
}

GPlayer* PhysicsObject::GetPlayerWhoHitMe()
{
	if (GetInterfaceStatusWhoHitMe() == NULL)
	{
		return NULL;
	}
	return GetInterfaceStatusWhoHitMe()->GetPlayer();
}

void PhysicsObject::MakeSureEndSlotIsFree()
{
	long num_objects = NumPhysicsObjects;
	long max_objects = MaxPhysicsObjects;
	if (num_objects == max_objects)
	{
		max_objects += 0x10;
		MaxPhysicsObjects = max_objects;
		PhysicsObject* new_objects = NEW(436) PhysicsObject[max_objects];
		if (PhysicsObjects != NULL)
		{
			memcpy(new_objects, PhysicsObjects, NumPhysicsObjects * sizeof(PhysicsObject));
			delete[] PhysicsObjects;
		}
		for (long i = 0; i < NumPhysicsObjects; i++)
		{
			if (new_objects[i].WhoHitMe != NULL)
			{
				new_objects[i].WhoHitMe = new_objects + (new_objects[i].WhoHitMe - PhysicsObjects);
			}
		}
		PhysicsObjects = new_objects;
	}
}

void PhysicsObject::InternalAddToSystem(Object* object)
{
	Game3DObject* object_3d = object->Game3dObject;
	object->GetWorldMatrix(&object_3d->matrix);
	MakeSureEndSlotIsFree();
	PhysicsObject* physics_object = &PhysicsObjects[NumPhysicsObjects];
	physics_object->Physics.Initialise(object_3d, object->GetScale());
	object->SetUpPhysOb(&physics_object->Physics);
	physics_object->Physics.AngularVelocity.x = 0.0f;
	physics_object->Physics.AngularVelocity.y = 0.0f;
	physics_object->Physics.AngularVelocity.z = 0.0f;
	physics_object->Physics.Velocity.x = 0.0f;
	physics_object->Physics.Velocity.y = 0.0f;
	physics_object->Physics.Velocity.z = 0.0f;
	physics_object->object = object;
	physics_object->CollidedWith = NULL;
	physics_object->Physics.Frozen = true;
	physics_object->ImpactDamage = 0.0f;
	if (dynamic_cast<Villager*>(object) != NULL)
	{
		physics_object->Type = PHYSICS_OBJECT_TYPE_VILLAGER;
	}
	else
	{
		physics_object->Type = PHYSICS_OBJECT_TYPE_NORMAL;
	}
	physics_object->status = NULL;
	physics_object->ImpactForce.z = 0.0f;
	physics_object->ImpactForce.y = 0.0f;
	physics_object->ImpactForce.x = 0.0f;
	physics_object->WhoHitMe = NULL;
	physics_object->Flags = PHYSICS_OBJECT_FLAG_ADDED;
	physics_object->AlwaysRemainsInInternalSystem = object->GetAlwaysRemainsInPhysicsInternalSystem();
	NumPhysicsObjects++;
}

void PhysicsObject::RemoveReferencesToObject(Object* object)
{
	PhysicsObject* physics_object = PhysicsObjects;
	for (long i = 0; i < NumPhysicsObjects; i++)
	{
		if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(physics_object->object);
			if (abode != NULL)
			{
				if (abode->DestructionMesh != NULL && abode->DestructionMesh->LastHitter == object)
				{
					abode->DestructionMesh->LastHitter = NULL;
				}
				if (physics_object->CollidedWith == object)
				{
					physics_object->CollidedWith = NULL;
				}
			}
		}
		physics_object++;
	}
}

void PhysicsObject::DrawAll()
{
	long           i = 0;
	PhysicsObject* physics_object = PhysicsObjects;
	for (; i < NumPhysicsObjects; i++, physics_object++)
	{
		if (!physics_object->Physics.Frozen && physics_object->Physics.Matrix._42 > -physics_object->Physics.Radius)
		{
			Object*       object = physics_object->object;
			Game3DObject* object_3d = object->Game3dObject;
			Fragment*     fragment = dynamic_cast<Fragment*>(object);
			if (fragment != NULL)
			{
				if (fragment->frag_mesh != NULL && object_3d != NULL)
				{
					fragment->frag_mesh->Draw(&object_3d->matrix, object_3d->matrix.GetPos());
				}
			}
			else if (object_3d != NULL)
			{
				bool32_t human_shadowed = false;
				if (object->Get3DType() == LH3DObject::ANIMATED)
				{
					human_shadowed = object_3d->IsHumanShadowed();
					if (human_shadowed)
					{
						object_3d->SetHumanShadowed(false);
					}
					object_3d->SetCurrentCycleTime(object->MoveAnimByTime(
						object_3d->GetCurrentAnim(), object_3d->GetCurrentCycleTime(), GGame::g_game->TimeInc));
				}
				PhysicsObjects[i].object->DrawOutOfMap(true);
				PhysicsObjects[i].Matrix = PhysicsObjects[i].object->Game3dObject->matrix;
				if (human_shadowed)
				{
					object_3d->SetHumanShadowed(true);
				}
			}
		}
	}
	if (PredictionActive)
	{
		Game3DObject* object_3d = PredictionObject->Game3dObject;
		if (object_3d != NULL)
		{
			if (PredictionObject->GetFireEffect() != NULL)
			{
				object_3d->CombineColorFromPos(0xFFFFFFFF,
				                               PredictionObject->GetFireEffect()->GetFireEffectSpecularColor());
			}
			else
			{
				LH3DIsland::GetColorAndSpecularWithFog(&object_3d->matrix.GetPos(), &object_3d->color,
				                                       &object_3d->specular);
			}
			object_3d->AddForDrawing(NULL);
			if (PredictionObject->IsARootedObject())
			{
				DeadTree::DrawRoots(object_3d);
			}
		}
	}
}

PhysicsObject* PhysicsObject::AddObject(Object* object, const LHPoint& velocity, const LHPoint& angular_velocity,
                                        Object* thrower, GInterfaceStatus* status)
{
	if (!object->CanBecomeAPhysicsObject())
	{
		return NULL;
	}
	if (object->Flags & (1 << GAME_THING_WITH_POS_FLAG_IMMOVABLE_BIT))
	{
		return NULL;
	}
	MakeSureEndSlotIsFree();
	long           found = 0;
	long           index;
	PhysicsObject* existing;
	for (long i = 0; i < NumPhysicsObjects; i++)
	{
		if (PhysicsObjects[i].object == object)
		{
			found = 1;
			index = i;
			existing = &PhysicsObjects[i];
		}
	}
	if (found && !existing->Physics.Frozen)
	{
		return NULL;
	}
	if (found)
	{
		PhysicsObjects[index].Physics.DeInitialise();
		NumPhysicsObjects--;
		if (index != NumPhysicsObjects)
		{
			PhysicsObjects[index] = PhysicsObjects[NumPhysicsObjects];
		}
	}
	Game3DObject* object_3d = object->Game3dObject;
	MakeSureEndSlotIsFree();
	PhysicsObject* physics_object = &PhysicsObjects[NumPhysicsObjects];
	physics_object->Physics.Initialise(object_3d, object->GetScale());
	object->SetUpPhysOb(&physics_object->Physics);
	LHMatrix& inertia = physics_object->Physics.InertiaTensor;
	LHMatrix& matrix = physics_object->Physics.Matrix;
	float     x = inertia.m[3] * angular_velocity.y + inertia.m[6] * angular_velocity.z +
	              inertia.m[0] * angular_velocity.x + inertia.m[9];
	float     y = inertia.m[4] * angular_velocity.y + inertia.m[7] * angular_velocity.z +
	              inertia.m[1] * angular_velocity.x + inertia.m[10];
	float     z = inertia.m[5] * angular_velocity.y + inertia.m[8] * angular_velocity.z +
	              inertia.m[2] * angular_velocity.x + inertia.m[11];
	physics_object->Physics.AngularVelocity.x = matrix.m[6] * z + matrix.m[3] * y + matrix.m[0] * x;
	physics_object->Physics.AngularVelocity.y = matrix.m[7] * z + matrix.m[4] * y + matrix.m[1] * x;
	physics_object->Physics.AngularVelocity.z = matrix.m[8] * z + matrix.m[5] * y + matrix.m[2] * x;
	physics_object->Physics.Velocity = velocity;
	if (physics_object->Physics.Velocity.GetNormeSq() > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
	{
		physics_object->Physics.Velocity.SetLength(PhysOb::MaximumVelocity);
	}
	physics_object->object = object;
	physics_object->CollidedWith = thrower;
	physics_object->Physics.Frozen = false;
	if (dynamic_cast<Villager*>(object) != NULL)
	{
		physics_object->Type = PHYSICS_OBJECT_TYPE_VILLAGER;
	}
	else
	{
		physics_object->Type = PHYSICS_OBJECT_TYPE_NORMAL;
	}
	physics_object->Flags = PHYSICS_OBJECT_FLAG_ADDED;
	physics_object->AlwaysRemainsInInternalSystem = object->GetAlwaysRemainsInPhysicsInternalSystem();
	physics_object->ImpactForce.z = 0.0f;
	physics_object->ImpactForce.y = 0.0f;
	physics_object->ImpactForce.x = 0.0f;
	physics_object->status = status;
	physics_object->WhoHitMe = NULL;
	NumPhysicsObjects++;
	return physics_object;
}

Object* PhysicsObject::RemoveObject(Object* object, bool insert_back_into_map, bool end_physics)
{
	if (UpdatingPhysics == 1)
	{
		return NULL;
	}
	Object* result = NULL;
	long    i = 0;
	for (; i < NumPhysicsObjects; i++)
	{
		Object* removed = PhysicsObjects[i].object;
		if (removed == object)
		{
			float y_angle;
			float x_angle;
			float z_angle;
			PhysicsObjects[i].Physics.Matrix.GetYXZ(&y_angle, &x_angle, &z_angle);
			removed->SetXYZAngles(x_angle, y_angle, z_angle);
			LHMatrix matrix;
			PhysicsObjects[i].Physics.FillPositionMatrixGameFriendly(matrix);
			LHPoint point(matrix._41, matrix._42, matrix._43);
			GLandscape::ConvertLHPointToMapCoord(point, removed->Pos);
			if (end_physics)
			{
				removed = removed->EndPhysics(&PhysicsObjects[i], insert_back_into_map);
				if ((PhysicsObjects[i].Flags & PHYSICS_OBJECT_FLAG_LANDED) && removed->Pos.IsLand())
				{
					removed->DropSfx();
				}
			}
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(removed, REACTION_REACT_TO_FLYING_OBJECT);
			removed->InPhysics = false;
			removed->SetXYZAngles(x_angle, y_angle, z_angle);
			PhysicsObjects[i].Physics.DeInitialise();
			removed->GetWorldMatrix(&removed->Game3dObject->matrix);
			result = removed;
			NumPhysicsObjects--;
			if (i != NumPhysicsObjects)
			{
				PhysicsObjects[i] = PhysicsObjects[NumPhysicsObjects];
				i--;
			}
		}
		else if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(removed);
			if (abode != NULL)
			{
				if (abode->DestructionMesh != NULL && abode->DestructionMesh->LastHitter == object)
				{
					abode->DestructionMesh->LastHitter = NULL;
				}
				if (PhysicsObjects[i].CollidedWith == object)
				{
					PhysicsObjects[i].CollidedWith = NULL;
				}
			}
		}
	}
	return result;
}
