#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */

#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRenderParticle.h"
#include "PSysSound.h"

static LHPoint ZeroPoint = LHPoint(0.0f, 0.0f, 0.0f);

static long NumAtomCores;
static long NumAtomCollections;

AtomCore* AtomCore::Create()
{
	AtomCore* core = NEW(46) AtomCore;
	core->RandomSeed = PSysManager::PSysRand(256);
	return core;
}

AtomCore::AtomCore()
	: Previous(NULL), Next(NULL), Velocity(0.0f, 0.0f, 0.0f), BirthTime(-1.0f), BaseScale(1.0f), Scale(1.0f),
	  StretchHeight(1.0f), LocalPos(0.0f, 0.0f, 0.0f), Colour(LH3D_COLOR_WHITE), Specular(0), DrawOnFirstUpdate(false),
	  DrawPosState(DRAW_POS_STATE_NEW), HasBeenDeflected(false), InUse(false), PreviousFrameTime(0.0f), FrameTime(0.0f),
	  GravityScale(1.0f), Collection(NULL), Offset(NULL), Particle(NULL)
{
	NumAtomCores++;
	RotationMatrix.SetIdentity();
	RandomSeed = 0;
}

uint32_t AtomCore::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_CORE;
}

char* AtomCore::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

void AtomCore::StopSound(PSysSound* sound)
{
	sound->Core = NULL;
	Sounds.RemoveFromList(sound);
}

AtomCore::~AtomCore()
{
	DeleteSubCollections();
	if (Particle != NULL)
	{
		delete Particle;
		Particle = NULL;
	}
	while (Sounds.Head() != NULL)
	{
		StopSound(Sounds.Head());
	}
	BaseAtomModifierData* data;
	while ((data = ModifierData.Head()) != NULL)
	{
		ModifierData.DeleteFromList(data);
	}
	if (Offset != NULL)
	{
		Offset->DecReference();
		Offset = NULL;
	}
	NumAtomCores--;
}

void AtomCore::SetDrawOffset(DrawOffset* offset)
{
	if (Offset != NULL)
	{
		Offset->DecReference();
	}
	Offset = offset;
	Offset->AddReference();
}

void AtomCore::DeleteSubCollections()
{
	AtomCollection* collection;
	while ((collection = SubCollections.Head()) != NULL)
	{
		SubCollections.DeleteFromList(collection);
	}
}

void AtomCore::AddSubCollections(const GJArray<long>& groups)
{
	for (long i = 0; i < groups.GetSize(); i++)
	{
		if (groups.Entry(i) != -1)
		{
			Collection->Manager->CreateCollection(groups.Entry(i), this);
		}
	}
}

void AtomCore::AddSubCollection(long group)
{
	if (group != -1)
	{
		Collection->Manager->CreateCollection(group, this);
	}
}

void AtomCore::MoveToBaseGroup(long group)
{
	PSysManager* manager = Collection->Manager;
	SetCollection(manager->FindBaseCollection(group));
}

void AtomCore::SetCollection(AtomCollection* collection)
{
	if (Collection != NULL)
	{
		Collection->Atoms.RemoveFromList(this);
	}
	Collection = collection;
	if (collection != NULL)
	{
		collection->Atoms.InsertIntoList(this);
	}
}

float AtomCore::GetRadius()
{
	if (Particle == NULL)
	{
		return 1.0f;
	}
	return Particle->GetRadius(GetCombinedScale());
}

long AtomCore::GetIndexInCollection()
{
	long index = 0;
	for (AtomCore* atom = Collection->Atoms.Head(); atom != NULL; atom = atom->Next)
	{
		if (atom == this)
		{
			return index;
		}
		index++;
	}
	return 0;
}

float AtomCore::GetAtomAge() const
{
	if (Collection->Manager == NULL)
	{
		return 0.0f;
	}
	return Collection->Manager->GetAge() - BirthTime;
}

