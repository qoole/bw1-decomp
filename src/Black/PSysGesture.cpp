#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For class UR_GesturingRecognised */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "AnimatedGesture.h"                        /* For class AnimatedGesture */
#include <Lionhead/LH3DLib/development/LHRegionF.h> /* For struct LHRegionF */

LHRegionF UR_GesturingRecognised::TransformedRegion;

ZR_ChainGesture::ZR_ChainGesture(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	DieAge = 1.0f;
	MinEmitDist = 0.0f;
	AdjustInitialScale = NULL;
	PredictNextPosition = true;
	DrawOnFirstUpdate = true;
	InTestMode = false;
}

UR_GesturingRecognised::UR_GesturingRecognised(PersistentOwner* owner) : AtomCreateRule(owner)
{
	SparkleGroup = -1;
	LightSheetHeightScale = 1.0f;
	TimeToIdeal = 8.0f;
	HeightOffset = 0.0f;
	GoToIdeal = true;
	InterpGain = 0.5f;
	DieAge = 3.0f;
	LightSheetDieAge = 2.0f;
	DoTransition = false;
	NumAtoms = 20;
	SpriteCreator = NULL;
	MaxAlpha = 100.0f;
	WiggleFreq = 1.0f;
	WiggleMag = 0.1f;
	WiggleSpeed = 0.1f;
	WigglePhaseSpeed = 1.0f;
	WiggleMagY = 0.1f;
	DispersalTime = 3.0f;
	ExplodePause = 0.2f;
	ExplodeFactor = 10.0f;
	CollectionAlphaPulse = 255;
	CollectionAlphaInit = 50;
	ShrinkTimeAfterDispersal = 2.0f;
	HandPulseDuration = 0.5f;
	field_0x80 = 0;
	field_0x84 = 50;
	field_0x88 = 255;
}

AnimatedGesture::AnimatedGesture()
{
	Points = NULL;
	NumPoints = 0;
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxY = 1.0f;
	MaxX = 1.0f;
	MinY = 0.0f;
	MinX = 0.0f;
}

float AnimatedGestures::RelativeTotalDistance(GESTURE_TYPE type)
{
	return GetGesture(type)->GetTotalDistance() / GetGesture(GESTURE_TYPE_CIRCLE)->GetTotalDistance();
}

void AnimatedGesture::FitRegion(LHRegionF* region)
{
	float centreX = (region->start.X() + region->end.X()) * 0.5f;
	float halfWidth = (region->end.X() - region->start.X()) * 0.5f;
	float centreY = (region->start.Y() + region->end.Y()) * 0.5f;
	float scaleY = (region->end.Y() - region->start.Y()) * 0.5f / (MaxY - MinY);
	float scaleX = halfWidth / (MaxX - MinX);
	region->start.Set(centreX - scaleX, centreY - scaleY);
	region->end.Set(centreX + scaleX, centreY + scaleY);
}

void AnimatedGesture::GetPointAtFrac(float frac, LHPoint* point)
{
	if (frac < 0.0f || frac > 1.0f)
	{
		if (frac <= 0.0f)
		{
			frac = 0.0f;
		}
		else if (frac >= 1.0f)
		{
			*point = Points[NumPoints - 1];
			return;
		}
	}
	else if (frac == 1.0f)
	{
		*point = Points[NumPoints - 1];
		return;
	}
	float scaled = ((float)NumPoints - 1.0f) * frac;
	long  index = (long)scaled;
	float blend = scaled - (float)index;
	*point = Points[index] + (Points[index + 1] - Points[index]) * blend;
}

void AnimatedGesture::GetPoint(long index, LHPoint* point)
{
	*point = Points[index];
}

float AnimatedGesture::GetTotalDistance()
{
	return TotalDistance;
}

long AnimatedGesture::GetNumPoints()
{
	return NumPoints;
}

static AnimatedGesture* Gestures[GESTURE_TYPE_LAST];

AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(2039) AnimatedGesture;
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}
