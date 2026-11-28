#include <math.h> /* For cos, log, pow, sin */

#include "PSysTornado.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>  /* For LH3DStorm::KillStorm */

#include "GJUtils.h"         /* For boundf */
#include "GJVnoise.h"        /* For class Noise */
#include "ParticleCreator.h" /* For class ParticleCreator */
#include "PSysAtomCore.h"    /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"     /* For class PSysManager */
#include "PSysRules.h"       /* For class UR_Tornado */
#include "SpellEventInfo.h"  /* For struct SpellEventInfo */

static AtomCollection*             TornadoCollection;
static UR_Tornado::CollectionData* TornadoData;

#include "ParticleConstants.h"

#include "GameTimeConstants.h"

#include "ColourConstants.h" /* For White */

#include "HalfLifeConstants.h"

void UR_Tornado::InitFlyingAtoms(AtomCollection* collection) const
{
	if (SpriteCreator != NULL)
	{
		for (long i = 0; i < NumAtomsToCreate; i++)
		{
			AtomCore* core = AtomCore::Create();
			core->Particle = SpriteCreator->CreateParticle(core);
			collection->InitNewAtom(core, NextGroups);
			FlyingAtomData* atomData;
			core->GetModifierData(this, atomData);
			InitFlyingAtomThetaDotScale(core, atomData);
			atomData->TargetHeight = (float)(NumAtomsToCreate - i) / NumAtomsToCreate;
			LHPoint point;
			GetFlightPathPoint(atomData->TargetHeight, &point);
			float angle = PSysManager::PSysFloatRand(TWO_PI);
			float radius = GetRadiusAtHeight(atomData->TargetHeight);
			core->LocalPos = point + LHPoint((float)cos(angle) * radius, 0.0f, (float)sin(angle) * radius);
		}
	}
}

void UR_Tornado::InitFlyingAtomThetaDotScale(AtomCore* core, FlyingAtomData* atom_data) const
{
	atom_data->ThetaDotScale = PSysManager::PSysFloatRand(1.0f) + 0.5f;
}

float UR_Tornado::GetMeshThetaDot() const
{
	return TornadoData->Scale1 * MeshThetaDot;
}

float UR_Tornado::GetFlyingThetaDot(FlyingAtomData* atom_data, float height_fraction, float radial_offset) const
{
	ThetaBias = ThetaBias > 0.0f ? (ThetaBias < 1.0f ? ThetaBias : 1.0f) : 0.0f;
	return ((TopThetaDot - BaseThetaDot) * (float)pow(height_fraction, (float)log(ThetaBias) * OneOverLogHalf) +
	        BaseThetaDot) *
	       atom_data->ThetaDotScale * TornadoData->Scale1;
}

float UR_Tornado::GetRadiusAtHeight(float height_fraction) const
{
	height_fraction = boundf(0.0f, height_fraction, 1.0f);
	return ((TopRadius - BaseRadius) * (height_fraction * height_fraction) + BaseRadius) * TornadoData->Scale0;
}

LHPoint UR_Tornado::GetCentreAtHeight(float height_fraction) const
{
	LHPoint delta = TornadoData->Point3 - TornadoData->Point2;
	delta = delta * height_fraction;
	delta = delta + TornadoData->Point2;
	return delta;
}

float UR_Tornado::GetScaleAtHeight(float height_fraction) const
{
	height_fraction = boundf(0.0f, height_fraction, 1.0f);
	return ((TopScale - BaseScale) * (height_fraction * height_fraction) + BaseScale) * TornadoData->Scale0;
}

float UR_Tornado::GetHeightAccn(FlyingAtomData* atom_data, float height, float stiffness) const
{
	float target = (TornadoData->Point1.y - TornadoData->Point0.y) * atom_data->TargetHeight + TornadoData->Point0.y;
	return -((height - target) * stiffness);
}

