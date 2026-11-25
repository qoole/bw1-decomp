#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_world_to_camera */

#include "Game.h"            /* For GTPointer::SetGameTurnValidated */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "Object.h"          /* For class Object */
#include "PSysAtomCore.h"    /* For class AtomCollection, class AtomCore */
#include "PSysRules.h"       /* For the rule classes */
#include "PSysManager.h"     /* For class PSysManager */
#include "ParticleCreator.h" /* For class ParticleCreator */

void UR_FollowLocalHand::ModifyAtomCore(AtomCore* core) const
{
	LHPoint pos;
	core->Collection->Manager->GetCurrentGesturePosn(&pos);
	core->GlobalToLocal(&pos);
	core->Velocity = (pos - core->LocalPos) * PSysManager::OneOverTimeStep;
	core->LocalPos = pos;
}

void RenderHandScaleFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * ScaleBy;
}

void RenderHandScaleTimesStrengthFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * manager->ProcessInfo.Strength * ScaleBy;
}

void UR_OrientSpriteWithVelocity::ModifyAtomCore(AtomCore* core) const
{
	AtomData* data;
	core->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Velocity.Init(core->Velocity, SmoothFactor);
	}
	data->Velocity.Update(PSysManager::TimeStep, core->Velocity);
	LHPoint up = LHPoint(0.0f, 1.0f, 0.0f) * ProportionDefault;
	LHPoint direction = up + data->Velocity.GetValue() * -1.0f;
	LH3DTech::g_world_to_camera.TransformVector(direction);
	core->SetAngleY((float)atan2(-direction.y, direction.x) + HALF_PI_F);
}

bool UR_AtomsAtEPTarget::ModifyAtomCollection(AtomCollection* collection) const
{
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->Target.Pointer == NULL && manager->Targets.GetNumObjects() != 0)
	{
		Object* object = dynamic_cast<Object*>(manager->Targets.TakeTargetObject());
		if (object != NULL)
		{
			data->Target = object;
			Game3DObject* object3d = data->Target->Get3DObjectForPSys();
			if (object3d == NULL)
			{
				return false;
			}
			long numAtoms = object3d->GetMesh()->ExtraDataCount;
			if (numAtoms == 0)
			{
				numAtoms = 5;
			}
			for (long i = 0; i < numAtoms; i++)
			{
				AtomCore* core = AtomCore::Create();
				collection->InitNewAtom(core, NextGroups);
				core->Particle = PCreator->CreateParticle(core);
			}
		}
	}
	if (data->Target.Pointer == NULL)
	{
		return true;
	}
	if (data->Target.IsValid())
	{
		Game3DObject* object3d = data->Target->Get3DObjectForPSys();
		if (object3d == NULL)
		{
			return false;
		}
		long index = 0;
		for (AtomCore* core = collection->Atoms.First; core != NULL; core = core->Next, index++)
		{
			LHPoint pos;
			if (!object3d->GetExtraPos(index, &pos))
			{
				pos = object3d->matrix.GetPos();
			}
			collection->GlobalToLocal(&pos);
			core->LocalPos = pos;
		}
	}
	else
	{
		while (true)
		{
			AtomCore* core = collection->Atoms.First;
			if (core == NULL)
			{
				break;
			}
			collection->DeleteFromAtomList(core);
		}
	}
	return true;
}
