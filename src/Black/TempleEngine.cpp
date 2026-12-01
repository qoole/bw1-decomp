#include "InnerCamera.h"
#include "MiniMap.h"
#include "TempleRoom.h"

#include <math.h>   /* For cos, sin */
#include <string.h> /* For memset */

#include <chlasm/AudioSFX.h> /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/LHSample.h>

#include <Lionhead/LH3DLib/development/LH3DLine.h>     /* For struct LH3DLine */
#include <Lionhead/LH3DLib/development/LH3DMath.h>     /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DCamera.h>   /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>   /* For struct LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMem.h>      /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>     /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>  /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>           /* For LHFileLength */
#include <Lionhead/LH3DLib/development/LH3DObject.h>   /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LHMatrix.h>     /* For struct LHMatrix */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include "Audio.h"  /* For class GAudio */
#include "Global.h" /* For struct GGlobal */
#include "Temple.h" /* For struct Temple */

#define NUM_DOORS 32

// BW1W120 00794ae0
void DrawCircleXZ(const LHPoint& centre, float radius, float height, LH3DColor* colour);
// BW1W120 00794b90
void DrawCircleXY(const LHPoint& centre, float radius, float depth, LH3DColor* colour);
// BW1W120 00794c40
void DrawCircleYZ(const LHPoint& centre, float radius, float offset, LH3DColor* colour);
// BW1W120 00794cf0
void DrawSphere(const LHPoint& centre, float radius, LH3DColor* colour);

void DrawCircleXZ(const LHPoint& centre, float radius, float height, LH3DColor* colour)
{
	LHPoint previous = LHPoint(0.0f, height, radius) + centre;
	for (int i = 1; i <= 32; i++)
	{
		float   angle = i * (PI_F / 16.0f);
		LHPoint current = LHPoint(sin(angle) * radius, height, cos(angle) * radius) + centre;
		LH3DLine::AddLine(previous, current, colour, NULL);
		previous = current;
	}
}

void DrawCircleXY(const LHPoint& centre, float radius, float depth, LH3DColor* colour)
{
	LHPoint previous = LHPoint(0.0f, radius, depth) + centre;
	for (int i = 1; i <= 32; i++)
	{
		float   angle = i * (PI_F / 16.0f);
		LHPoint current = LHPoint(sin(angle) * radius, cos(angle) * radius, depth) + centre;
		LH3DLine::AddLine(previous, current, colour, NULL);
		previous = current;
	}
}

void DrawCircleYZ(const LHPoint& centre, float radius, float offset, LH3DColor* colour)
{
	LHPoint previous = LHPoint(offset, 0.0f, radius) + centre;
	for (int i = 1; i <= 32; i++)
	{
		float   angle = i * (PI_F / 16.0f);
		LHPoint current = LHPoint(offset, sin(angle) * radius, cos(angle) * radius) + centre;
		LH3DLine::AddLine(previous, current, colour, NULL);
		previous = current;
	}
}

void DrawSphere(const LHPoint& centre, float radius, LH3DColor* colour)
{
	DrawCircleXZ(centre, radius, 0.0f, colour);
	DrawCircleXY(centre, radius, 0.0f, colour);
	DrawCircleYZ(centre, radius, 0.0f, colour);
}

static int   OpenDoorIndex = -1;
static float DoorSpeed;

void InnerRoom::UpdateDoorState(float delta_time)
{
	if (OpenDoorIndex >= 0)
	{
		if (Temple::DoorPosition < 1.0f)
		{
			bool wasClosed = Temple::DoorPosition <= 0.0f;
			Temple::DoorPosition += DoorSpeed * delta_time;
			bool isClosed = Temple::DoorPosition <= 0.0f;
			if (wasClosed != isClosed && wasClosed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_CITADELDOOROPEN_01, LH_SAMPLE_PLAY_TYPE_ONCE,
				                                       0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
			}
			if (Temple::DoorPosition > 1.0f)
				Temple::DoorPosition = 1.0f;
		}
		else if (Temple::DoorPosition > 1.0f)
		{
			Temple::DoorPosition += DoorSpeed * delta_time;
			if (Temple::DoorPosition > 2.0f)
			{
				Temple::DoorPosition = 0.0f;
				OpenDoorIndex = -1;
			}
		}
	}
	else
	{
		Temple::DoorPosition = 0.0f;
	}
	SetDoorMatrices();
}