void UR_Tornado::GetFlightPathPoint(float path_fraction, LHPoint* point) const
{
	const LHPoint& start = TornadoData->Point0;
	const LHPoint& end = TornadoData->Point1;
	path_fraction = boundf(0.0f, path_fraction, 1.0f);
	point->y = (end.y - start.y) * path_fraction + start.y;
	float bend = FunnelBendParameter;
	float curve;
	if (path_fraction < 0.5f)
	{
		curve = (float)pow(path_fraction * 2.0f, (float)log(1.0f - bend) * OneOverLogHalf) * 0.5f;
	}
	else
	{
		curve = 1.0f - (float)pow(2.0f - path_fraction * 2.0f, (float)log(1.0f - bend) * OneOverLogHalf) * 0.5f;
	}
	point->x = (end.x - start.x) * curve + start.x;
	point->z = (end.z - start.z) * curve + start.z;
	float angle = curve * WiggleCount * PI_F;
	float amplitude = TornadoData->Scale0 * WiggleAmplitude;
	point->x += (float)cos(angle) * amplitude;
	point->z += (float)sin(angle) * amplitude;
}

void UR_Tornado::UpdateBaseAndTopPoints() const
{
	TornadoData->Scale2 = 1.0f;
	TornadoData->Flag1 |= TornadoCollection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN);
	if (TornadoData->Flag1)
	{
		PSysManager* manager = TornadoCollection->Manager;
		float        closeDownTime = manager->Age - manager->CloseDownAge;
		float        fadeOut = FadeOutTime;
		TornadoData->Scale2 =
			closeDownTime >= 0.0f ? (closeDownTime <= fadeOut ? 1.0f - closeDownTime / fadeOut : 0.0f) : 1.0f;
	}
	float fadeIn = boundf(0.0f, TornadoCollection->GetAge() / FadeInTime, 1.0f);
	float scale = fadeIn < TornadoData->Scale2 ? fadeIn : TornadoData->Scale2;
	TornadoData->Alpha = (uint8_t)(boundf(0.0f, scale, 1.0f) * 255.0f);
	if (TornadoData->FirstUpdate)
	{
		TornadoData->Point1 = *TornadoCollection->Manager->GetOrigin();
		TornadoData->Point0 = TornadoData->Point1;
	}
	LHPoint oldPoint0 = TornadoData->Point0;
	LHPoint oldPoint1 = TornadoData->Point1;
	if (!(TornadoCollection->GetAge() < DelayBeforeMove))
	{
		TornadoData->Point1 = *TornadoCollection->GetCurrentParentPos();
	}
	TornadoData->Point0 = TornadoData->Point1;
	float t = TornadoCollection->GetAge() * TopMoveFreq;
	float n1 = Noise::VSNoise1To1(t);
	float n2 = Noise::VSNoise1To1(t * 1.3f);
	float n3 = Noise::VSNoise1To1(t + t);
	float n4 = Noise::VSNoise1To1(t * 2.6f);
	float amp = TornadoData->Scale0 * TopMoveAmp;
	TornadoData->Point0 += LHPoint((n1 + n3 * 0.5f) * amp, 0.0f, (n2 + n4 * 0.5f) * amp);
	LH3DMapCoords coords(TornadoData->Point0.x, TornadoData->Point0.z);
	TornadoData->Point0.y = LH3DIsland::GetAltitude(coords);
	TornadoCollection->Manager->SetOrigin(TornadoData->Point0);
	TornadoData->Point1.y = TornadoData->Scale0 * TopHeight + TornadoData->Point0.y;
	if (TornadoData->FirstUpdate == true)
	{
		TornadoData->Point2 = LHPoint(0.0f, 0.0f, 0.0f);
		TornadoData->Point3 = LHPoint(0.0f, 0.0f, 0.0f);
	}
	else
	{
		TornadoData->Point2 = (TornadoData->Point0 - oldPoint0) * PSysManager::OneOverTimeStep;
		TornadoData->Point3 = (TornadoData->Point1 - oldPoint1) * PSysManager::OneOverTimeStep;
	}
	if (!TornadoData->Flag1)
	{
		SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, TornadoData->Point0, TornadoData->Point2);
		TornadoCollection->Manager->SpellEvent(info);
	}
}