void AtomCore::SetAtomAge(float age)
{
	if (Collection->Manager != NULL)
	{
		BirthTime = Collection->Manager->GetAge() - age;
	}
}

void AtomCore::LocalToGlobal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->LocalToGlobal(pos);
	}
}

void AtomCore::PostMultTransToTop(LHMatrix* matrix) const
{
	if (Collection != NULL)
	{
		Collection->PostMultTransToTop(matrix);
	}
}

void AtomCore::GlobalToLocal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->GlobalToLocal(pos);
	}
}

void AtomCore::PostMultTransFromTop(LHMatrix* matrix) const
{
	if (Collection != NULL)
	{
		Collection->PostMultTransFromTop(matrix);
	}
}

void AtomCore::CalculateGlobalPos(LHPoint* pos) const
{
	*pos = LocalPos;
	LocalToGlobal(pos);
}

void AtomCore::CompLocalMatrix(LHMatrix* matrix) const
{
	*matrix = RotationMatrix;
	float scale = GetCombinedScale();
	float stretched_scale = scale * StretchHeight;
	matrix->_11 *= scale;
	matrix->_12 *= scale;
	matrix->_13 *= scale;
	matrix->_21 *= stretched_scale;
	matrix->_22 *= stretched_scale;
	matrix->_23 *= stretched_scale;
	matrix->_31 *= scale;
	matrix->_32 *= scale;
	matrix->_33 *= scale;
	matrix->_41 = LocalPos.x;
	matrix->_42 = LocalPos.y;
	matrix->_43 = LocalPos.z;
}

void AtomCore::CalculateGlobalPos(LHMatrix* matrix) const
{
	CompLocalMatrix(matrix);
	PostMultTransToTop(matrix);
}

void AtomCore::GetRandomSurfacePos(LHPoint* pos) const
{
	LHMatrix matrix;
	if (Particle != NULL)
	{
		CalculateGlobalPos(&matrix);
		Particle->GetRandomSurfacePos(matrix, pos);
	}
}

long AtomCore::GetFrame() const
{
	return (long)fmod(FrameTime, AnimInfo.FrameCount);
}

void AtomCore::SetFrame(long frame)
{
	FrameTime = PreviousFrameTime = (float)frame;
}

void AtomCore::SetRotationMatrix(const LHMatrix& matrix)
{
	RotationMatrix = matrix;
	RotationMatrix._41 = 0.0f;
	RotationMatrix._42 = 0.0f;
	RotationMatrix._43 = 0.0f;
}

void AtomCore::GetLastGlobalMovement(LHPoint* movement) const
{
	if (DrawPosState == DRAW_POS_STATE_READY)
	{
		*movement = LHPoint(LastDrawPosInfo.Transform._41 - DrawPosInfo.Transform._41,
		                    LastDrawPosInfo.Transform._42 - DrawPosInfo.Transform._42,
		                    LastDrawPosInfo.Transform._43 - DrawPosInfo.Transform._43);
	}
	else
	{
		*movement = ZeroPoint;
	}
}

PSysSound* AtomCore::GetSoundOfAction(long action)
{
	for (GJDoubleLinkList<PSysSound>::Iterator it(Sounds); !it.IsFinished(); it++)
	{
		if (it->Action.Action == action)
		{
			return it.GetRef();
		}
	}
	return NULL;
}

bool AtomCore::HasActiveSoundOfAction(long action)
{
	bool found = false;
	for (GJDoubleLinkList<PSysSound>::Iterator it(Sounds); !it.IsFinished() && !found; it++)
	{
		found = it->Action.Action == action && it->IsActive();
	}
	return found;
}

void AtomCore::StopAllSounds()
{
	while (Sounds.Head() != NULL)
	{
		StopSound(Sounds.Head());
	}
}

AtomCollection::AtomCollection() : Previous(NULL), Next(NULL)
{
	Init();
}

uint32_t AtomCollection::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_COLLECTION;
}