void InnerRoom::SetDoorMatrices()
{
	float angle = 0.0f;
	if (Temple::DoorPosition > 0.0f && Temple::DoorPosition < 2.0f)
		angle = (1.0f - cos(Temple::DoorPosition * PI_F)) * (PI_F * 2.0 / 9.0);
	for (int i = 0; i < NUM_DOORS; i++)
	{
		LHMatrix& matrix = LH3DMesh::g_my_list_matrix[i];
		if (i == OpenDoorIndex)
			matrix.SetRotationY(-angle);
		else if (i == OpenDoorIndex + 1)
			matrix.SetRotationY(angle);
		else
			matrix.SetIdentity();
	}
}

void InnerRoom::OpenDoor(int door, float position, float speed)
{
	DoorSpeed = speed;
	if (Temple::DoorPosition > 1.0f || OpenDoorIndex != door)
	{
		Temple::DoorPosition = position;
		if (door >= 0)
			OpenDoorIndex = door;
	}
}

void InnerRoom::FastCloseDoor()
{
	if (OpenDoorIndex >= 0)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_CITADELDOORCLOSE_02, LH_SAMPLE_PLAY_TYPE_ONCE, 0,
		                                       false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
		Temple::DoorPosition = 2.0f;
		DoorSpeed = 2.0f;
	}
}

void InnerRoom::CloseDoor(int door, float speed)
{
	if (door >= 0)
		OpenDoorIndex = door;
	if (OpenDoorIndex >= 0 && Temple::DoorPosition <= 1.0f)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_CITADELDOORCLOSE_02, LH_SAMPLE_PLAY_TYPE_ONCE, 0,
		                                       false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
		DoorSpeed = speed;
		Temple::DoorPosition = 2.0f - Temple::DoorPosition;
		if (Temple::DoorPosition <= 1.0f)
			Temple::DoorPosition += 0.01f;
	}
}

InnerRoom::InnerRoom()
{
	Position = LHPoint(0.0f, 0.0f, 0.0f);
	field_0x10 = 1;
	field_0xc = 45.0f;
	FloorMesh = NULL;
	Mesh = NULL;
	FloorObject = NULL;
	Object = NULL;
	Glow = NULL;
	field_0x28 = 0;
}

void InnerRoom::CloseMesh()
{
	if (Mesh != NULL)
		Mesh->Release();
	if (Object != NULL)
		Object->Release();
	if (FloorMesh != NULL)
		FloorMesh->Release();
	if (FloorObject != NULL)
		FloorObject->Release();
	FloorMesh = NULL;
	Mesh = NULL;
	FloorObject = NULL;
	Object = NULL;
}

void InnerRoom::InitMesh(const LHPoint& position, char* mesh_name, char* floor_name)
{
	CloseMesh();
	Mesh = LH3DMesh::CreateFromHD(mesh_name, 0);
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(Mesh, NULL, NULL);
	Object->SetDynamicLighting(false);
	Object->SetPosition(position, 0.0f, 1.0f);
	if (floor_name != NULL)
	{
		FloorMesh = LH3DMesh::CreateFromHD(floor_name, 0);
		FloorObject = LH3DObject::Create(LH3DObject::STATIC);
		FloorObject->SetMesh(FloorMesh, NULL, NULL);
		FloorObject->SetDynamicLighting(false);
		FloorObject->SetPosition(position, 0.0f, 1.0f);
	}
}

void MiniMap::Close()
{
	Material->texture = NULL;
	Texture->Release();
}

void MiniMap::Init()
{
	memset(Cells, 0, sizeof(Cells));
	TextureFormat format;
	format.Type = 0;
	Texture = LH3DTexture::Create(NULL, LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA,
	                              LH3D_TEXTURE_ID_NONE, &format);
	Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, Texture);
	Material->Flags &= ~LH3DMaterial::FLAG_DOUBLE_SIDED;
	Material->Flags &= ~LH3DMaterial::FLAG_NEED_TILLING;
	field_0xc624 = 255;
	field_0xc620 = 255;
}