void UR_Tornado::InitMeshAtoms(AtomCollection* collection) const {}

void UR_Tornado::UpdateMeshAtoms(AtomCollection* collection) const
{
	if (TornadoData->FirstUpdate)
	{
		InitMeshAtoms(collection);
	}
	collection->Alpha = TornadoData->Alpha;
	float thetaDot = GetMeshThetaDot();
	long  index = 0;
	for (AtomCore* core = collection->Atoms.Head(); core != NULL; core = core->Next)
	{
		core->RotationMatrix.PostRotateY((index * 0.13f + 1.0f) * PSysManager::TimeStep * thetaDot);
		core->LocalPos = TornadoData->Point0;
		core->Scale = TornadoData->Scale0;
		index++;
	}
}

bool UR_Tornado::ModifyAtomCollection(AtomCollection* collection) const
{
	TornadoCollection = collection;
	collection->GetModifierData(this, TornadoData);
	TornadoData->Scale0 = TornadoScaleFloatProvider != NULL ? TornadoScaleFloatProvider->GetValue() : 1.0f;
	TornadoData->Scale1 = 1.0f;
	UpdateBaseAndTopPoints();
	if (TornadoData->FirstUpdate == true)
	{
		if (PCreator == NULL)
		{
			return false;
		}
		AtomCore*     core = AtomCore::Create();
		GJArray<long> groups;
		groups.SetSize(3);
		groups.Data[0] = GroupFlying;
		groups.Data[1] = GroupDebris;
		groups.Data[2] = GroupMesh;
		collection->InitNewAtom(core, groups);
		core->Particle = PCreator->CreateParticle(core);
		core->StartSound(SoundTornado);
		core->LocalPos = TornadoData->Point0;
	}
	if (collection->ParentAtom != NULL)
	{
		collection->ParentAtom->LocalPos = TornadoData->Point0;
	}
	AtomCore* firstAtom = collection->Atoms.Head();
	if (firstAtom != NULL)
	{
		firstAtom->LocalPos = TornadoData->Point0;
		for (AtomCollection* sub = firstAtom->SubCollections.Head(); sub != NULL; sub = sub->Next)
		{
			if (sub->Group == GroupFlying)
			{
				UpdateFlyingAtoms(sub);
			}
			else if (sub->Group == GroupMesh)
			{
				UpdateMeshAtoms(sub);
			}
			else if (sub->Group == GroupDebris)
			{
				UpdateDebrisAtoms(sub);
			}
		}
	}
	TornadoData->FirstUpdate = false;
	return true;
}

UR_CloudMoverNew::UR_CloudMoverNew(PersistentOwner* owner) : UpdateRule(owner)
{
	DelayBeforeMove = 0.0f;
	WindDamping = 0.06f;
	WindMagnification = 60.0f;
}

UR_VortexAttract::UR_VortexAttract(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	RadialSpeed = 1.0f;
	ThetaSpeed = 1.0f;
	DeletionRadius = 4.0f;
	MinRadius = 3.0f;
	BlendTime = 8.0f;
	BlendTimeVel = 1.0f;
	YParam_YOffset = -80.0f;
	YParam_RZeroHeight = 10.0f;
	field_0x4c = 0x40000000;
}

