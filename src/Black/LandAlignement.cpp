#include "GameTimeConstants.h"
#include "LandAlignement.h"

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <math.h>

#include "Audio.h"
#include "Game.h"
#include "GameInfo.h"
#include "Global.h"

#define LAND_ALIGNEMENT_BLEND_RED(from, to, amount)                                                                    \
	(((((to) & LH3D_COLOR_RED_MASK) - ((from) & LH3D_COLOR_RED_MASK)) * (amount) >> 8) +                               \
	 ((from) & (LH3D_COLOR_ALPHA_MASK | LH3D_COLOR_RED_MASK))) &                                                       \
		LH3D_COLOR_RED_MASK
#define LAND_ALIGNEMENT_BLEND_GREEN(from, to, amount)                                                                  \
	(((((to) & LH3D_COLOR_GREEN_MASK) - ((from) & LH3D_COLOR_GREEN_MASK)) * (amount) >> 8) +                           \
	 ((from) & (LH3D_COLOR_ALPHA_MASK | LH3D_COLOR_RED_MASK | LH3D_COLOR_GREEN_MASK))) &                               \
		LH3D_COLOR_GREEN_MASK
#define LAND_ALIGNEMENT_BLEND_BLUE(from, to, amount)                                                                   \
	(((((to) & LH3D_COLOR_BLUE_MASK) - ((from) & LH3D_COLOR_BLUE_MASK)) * (amount) >> 8) + (from)) &                   \
		LH3D_COLOR_BLUE_MASK
#define LAND_ALIGNEMENT_BLEND_ALPHA(from, to, amount)                                                                  \
	(((((((to) >> 24) - ((from) >> 24)) * (amount)) & LH3D_COLOR_GREEN_MASK) << 16) +                                  \
	 ((from) & LH3D_COLOR_ALPHA_MASK)) &                                                                               \
		LH3D_COLOR_ALPHA_MASK

#define LAND_ALIGNEMENT_BLEND_RGB(from, to, amount)                                                                    \
	(LAND_ALIGNEMENT_BLEND_RED(from, to, amount) | LAND_ALIGNEMENT_BLEND_GREEN(from, to, amount) |                     \
	 LAND_ALIGNEMENT_BLEND_BLUE(from, to, amount))

#define LAND_ALIGNEMENT_BLEND_RGBA(from, to, amount)                                                                   \
	(LAND_ALIGNEMENT_BLEND_ALPHA(from, to, amount) | LAND_ALIGNEMENT_BLEND_RED(from, to, amount) |                     \
	 LAND_ALIGNEMENT_BLEND_GREEN(from, to, amount) | LAND_ALIGNEMENT_BLEND_BLUE(from, to, amount))

float    GLandAlignement::Alignment = 1.0f;
float    GLandAlignement::TargetAlignement = 1.0f;
float    GLandAlignement::VisualTime = 12.0f;
float    GLandAlignement::TargetTime = 12.0f;
float    GLandAlignement::TimeSpeed = 2.5f;
float    GLandAlignement::DaySpeed = 0.02f;
float    GLandAlignement::NightSpeed = 0.05f;
float    GLandAlignement::AlignmentSpeed = 0.1f;
uint32_t GLandAlignement::Light = LH3D_COLOR_WHITE;
uint32_t GLandAlignement::LightColours[LAND_ALIGNEMENT_LIGHT_COLOUR_COUNT] = {0x00ffffff, 0xc8ffffff, 0xffaaa066};
uint32_t CloudInSky::NumClouds = 70;
float    CloudInSky::CosAngle = 1.0f;

static bool32_t    IsOpen;
static float       TimeTransition;
float              GLandAlignement::Overcast;
void*              CloudInSky::TextureData;
CloudInSky::Cloud* CloudInSky::Clouds;
uint32_t           CloudInSky::MaxCloudCount;
uint32_t           CloudInSky::ActiveCloudCount;
float              CloudInSky::SinAngle;