InnerCamera::InnerCamera()
{
	lh3dcamera = NULL;
	filename[0] = '\0';
}

InnerCamera::~InnerCamera()
{
	Close();
}

void InnerCamera::Close()
{
	if (lh3dcamera != NULL)
		lh3dcamera->Release();
	lh3dcamera = NULL;
}

void InnerCamera::ReloadCamera(char* camera_file)
{
	if (camera_file == NULL)
		camera_file = filename;
	if (camera_file[0] != '\0')
	{
		if (lh3dcamera != NULL)
			lh3dcamera->Release();
		lh3dcamera = NULL;
		uint32_t length;
		LHFileLength(camera_file, &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(camera_file, data, length, NULL);
		lh3dcamera = LH3DCamera::Create(data, false);
		LH3DMem::Free(data);
	}
}

void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(HALF_PI_F);
	LH3DTech::SetNearClipping(0.2f);
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

LHPoint MiniMap::CalcPoint(float x, float z, float* map_height)
{
	x *= 0.0125f;
	z *= 0.0125f;
	float   posX = x * Scale - OffsetX * Scale;
	float   posZ = z * Scale - OffsetZ * Scale;
	int     cellX = (int)x;
	int     cellZ = (int)z;
	float   fracX = x - cellX;
	float   fracZ = z - cellZ;
	uint8_t height00 = GetCellHeight(cellX, cellZ);
	uint8_t height10 = GetCellHeight(cellX + 1, cellZ);
	uint8_t height01 = GetCellHeight(cellX, cellZ + 1);
	uint8_t height11 = GetCellHeight(cellX + 1, cellZ + 1);
	float   heightZ0 = height00 + (height10 - height00) * fracX;
	float   heightZ1 = height01 + (height11 - height01) * fracX;
	float   height = heightZ0 + (heightZ1 - heightZ0) * fracZ;
	if (map_height != NULL)
		*map_height = height;
	return LHPoint(posX, height * (LH3DIsland::g_height_unit * Scale * 0.0125f), posZ);
}

void MiniMap::CalcPoint(const LHPoint& point, float* x, float* z)
{
	float mapZ = (OffsetZ * Scale + point.z) / Scale * 80.0f;
	if (x != NULL)
		*x = (OffsetX * Scale + point.x) / Scale * 80.0f;
	if (z != NULL)
		*z = mapZ;
}

void InnerCamera::Init(char* camera_file)
{
	ZoomProgress = 0.0f;
	CameraUpdated = false;
	field_0x398 = 0;
	field_0x42c = LHPoint(0.0f, 0.0f, 0.0f);
	StateTime = 0.0f;
	FadeTime = 0.0f;
	field_0x420 = LHPoint(0.0f, 0.0f, 0.0f);
	FocusedSubMesh = -1;
	HighlightedDoor = -1;
	ZoomerPos.SetPosition(*LH3DTech::GetCameraPosition());
	ZoomerFoc.SetPosition(*LH3DTech::GetCameraTarget());
	State = 1;
	ClickBlocked = false;
	if (camera_file != NULL)
	{
		strcpy(filename, camera_file);
		ReloadCamera(camera_file);
		State = 0;
		LHPoint position;
		LHPoint focus;
		lh3dcamera->GetCamera(NULL, (unsigned long)(StateTime * 1000.0f), &position, &focus);
		ZoomerPos.SetPosition(position);
		ZoomerFoc.SetPosition(focus);
	}
}

void InnerCamera::TriggerIntro(bool start_from_current, Zoomer3d* pos_zoomer, Zoomer3d* foc_zoomer)
{
	State = 0;
	StateTime = 0.0f;
	FadeTime = 0.0f;
	if (start_from_current)
	{
		field_0x398 = 1;
		field_0x308.SetPosition(*LH3DTech::GetCameraPosition());
		field_0x278.SetPosition(*LH3DTech::GetCameraTarget());
		if (pos_zoomer != NULL)
		{
			field_0x308 = *pos_zoomer;
			ZoomerPos = *pos_zoomer;
		}
		if (foc_zoomer != NULL)
		{
			field_0x278 = *foc_zoomer;
			ZoomerFoc = *foc_zoomer;
		}
	}
}