char* AtomCollection::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

void AtomCollection::Init()
{
	NumAtomCollections++;
	ParentAtom = NULL;
	Group = -1;
	Manager = NULL;
	Alpha = LH3D_COLOR_OPAQUE;
	ParticleChain = NULL;
	InGlobalCoords = true;
	InterpolateDrawPos = true;
	ShouldBeEmitting = true;
	BirthTime = 0.0f;
	TransmitsTransform = false;
}

const LHPoint* AtomCollection::GetCurrentParentPos()
{
	if (ParentAtom == NULL)
	{
		return Manager->GetOrigin();
	}
	return &ParentAtom->LocalPos;
}

const LHPoint* AtomCollection::GetCurrentParentVel()
{
	if (ParentAtom == NULL)
	{
		return &ZeroPoint;
	}
	return &ParentAtom->Velocity;
}

void AtomCollection::GetCurrentParentPosInLocals(LHPoint* pos)
{
	if (ParentAtom == NULL)
	{
		*pos = *Manager->GetOrigin();
		GlobalToLocal(pos);
	}
	else
	{
		*pos = ParentAtom->LocalPos;
		ParentAtom->LocalToGlobal(pos);
		GlobalToLocal(pos);
	}
}

void AtomCollection::DeleteFromAtomList(AtomCore* core)
{
	Atoms.DeleteFromList(core);
	Manager->NumAtoms--;
}

float AtomCollection::GetAge()
{
	if (Manager == NULL)
	{
		return 0.0f;
	}
	return Manager->GetAge() - BirthTime;
}

void AtomCollection::RecursiveMoveAllGlobalAtomsBy(const LHPoint& offset)
{
	if (InGlobalCoords)
	{
		for (GJDoubleLinkList<AtomCore>::Iterator atoms(Atoms); !atoms.IsFinished(); atoms++)
		{
			atoms->LocalPos =
				LHPoint(offset.x + atoms->LocalPos.x, atoms->LocalPos.y + offset.y, atoms->LocalPos.z + offset.z);
			for (GJDoubleLinkList<AtomCollection>::Iterator collections(atoms->SubCollections);
			     !collections.IsFinished(); collections++)
			{
				collections->RecursiveMoveAllGlobalAtomsBy(offset);
			}
		}
	}
}

void AtomCore::SetMatrix(const LHMatrix& matrix)
{
	LocalPos = LHPoint(matrix._41, matrix._42, matrix._43);
	RotationMatrix = matrix;
	Scale = sqrt(matrix._21 * matrix._21 + matrix._22 * matrix._22 + matrix._23 * matrix._23);
	float inverse_scale = 1.0f / Scale;
	RotationMatrix._11 *= inverse_scale;
	RotationMatrix._12 *= inverse_scale;
	RotationMatrix._13 *= inverse_scale;
	RotationMatrix._21 *= inverse_scale;
	RotationMatrix._22 *= inverse_scale;
	RotationMatrix._23 *= inverse_scale;
	RotationMatrix._31 *= inverse_scale;
	RotationMatrix._32 *= inverse_scale;
	RotationMatrix._33 *= inverse_scale;
	RotationMatrix._41 = 0.0f;
	RotationMatrix._42 = 0.0f;
	RotationMatrix._43 = 0.0f;
}

void AtomCore::SetAngleXYZ(float angle_x, float angle_y, float angle_z)
{
	RotationMatrix.SetRotationX(angle_x);
	RotationMatrix.RotateY(angle_y);
	RotationMatrix.RotateZ(angle_z);
}

void AtomCore::SetAngleY(float angle)
{
	RotationMatrix.SetRotationY(angle);
}

