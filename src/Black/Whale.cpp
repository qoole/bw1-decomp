#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include "GameTimeConstants.h"
#include "Whale.h"

#include <Lionhead/LH3DLib/development/ExtraBone.h>  /* For struct ExtraBone */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For UpdateClippingPlane */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For LH3DMath::GetYAngle */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPlane.h>    /* For struct LHPlane */
#include <Lionhead/LH3DLib/development/Water.h>      /* For class GWater */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Game.h"         /* For class GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "Landscape.h"    /* For GLandscape::ConvertMapCoordToLandscapePoint */

static int SprayTime = 0;

Whale::Whale(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	field_0x68 = 0;
	YAngle = y_angle;
	GGame::g_game->GameLists.whales.AddToFirst(this);
}

void Whale::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(false);
}

Whale* Whale::Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
{
	Whale* whale = NEW(42) Whale(coords, info, parent, y_angle, scale);
	if (whale != NULL)
	{
		whale->CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
	}
	return whale;
}

void Whale::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	SetScale(GetScale() * 2.0f);
	InitialiseIsFixedForMapList();
	Game3dObject = (Game3DObject*)LH3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_SHARK_BONED), NULL, NULL);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), WHALE_SCALE);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_SHARK_BONED_SWIM));
	field_0x68 = 0;
	YAngle = 0.0f;
}

void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

inline void Whale::AdvanceAnimation(long time_inc)
{
	long            time = Game3dObject->GetCurrentCycleTime();
	const LH3DAnim* anim = Game3dObject->GetCurrentAnim();
	if (anim->IsCyclic())
	{
		time = (time + time_inc) % anim->Duration;
	}
	else
	{
		time = min(anim->Duration - 1, time + time_inc);
	}
	Game3dObject->SetCurrentCycleTime(time);
}

void Whale::PreDraw()
{
	AdvanceAnimation(LH3DTech::g_game_time_inc);

	LHPoint pos;
	float   yAngle;
	if (coords == Pos)
	{
		yAngle = YAngle;
	}
	else
	{
		pos.Set(Pos.MetersX() - coords.MetersX(), 0.0f, Pos.MetersZ() - coords.MetersZ());
		yAngle = LH3DMath::GetYAngle(&pos);
	}

	LHPoint newPos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, newPos);
	float   t = GGame::g_game->TurnFraction;
	float   s = 1.0f - t;
	LHPoint drawPos = pos * s + newPos * t;
	((LH3DObject*)Game3dObject)->SetPosition(drawPos, yAngle, GetScale());
	YAngle = yAngle;

	LHPlane plane;
	plane.Normal.Set(0.0f, -1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	Game3DObject* object = Game3dObject;
	object->SetColorSpecular(WHALE_UNDERWATER_COLOUR, 0);
	object->DrawCutByPlane();

	ExtraBone* bones = (ExtraBone*)object->GetMesh()->GetEBoneData();
	LHMatrix   blowhole = LH3DMesh::g_current_list_matrix[bones->BoneIndex[0]];
	blowhole.PreMultiply(bones->Matrix[0]);
	pos.Set(blowhole.GetPos());
	Spray(&LHPoint(pos));

	plane.Normal.Set(0.0f, 1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
}

void Whale::PreDrawAll()
{
	FOREACH_LH_LIST_HEAD(Whale, whale, GGame::g_game->GameLists.whales)
	{
		whale->PreDraw();
	}
}

void Whale::ProcessAll()
{
	FOREACH_LH_LIST_HEAD(Whale, whale, GGame::g_game->GameLists.whales)
	{
		whale->Process();
	}
}

void Whale::Spray(LHPoint* pos)
{
	if (SprayTime > WHALE_SPRAY_PERIOD)
	{
		SprayTime %= WHALE_SPRAY_PERIOD;
		LHPoint point;
		point.x = pos->x;
		point.y = 0.0f;
		point.z = pos->z;
		float angle = YAngle;
		for (uint32_t i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.Set(point);
				GWater::g_circle[i].Growth = WHALE_SPRAY_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = WHALE_SPRAY_SIZE;
				GWater::g_circle[i].Aspect = WHALE_SPRAY_ASPECT;
				GWater::g_circle[i].Frame = WHALE_SPRAY_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = WHALE_SPRAY_COLOUR;
				GWater::g_circle[i].AgeSpeed = WHALE_SPRAY_AGE_SPEED;
				GWater::g_count_activated_circle++;
				break;
			}
		}
	}
	SprayTime += GGame::g_game->RenderTimeInc;
}

uint32_t Whale::Process()
{
	coords = Pos;
	return 1;
}

bool32_t Whale::Save(GameOSFile& file)
{
	return MobileObject::Save(file) != false;
}

bool32_t Whale::Load(GameOSFile& file)
{
	return MobileObject::Load(file) != false;
}

void Whale::ResolveLoad()
{
	Object::ResolveLoad();
}
