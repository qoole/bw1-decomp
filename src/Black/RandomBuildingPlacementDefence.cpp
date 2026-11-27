#include "RandomBuildingPlacementDefence.h"
#include <math.h> /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For class LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DPolygonIsland.h> /* For class LH3DPolygonIsland */
#include <Lionhead/LH3DLib/development/LHPoint.h>           /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "GameThingWithPos.h"  /* For class GameThingWithPos */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "ColourConstants.h"   /* For White */
#include "Landscape.h"         /* For class GLandscape */
#include "Rand.h"              /* For GAME_FLOAT_RAND */

LHLinkedList<PlacementDefence*> PlacementDefence::Defences;

void PlacementDefence::ProcessAll()
{
	for (PlacementDefence* defence = Defences.GetHead(); defence != NULL; defence = Defences.FindNext(defence))
	{
		defence->Process();
	}
}

void PlacementDefence::Create(GameThingWithPos* centre, float radius)
{
	PlacementDefence* defence = NEW(24) PlacementDefence;

	defence->Altitude = LH3DIsland::GetHeightAsFloat(centre->Pos.MapX(), centre->Pos.MapZ());

	MapCoords pos;

	defence->Radius = radius;
	defence->Centre = centre;
	Defences.AddToEnd(defence);
	if (defence->Altitude < 24.0f)
	{
		defence->Type = PLACEMENT_DEFENCE_TYPE_SINGLE_RING;
	}
	else
	{
		defence->Type = PLACEMENT_DEFENCE_TYPE_DOUBLE_RING;
	}
	if (defence->Altitude > 90.0f)
	{
		float angle = GAME_FLOAT_RAND(39, TWO_PI);
		for (float distance = 300.0f; distance > 250.0f; distance -= 1.0f)
		{
			for (float swept = 0.0f; swept < TWO_PI; swept += PI_F / 20.0f, angle += PI_F / 20.0f)
			{
				LHPoint point;

				GetRadialPos(pos, centre->Pos, angle, distance);
				GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
				if (LH3DIsland::GetAltitude(point) < 30.0f)
				{
					float length = radius * 0.6f;

					defence->WallStart = pos;
					GetRadialPos(pos, centre->Pos, angle, length);
					defence->WallEnd = pos;
					defence->PlaceWall();
					return;
				}
			}
		}
	}
}

void PlacementDefence::Process()
{
	switch (Type)
	{
	case PLACEMENT_DEFENCE_TYPE_DOUBLE_RING:
		PlaceRing(true);
	case PLACEMENT_DEFENCE_TYPE_SINGLE_RING:
		PlaceRing(false);
	case PLACEMENT_DEFENCE_TYPE_WALL:
		PlaceWall();
		break;
	}
}

void PlacementDefence::PlaceRing(bool32_t outer)
{
	LHLinkedList<LHPoint*> points;
	MapCoords              pos;
	int                    step = 0;
	float                  altitude = LH3DIsland::GetAltitude(Centre->Pos);
	int                    radius = (int)(Radius + 0.5f);
	int                    limit = (int)LH3DPolygonIsland::me->CirclePoints[radius].count / 4;
	int                    quarter = limit;

	limit += limit / -5;

	for (LHLinkedNode<LH3DPolygonIsland::SPoint*>* node = LH3DPolygonIsland::me->CirclePoints[radius].GetStart();
	     node != NULL; node = node->next.Get())
	{
		step++;
		if (step < limit)
		{
			LH3DPolygonIsland::SPoint* offset = node->payload;
			LHPoint                    point;

			pos.SetMapX(offset->Y);
			pos.SetMapZ(offset->X);
			GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
			if (fabs(LH3DIsland::GetAltitude(point) - altitude) < 10.0)
			{
				points.AddToEnd(NEW(109) LHPoint(point));
			}
		}
		else if (step == quarter)
		{
			step = 0;
		}
	}
	points.DeleteAll();
}

void PlacementDefence::PlaceWall()
{
	LH3DIsland::GetAltitude(WallStart);
	LH3DIsland::GetAltitude(WallEnd);
}
