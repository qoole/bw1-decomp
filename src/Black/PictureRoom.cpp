#include "PictureRoom.h"

#include <Lionhead/LH3DLib/development/LH3DColor.h>         /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "alexmfc.h"             /* For NeedsBiggerText */
#include "ChallengeRoomCamera.h" /* For struct ChallengeRoomCamera */
#include "Temple.h"              /* For struct Temple */

bool32_t      PictureRoomBase::HiResPictureShown;
LH3DMaterial* PictureRoomBase::HiResMaterial;
LH3DTexture*  PictureRoomBase::HiResTexture;
LH3DTexture*  PictureRoomBase::PictureTextures[PICTURE_ROOM_NUM_PICTURES];
LH3DMaterial* PictureRoomBase::PictureMaterials[PICTURE_ROOM_NUM_PICTURES];
int           PictureRoomBase::HiResPicture = PICTURE_ROOM_NO_PICTURE;

int PictureRoomBase::GetTextSize()
{
	return NeedsBiggerText() ? PICTURE_ROOM_TEXT_SIZE_LARGE_GLYPHS : PICTURE_ROOM_TEXT_SIZE;
}

PictureRoomBase::PictureRoomBase(const char* name) : TempleRoom(name)
{
	ClearPictures();
	DomeMesh = NULL;
	DomeObject = NULL;
	ExtraMesh = NULL;
	ExtraObject = NULL;
	FloorMeshName = NULL;
	CameraZoomMin = 9.0f;
	CameraZoomMax = 80.0f;
	CameraPoints[0].Set(0.0f, -7.0f, 8.0f);
	CameraPoints[2].Set(0.0f, 6.0f, -4.0f);
	CameraPoints[1].Set(0.0f, 7.0f, 10.0f);
	CameraPoints[3].Set(0.0f, -6.0f, -4.0f);
	CameraFlag = false;
}

bool32_t PictureRoomBase::IsAvailable()
{
	return true;
}

PictureRoomBase::~PictureRoomBase() {}

void PictureRoomBase::Draw()
{
	if (FloorMeshName != NULL)
	{
		if (LH3DLevelOfDetail::g_citadellod.Reflections && LH3DLevelOfDetail::g_citadellod.Lightmaps)
		{
			inner_room->Draw(true, ControlDrawData, NumControls);
			DrawAdditional(true);
			inner_room->DrawGlow(true);
			inner_room->DrawFloor(PICTURE_ROOM_REFLECTIVE_FLOOR_ALPHA);
		}
		else
		{
			inner_room->DrawFloor(0xff);
		}
	}
	DomeObject->SetNeedClipping(true);
	DomeObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
	DomeObject->Draw();
	if (ExtraObject != NULL)
	{
		ExtraObject->SetNeedClipping(true);
		ExtraObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		ExtraObject->Draw();
	}
	TempleRoom::Draw();
}

void PictureRoomBase::CloseEngine()
{
	if (EngineInitialised)
	{
		TempleRoom::CloseEngine();
		if (DomeMesh != NULL)
			DomeMesh->Release();
		if (DomeObject != NULL)
			DomeObject->Release();
		if (ExtraMesh != NULL)
			ExtraMesh->Release();
		if (ExtraObject != NULL)
			ExtraObject->Release();
	}
}

void PictureRoomBase::InitEngine()
{
	TempleRoom::InitEngine(MeshName, FloorMeshName, LightsName, CameraName);
	inner_room->Position = RoomPosition;
	inner_room->field_0xc = 37.0f;
	DomeMesh = LH3DMesh::CreateFromHD(DomeMeshName, false);
	DomeObject = LH3DObject::Create(LH3DObject::STATIC);
	DomeObject->SetMesh(DomeMesh, NULL, NULL);
	DomeObject->SetDynamicLighting(true);
	DomeObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
	DomeObject->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	if (ExtraMeshName != NULL)
	{
		ExtraMesh = LH3DMesh::CreateFromHD(ExtraMeshName, false);
		ExtraObject = LH3DObject::Create(LH3DObject::STATIC);
		ExtraObject->SetMesh(ExtraMesh, NULL, NULL);
		ExtraObject->SetDynamicLighting(true);
		ExtraObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
		ExtraObject->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	}
	else
	{
		ExtraMesh = NULL;
		ExtraObject = NULL;
	}
	camera->Close();
	delete camera;
	camera = NEW(165) ChallengeRoomCamera;
	camera->Init(CameraName);
	((ChallengeRoomCamera*)camera)->RoomType = RoomType;
	((ChallengeRoomCamera*)camera)->ZoomMin = CameraZoomMin;
	((ChallengeRoomCamera*)camera)->ZoomMax = CameraZoomMax;
	((ChallengeRoomCamera*)camera)->CameraPoints[0] = CameraPoints[0];
	((ChallengeRoomCamera*)camera)->CameraPoints[1] = CameraPoints[1];
	((ChallengeRoomCamera*)camera)->CameraPoints[2] = CameraPoints[2];
	((ChallengeRoomCamera*)camera)->CameraPoints[3] = CameraPoints[3];
	((ChallengeRoomCamera*)camera)->CameraFlag = CameraFlag;
	DestroyHiResPicture();
	HiResPicture = PICTURE_ROOM_NO_PICTURE;
}

void PictureRoomBase::Update()
{
	TempleRoom::Update();
}

bool32_t PictureRoomBase::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	TempleRoom::UpdateMouse(coord, message);
	return true;
}

uint32_t PictureRoomBase::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return TempleRoom::UpdateKeyboard(key, modifiers);
}

void PictureRoomBase::DestroyHiResPicture()
{
	if (HiResTexture != NULL)
	{
		HiResTexture->Release();
		HiResTexture = NULL;
	}
	if (HiResMaterial != NULL)
	{
		HiResMaterial->texture = NULL;
		HiResMaterial = NULL;
	}
}

void PictureRoomBase::ClearPictures()
{
	HiResTexture = NULL;
	HiResMaterial = NULL;
	for (int i = 0; i < PICTURE_ROOM_NUM_PICTURES; i++)
	{
		PictureMaterials[i] = NULL;
		PictureTextures[i] = NULL;
	}
	HiResPicture = PICTURE_ROOM_NO_PICTURE;
	HiResPictureShown = false;
}