bool32_t GLandAlignement::Open(unsigned long seed)
{
	CloudInSky::Open();
	if (IsOpen)
	{
		return false;
	}
	IsOpen = true;
	LH3DSky::Init(VisualTime, Alignment * 0.5f);
	LH3DStorm::g_randcallback = NULL;
	GameInfo.Reset();
	GameInfo.SetVisualTimeScale(1.0f);
	GameInfo.SetVisualTimeCycle(GGameInfo::DefaultVisualTimeCycle[0], GGameInfo::DefaultVisualTimeCycle[1],
	                            GGameInfo::DefaultVisualTimeCycle[2]);
	GameInfo.ForceVisualTime(LH3DSky::OldSkoolTime2Time(12.0f));
	ComputeLight();
	return true;
}

bool32_t GLandAlignement::Close()
{
	CloudInSky::Close();
	if (!IsOpen)
	{
		return false;
	}
	IsOpen = false;
	LH3DSky::Close();
	return true;
}

void __stdcall GLandAlignement::ForceTime(float time)
{
	TimeTransition = 0.0f;
	SetTime(time, 0.0f);
	time = TargetTime;
	VisualTime = time;
	LH3DSky::ForceTime(time);
	ComputeLight();
}

void __stdcall GLandAlignement::SetAlignement(float alignment)
{
	if (alignment < 0.0f)
	{
		alignment = 0.0f;
	}
	else if (alignment > 1.0f)
	{
		alignment = 1.0f;
	}
	float target = (1.0f - alignment) * 2.0f;
	TargetAlignement = target;
	GGlobal::Global.audio->Alignment = 2.0f - target - 1.0f;
}

void __stdcall GLandAlignement::SetTime(float time, float duration)
{
	if (time < -1000.0f)
	{
		time = 0.0f;
	}
	else if (time > 1000.0f)
	{
		time = 0.0f;
	}
	else
	{
		if (time < 0.0f)
		{
			do
			{
				time += LH3D_SKY_HOURS_PER_DAY;
			} while (time < 0.0f);
		}
		if (time >= LH3D_SKY_HOURS_PER_DAY)
		{
			do
			{
				time -= LH3D_SKY_HOURS_PER_DAY;
			} while (time >= LH3D_SKY_HOURS_PER_DAY);
		}
	}
	TargetTime = time;
	if (duration != 0.0f)
	{
		float difference = VisualTime - time;
		TimeTransition = duration;
		difference = (float)fabs(difference);
		if (difference > LH3D_SKY_HOURS_PER_HALF_DAY)
		{
			difference -= LH3D_SKY_HOURS_PER_DAY;
		}
		TimeSpeed = (float)fabs(difference) / duration;
	}
	if (LH3DSky::Time2OldSkoolTime(time) > LAND_ALIGNEMENT_WINDOWS_LIT_AFTER_OLD_TIME ||
	    time < LAND_ALIGNEMENT_WINDOWS_LIT_BEFORE_TIME)
	{
		LH3DMesh::g_window_state = true;
	}
	else
	{
		LH3DMesh::g_window_state = false;
	}
}

void GLandAlignement::UpdateTime(float time_increment, float delta_time)
{
	float time = VisualTime;
	if (TimeTransition != 0.0f)
	{
		if (VisualTime == TargetTime)
		{
			TimeTransition = 0.0f;
		}
	}
	else
	{
		TimeSpeed = 2.5f;
		float speed = DaySpeed + (NightSpeed - DaySpeed) * LH3DSky::Time2SkyType(time) * 0.5f;
		SetTime(time + time_increment * speed, 0.0f);
	}
	float target = TargetTime;
	if (VisualTime - target > LH3D_SKY_HOURS_PER_HALF_DAY)
	{
		target += LH3D_SKY_HOURS_PER_DAY;
	}
	if (VisualTime - target < -LH3D_SKY_HOURS_PER_HALF_DAY)
	{
		target -= LH3D_SKY_HOURS_PER_DAY;
	}
	if (target < VisualTime)
	{
		VisualTime -= TimeSpeed * delta_time;
		if (VisualTime < target)
		{
			VisualTime = target;
		}
	}
	else if (target > VisualTime)
	{
		VisualTime += TimeSpeed * delta_time;
		if (VisualTime > target)
		{
			VisualTime = target;
		}
	}
	while (VisualTime >= LH3D_SKY_HOURS_PER_DAY)
	{
		VisualTime -= LH3D_SKY_HOURS_PER_DAY;
	}
	while (VisualTime < 0.0f)
	{
		VisualTime += LH3D_SKY_HOURS_PER_DAY;
	}
}