void AtomCore::SetAngleZ(float angle)
{
	RotationMatrix._41 = RotationMatrix._42 = RotationMatrix._43 = 0.0f;
	RotationMatrix._32 = 0.0f;
	RotationMatrix._31 = 0.0f;
	RotationMatrix._23 = 0.0f;
	RotationMatrix._13 = 0.0f;
	RotationMatrix._33 = 1.0f;
	RotationMatrix._11 = RotationMatrix._22 = cos(angle);
	RotationMatrix._21 = sin(angle);
	RotationMatrix._12 = -RotationMatrix._21;
}

void AtomCore::RandomiseOrientation()
{
	SetAngleXYZ(PSysManager::PSysFloatRand(TWO_PI), PSysManager::PSysFloatRand(TWO_PI),
	            PSysManager::PSysFloatRand(TWO_PI));
}

void AtomCore::PostMultTransToRoot(LHMatrix* matrix) const
{
	const AtomCore* atom = this;
	while (atom->Collection != NULL)
	{
		if (!atom->Collection->TransmitsTransform)
		{
			LHMatrix local;
			atom->CompLocalMatrix(&local);
			matrix->PostMultiply(local);
			return;
		}
		atom = atom->GetParentAtom();
		if (atom == NULL)
		{
			return;
		}
	}
}

void AtomCollection::AddToAtomList(AtomCore* core)
{
	Atoms.InsertIntoList(core);
	Manager->NumAtoms++;
}

void AtomCollection::CommonInitNewAtom(AtomCore* core)
{
	if (core != NULL)
	{
		core->Collection = this;
		AddToAtomList(core);
		core->Velocity = LHPoint(0.0f, 0.0f, 0.0f);
		core->SetAtomAge(0.0f);
		core->InUse = true;
		if (ParentAtom == NULL)
		{
			core->LocalPos = *Manager->GetOrigin();
		}
		else if (ParentAtom->Collection->TransmitsTransform)
		{
			core->LocalPos = LHPoint(0.0f, 0.0f, 0.0f);
		}
		else
		{
			LHMatrix matrix;
			matrix.SetIdentity();
			ParentAtom->PostMultTransToRoot(&matrix);
			core->LocalPos = matrix.GetPos();
		}
	}
}

void AtomCollection::InitNewAtom(AtomCore* core, const GJArray<long>& groups)
{
	CommonInitNewAtom(core);
	core->AddSubCollections(groups);
}

void AtomCollection::InitNewAtom(AtomCore* core, long group)
{
	CommonInitNewAtom(core);
	core->AddSubCollection(group);
}

void AtomCollection::LocalToGlobal(LHPoint* pos) const
{
	if (!InGlobalCoords && ParentAtom != NULL)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		PostMultTransToTop(&matrix);
		matrix.TransformPoint(*pos);
	}
}

void AtomCollection::PostMultTransToTop(LHMatrix* matrix) const
{
	if (!InGlobalCoords)
	{
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->Collection->TransmitsTransform)
			{
				LHMatrix local;
				atom->CompLocalMatrix(&local);
				matrix->PostMultiply(local);
			}
		}
	}
}

void AtomCollection::PostMultTransFromTop(LHMatrix* matrix) const
{
	if (!InGlobalCoords)
	{
		LHMatrix total;
		total.SetIdentity();
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->Collection->TransmitsTransform)
			{
				LHMatrix local;
				atom->CompLocalMatrix(&local);
				total.PostMultiply(local);
			}
		}
		LHMatrix inverse;
		inverse.SetInverse(total);
		matrix->PostMultiply(inverse);
	}
}

void AtomCollection::GlobalToLocal(LHPoint* pos) const
{
	if (!InGlobalCoords)
	{
		LHMatrix total;
		bool     initialised = false;
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->Collection->TransmitsTransform)
			{
				LHMatrix local;
				atom->CompLocalMatrix(&local);
				LHMatrix inverse;
				inverse.SetInverse(local);
				if (!initialised)
				{
					total.SetIdentity();
					initialised = true;
				}
				total.PreMultiply(inverse);
			}
		}
		if (initialised == true)
		{
			total.TransformPoint(*pos);
		}
	}
}
