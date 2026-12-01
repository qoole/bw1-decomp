class LHPoint;

#include "Stream.h"
#include "StreamPoint.h"
#include "Waterfall.h"

#include <malloc.h> /* For malloc */
#include <math.h>   /* For sqrt */
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h> /* For struct LH3DJustFootPrint */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For LH3DMath::GetYAngle */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "Game.h"       /* For class GGame */
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"  /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "ObjectInfo.h" /* For class GObjectInfo */
#include "Script.h"     /* For SCRIPT_FEATURE_COMMANDS_CREATE_STREAM */
#include "Setup.h"      /* For GSetup::WriteToFile */
#include "Utils.h"      /* For GUtils::GetDistance */

static int StreamsSaved;

// BW1W120 007341e0
void CreateRiver(LHPoint* points, int count);

GStream::GStream(unsigned long id)
{
	ID = id;
	GGame::g_game->GameLists.streams.AddToFirst(this);
}

void GStream::ToBeDeleted(bool32_t delete_now)
{
	Points.DeleteEach();
	GGame::g_game->GameLists.streams.Remove(this);
	GameThing::ToBeDeleted(delete_now);
}

void GStream::AddPoint(LHPoint point)
{
	GStreamPoint* streamPoint = NEW(45) GStreamPoint(point);
	Points.AddToLast(streamPoint);
}

void GStream::CreateRiverFromPoints()
{
	CallVirtualFunctionsForCreation(*(MapCoords*)NULL);
}

void GStream::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	uint32_t count = 0;
	for (GStreamPoint* counted = Points.Get(); counted != NULL; counted = counted->next)
	{
		count++;
	}
	NumSegments = count - 1;
	LHPoint* points = (LHPoint*)malloc(count * sizeof(LHPoint));
	LHPoint* out = points;
	for (GStreamPoint* point = Points.Get(); point != NULL; point = point->next)
	{
		*out = point->Point;
		out++;
	}
	CreateRiver(points, count);
}

GStream* GStream::FindNearestPosTo(MapCoords& pos, MapCoords& nearest_pos, float max_distance)
{
	GStream* nearest = NULL;
	LHPoint  here;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, here);
	FOREACH_LH_LIST_HEAD(GStream, stream, GGame::g_game->GameLists.streams)
	{
		for (GStreamPoint* point = stream->Points.Get(); point != NULL; point = point->next)
		{
			float distance = GUtils::GetDistance(point->Point, here);
			if (distance < max_distance)
			{
				nearest_pos.SetWholeX(
					(long)(point->Point.x / (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)));
				nearest_pos.SetWholeZ(
					(long)(point->Point.z / (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)));
				nearest_pos.SetAltitude(point->Point.y - LH3DIsland::GetAltitude(point->Point));
				max_distance = distance;
				nearest = stream;
			}
		}
	}
	if (nearest != NULL)
	{
		return nearest;
	}
	return NULL;
}

bool32_t GStream::SaveAll(LHOSFile& file)
{
	StreamsSaved = 0;
	FOREACH_LH_LIST_HEAD(GStream, stream, GGame::g_game->GameLists.streams)
	{
		stream->SaveObject(file, *(MapCoords*)NULL);
	}
	return true;
}

void GStream::CreateAll()
{
	FOREACH_LH_LIST_HEAD(GStream, stream, GGame::g_game->GameLists.streams)
	{
		stream->CreateRiverFromPoints();
	}
}

uint32_t GStream::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[100];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM), StreamsSaved);
		GSetup::WriteToFile(this, file, text, strlen(text));
		for (GStreamPoint* point = Points.Get(); point != NULL; point = point->next)
		{
			MapCoords pointCoords(point->Point);
			MapCoords relative = (&coords != NULL) ? (pointCoords - coords) : pointCoords;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM_POINT), StreamsSaved,
			        relative.ConvertToText(coordText));
			GSetup::WriteToFile(this, file, text, strlen(text));
		}
		StreamsSaved++;
	}
	return saved;
}

GWaterfall::GWaterfall(const MapCoords& coords) : Object(coords, &GObjectInfo::Definitions[OBJECT_TYPE_DUMMY]) {}

GWaterfall::~GWaterfall() {}

void GWaterfall::ToBeDeleted(int delete_now) {}

GWaterfall* GWaterfall::Create(const MapCoords& coords)
{
	return NEW(298) GWaterfall(coords);
}

void GWaterfall::CallVirtualFunctionsForCreation(const MapCoords&) {}

bool32_t GWaterfall::SaveAll(LHOSFile& file)
{
	return true;
}

uint32_t GWaterfall::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 1;
}

void CreateRiver(LHPoint* points, int count)
{
	static LH3DObject* object = LH3DObject::Create(LH3DObject::ObjectType(0));
	static LH3DMesh*   mesh = LH3DMesh::CreateFromHD("data\\river.l3d", 0);
	static LH3DMesh*   mesh2 = LH3DMesh::CreateFromHD("data\\river2.l3d", 0);
	for (int i = 0; i < count - 1; i++)
	{
		LHPoint* from = &points[i];
		LHPoint* to = &points[i + 1];
		float    angle = LH3DMath::GetYAngle(from, to);
		LHPoint  delta(to);
		LHPoint  start(from);
		delta.Sub(start);
		object->SetMesh(mesh, NULL, NULL);
		object->SetPosition(*from, angle, 1.0f);
		*(LHPoint*)&object->matrix *= delta.GetNorme() / RIVER_MESH_LENGTH;
		LH3DJustFootPrint* footprint = LH3DJustFootPrint::Create(object);
		if (footprint != NULL)
		{
			footprint->UseAlpha = true;
		}
		object->SetMesh(mesh2, NULL, NULL);
		LH3DJustFootPrint::Create(object);
	}
}

bool32_t GStream::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		if (GameOSFile::WriteEnabled)
		{
			int      written = 0;
			uint32_t count = Points.count;
			file.WriteIt(Points.count);
			for (GStreamPoint* point = NULL; (point = Points.GetNext(point)) != NULL;)
			{
				if (++written > (int)count)
				{
					GameOSFile::WriteEnabled = false;
				}
				if (!GameOSFile::WriteEnabled)
				{
					break;
				}
				file.WriteIt(*point);
			}
			WRITE_IT(file, ID);
			WRITE_IT(file, NumSegments);
		}
		return true;
	}
	return false;
}

bool32_t GStream::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadListElements(Points);
		file.ReadIt(ID);
		file.ReadIt(NumSegments);
		return true;
	}
	return false;
}

void GStream::ResolveLoad()
{
	CallVirtualFunctionsForCreation(*(MapCoords*)NULL);
}

bool32_t GWaterfall::Save(GameOSFile& file)
{
	return true;
}

bool32_t GWaterfall::Load(GameOSFile& file)
{
	return true;
}