UR_Tornado::UR_Tornado(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	SpriteCreator = NULL;
	DebrisSpriteCreator = NULL;
	PretendObjectCreatorSmall = NULL;
	PretendObjectCreatorMedium = NULL;
	PretendObjectCreatorLarge = NULL;
	FadeOutTime = 10.0f;
	FadeInTime = 4.0f;
	TopHeight = 100.0f;
	WiggleCount = 5;
	WiggleAmplitude = 10.0f;
	BaseRadius = 3.0f;
	TopRadius = 50.0f;
	BaseScale = 1.0f;
	TopScale = 10.0f;
	BaseThetaDot = 15.0f;
	TopThetaDot = 2.0f;
	MeshThetaDot = 2.0f;
	ThetaBias = 0.5f;
	FunnelBendParameter = 0.5f;
	K1_Accn = 0.1f;
	MaxSearchDistance = 250.0f;
	MaxSearchDistanceWhenNoTargets = 100.0f;
	TornadoScaleFloatProvider = NULL;
	LocalSearchDistance = 10.0f;
	PauseBeforeAffectsGameObjects = 10.0f;
	UseTornadoStrength = true;
	NumAtomsToCreate = 100;
	GroupToMoveToOnCloseDown = -1;
	GroupToMoveToOnceDone = -1;
	ShowVelocityField = true;
	ScaleWhipUp = 1.0f;
	field_0x60 = 0x3dcccccd;
	field_0x5c = 0x3e99999a;
	TopMoveAmp = 40.0f;
	TopMoveFreq = 0.2f;
	DelayBeforeMove = 5.0f;
	Damping = 0.1f;
	DebrisSpeed = 10.0f;
	DebrisEmitRate = 2.0f;
	DebrisRadius = 10.0f;
	DebrisHeight = 10.0f;
	DebrisSpreadAngle = 1.0367256f;
	ResourceAmountRemoveMin = 150.0f;
	ResourceAmountRemoveMax = 650.0f;
	PretendSpeed = 10.0f;
	PretendEmitRate = 2.0f;
	PretendRadius = 10.0f;
	PretendHeight = 10.0f;
	PretendGravity = 10.0f;
	PretendSpreadAngle = 1.0367256f;
	PretendBlendTime = 4.0f;
	GroupFlying = -1;
	GroupDebris = -1;
	GroupMesh = -1;
}

UR_CloudGather::UR_CloudGather(PersistentOwner* owner) : AtomCreateRule(owner)
{
	MaxRadius = 100.0f;
	NumAtoms = 20;
	MaxAngularSpeed = 0.3f;
	TimeToForm = 10.0f;
	FracToMaxSize = 0.5f;
	MaxColor = 255;
	MinColor = 50;
	MaxScaleFactor = 1.0f;
	MinAlpha = 100;
	MaxAlpha = 100;
	SpecLife = 0.2f;
	LightningLife = 0.5f;
	LightningDelay = 4.0f;
	SwitchLife = 0.5f;
	LightningGroup = -1;
	CloudRatioMaxCollection = 2.0f;
	CollectionRadiusInitialScale = 3.0f;
	MaxCloudRatio = 5.0f;
	MinCloudRatio = 1.0f;
	TornadoGroup = 10;
	MaxRadiusSmallSound = 25.0f;
	MaxRadiusMediumSound = 50.0f;
	WindMaxSpeed = 100.0f;
	WindMinSpeed = 40.0f;
	MagnitudeForWindMaxSpeed = 100.0f;
	MagnitudeForWindMinSpeed = 20.0f;
	RadiusFloatProvider = ScaleFloatProvider = CloudHeight = NULL;
	MinScaleFactor = 0.0f;
	CreateAllAtOnce = false;
	HeightVaryAmount = 0.0f;
}

void UR_CloudGather::CollectionData::KillStorm()
{
	if (Storm != NULL)
	{
		LH3DStorm::KillStorm(Storm);
		Storm = NULL;
	}
}

UR_CloudGather::CollectionData::~CollectionData()
{
	if (LightningCollection != NULL && LightningDetached)
	{
		delete LightningCollection;
		LightningCollection = NULL;
		LightningDetached = false;
	}
	KillStorm();
}

UR_StormCast::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}

UR_StormCast::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Theta(0.0f), ThetaDotScale(0.0f), RadiusScale(0.0f)
{
}