void GLandAlignement::ComputeLight()
{
	int index = (int)Alignment;
	int amount = (int)((Alignment - index) * LAND_ALIGNEMENT_BLEND_RANGE);
	int next = index + 1;
	if (next > LAND_ALIGNEMENT_LIGHT_COLOUR_COUNT - 1)
	{
		next = LAND_ALIGNEMENT_LIGHT_COLOUR_COUNT - 1;
	}
	LH3DColor darkness(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS]);
	LH3DColor colour(LAND_ALIGNEMENT_BLEND_RGBA(LightColours[index], LightColours[next], amount));
	colour.r = colour.r * darkness.r >> 8;
	colour.g = colour.g * darkness.g >> 8;
	colour.b = colour.b * darkness.b >> 8;
	Light = LAND_ALIGNEMENT_BLEND_RGB(colour.GetColor(), LAND_ALIGNEMENT_LIGHT_FADE_COLOUR,
	                                  LAND_ALIGNEMENT_LIGHT_FADE_AMOUNT) |
	        colour.a << 24;
}

void GLandAlignement::DrawSky()
{
	float step = (int)LH3DTech::g_game_time_inc * 0.01f;
	if (TargetAlignement < Alignment)
	{
		Alignment -= step * AlignmentSpeed;
		if (Alignment < TargetAlignement)
		{
			Alignment = TargetAlignement;
		}
	}
	else if (TargetAlignement > Alignment)
	{
		Alignment += step * AlignmentSpeed;
		if (Alignment > TargetAlignement)
		{
			Alignment = TargetAlignement;
		}
	}
	ComputeLight();
	LH3DSky::overcast = Overcast;
	LH3DSky::evil = Alignment;
	LH3DAtmos::alignment = 1.0f - Alignment * 0.5f;
	LH3DSky::SetTime(VisualTime);
	LH3DSky::Update();
	LH3DSky::Draw();
}

void CloudInSky::Open()
{
	if (NumClouds > CLOUD_IN_SKY_MAX_CLOUDS)
	{
		NumClouds = CLOUD_IN_SKY_MAX_CLOUDS;
	}
	MaxCloudCount = NumClouds;
	ActiveCloudCount = NumClouds;
	Clouds = (Cloud*)LH3DMem::Alloc(NumClouds * sizeof(Cloud));
	for (uint32_t i = 0; i < NumClouds; i++)
	{
		Clouds[i].X = Random(-8000.0f, 8000.0f);
		Clouds[i].Y = Random(300.0f, 500.0f);
		Clouds[i].Z = Random(-5000.0f, 5000.0f);
		Clouds[i].Object = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		LH3DMist* mist = Clouds[i].Object;
		mist->Scale = Random(13.0f, 50.0f);
		mist->SetColorSpecular(LH3D_COLOR_WHITE, 0);
		mist->Ratio = Random(2.5f, 5.0f);
		mist->Flags |= LH3D_MIST_FLAG_USE_RATIO;
		mist->SetDynamicLighting(true);
	}
	CosAngle = (float)cos(PI_F * 0.75);
	SinAngle = (float)sin(PI_F * 0.75);
	uint32_t length;
	LHFileLength(".\Data\Textures\sclouds.raw", &length);
	TextureData = LH3DMem::Alloc(length);
	LHLoadData(".\Data\Textures\sclouds.raw", TextureData, length, NULL);
}

void CloudInSky::Close()
{
	if (Clouds)
	{
		for (uint32_t i = 0; i < NumClouds; i++)
		{
			Clouds[i].Object->Release();
		}
		LH3DMem::Free(Clouds);
		Clouds = NULL;
	}
	if (TextureData)
	{
		LH3DMem::Free(TextureData);
		TextureData = NULL;
	}
}
