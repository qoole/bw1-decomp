#include "GameTimeConstants.h"

#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include "GameOSFile.h"    /* For class GameOSFile */
#include "PSysAtomCore.h"  /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"   /* For class PSysManager */
#include "PSysModifiers.h" /* For class BaseCollectionModifierData */
#include "PSysRules.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

#include "GJUtils.h"  /* For GJUtils::Linterp */
#include "GJVnoise.h" /* For Noise::VSNoise1To1 */

static bool32_t NoiseWiggle = true;
static bool32_t TaperWiggle = true;

UR_SimpleBeam::UR_SimpleBeam(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	BeamGroup = -1;
	RandomFrac = 0.1f;
	field_0x30 = -1;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
}

UR_Plasma::UR_Plasma(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	ScaleTangents = 1.0f;
	BeamGroup = -1;
	RandomFrac = 0.1f;
	field_0x3c = -1;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	MaxAlpha = 255;
	ChainCreator = NULL;
	RandomTangents = 0.2f;
	JointsPerArc = 19;
}

void UR_SimpleBeam::ModifiySubCollection(AtomCollection* collection, AtomData* atom_data) const
{
	float              length = (atom_data->TargetPos - atom_data->StartPos).GetNormSq();
	SubCollectionData* data;
	collection->GetModifierData(this, data);
	data->Spline.SetSize(NumSplinePoints);
	float step = 1.0f / ((float)NumSplinePoints - 1.0f);
	for (long i = 0; i < NumSplinePoints; i++)
	{
		float   t = (float)i * step;
		LHPoint pos;
		GJUtils::Linterp(atom_data->StartPos, atom_data->TargetPos, t, &pos);
		if (i != 0 && i != NumSplinePoints - 1)
		{
			float taper = 1.0f;
			if (TaperWiggle)
			{
				float u = t * 2.0f - 1.0f;
				taper = 1.0f - u * u;
			}
			if (!NoiseWiggle)
			{
				pos.x += (PSysManager::PSysFloatRand(RandomFrac * 2.0f) - RandomFrac) * taper * length;
				pos.z += (PSysManager::PSysFloatRand(RandomFrac * 2.0f) - RandomFrac) * taper * length;
			}
			else
			{
				float phase = collection->GetAge() * WiggleSpeed + t * WiggleFreq + data->Index;
				pos.x += Noise::VSNoise1To1(phase) * RandomFrac * taper;
				phase = collection->GetAge() * WiggleSpeed * 0.7f + t * WiggleFreq + data->Index;
				pos.z += Noise::VSNoise1To1(phase) * RandomFrac * taper;
				phase = collection->GetAge() * WiggleSpeed * 1.3f + t * WiggleFreq + data->Index;
				pos.y += (Noise::VSNoise1To1(phase) + 1.0f) * RandomFrac * taper * 0.5f;
			}
			float altitude = LH3DIsland::GetAltitude(pos);
			if (pos.y - altitude < MinHeight)
			{
				pos.y = altitude + MinHeight;
			}
		}
		data->Spline.SetSP(i, t, pos);
	}
	data->Spline.Comp();

	float magnitude = collection->Manager->Magnitude;
	long  index = 0;
	float scaleMin = magnitude * ForkScaleMin;
	float scaleMax = magnitude * ForkScaleMax;
	float atomStep = 1.0f / ((float)collection->Atoms.GetCount() - 1.0f);
	for (GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms); !it.IsFinished(); it++)
	{
		float   t = (float)index * atomStep;
		LHPoint pos;
		data->Spline.EvalAtT(t, &pos);
		it->SetLocalPos(pos);
		float u = t * 2.0f - 1.0f;
		index++;
		it->SetScale((1.0f - u * u) * (scaleMax - scaleMin) + scaleMin);
	}
}
