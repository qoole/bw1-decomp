#include <Lionhead/LH3DLib/development/LH3DStorm.h>

#include <d3dtypes.h> /* For RGBA_MAKE */
#include <math.h>     /* For sqrt */

#include "LH3DAtmos.h"             /* For class LH3DAtmos */
#include "LH3DColor.h"             /* For struct LH3DColor */
#include "LH3DIsland.h"            /* For class LH3DIsland */
#include "LH3DLine.h"              /* For class LH3DLine */
#include "LH3DMath.h"              /* For TWO_PI */
#include "LH3DLevelOfDetail.h"     /* For struct LH3DLevelOfDetail */
#include "LH3DMist.h"              /* For class LH3DMist */
#include "LH3DObject.h"            /* For class LH3DObject */
#include "LH3DSky.h"               /* For class LH3DSky */
#include "LHRandom.h"              /* For Random */
#include "DynamicLightAndShadow.h" /* For class DynamicLightAndShadow */
#include "SnowCover.h"             /* For class SnowCover */

StormInfo::StormInfo()
{
	InitDefault();
}

void StormInfo::InitDefault()
{
	Pos = LHPoint(0.0f, 0.0f, 0.0f);
	InnerRadius = 100.0f;
	Time = 100.0f;
	Intensity = 1.0f;
	FallSpeed = 1.0f;
	OuterRadius = 300.0f;
	field_0x40 = 1.2f;
	Fade = 10.0f;
	SheetLightningMin = 0.0f;
	SheetLightningMax = 0.0f;
	ForkLightningMin = 0.0f;
	ForkLightningMax = 0.0f;
	Clouds = 8;
	Shade = 0.5f;
	Height = 160.0f;
	Weather.Time = 0;
	Weather.Cloud = 100;
	Weather.SnowDepth = 0;
	Weather.Snow = 0;
	Weather.Temperature = 10;
	Weather.Rain = 100;
	Weather.WindX = 10;
	Weather.WindZ = 0;
}

StormInfo::StormInfo(const LHPoint& pos, float inner_radius, float outer_radius)
{
	InitDefault();
	Pos = pos;
	InnerRadius = inner_radius;
	OuterRadius = outer_radius;
}

LH3DStorm::LH3DStorm()
{
	Next = first;
	first = this;
	Info.InitDefault();
	CurrentIntensity = 0.0f;
	Lifetime = 0.0f;
	Position = Info.Pos;
	NumClouds = 0;
	Killed = 0;
	ForkTimer = 0.0f;
	SheetTimer = 0.0f;
	Radius = 0.0f;
	Destination = Info.Pos;
	Travelling = true;
}

LH3DStorm::LH3DStorm(StormInfo& info)
{
	Next = first;
	first = this;
	Lifetime = 0.0f;
	CurrentIntensity = 0.0f;
	Position = info.Pos;
	NumClouds = 0;
	Info = info;
	Killed = 0;
	ForkTimer = 0.0f;
	SheetTimer = 0.0f;
	Destination = Position;
	Radius = 1.0f;
	Travelling = true;
}

LH3DStorm::~LH3DStorm()
{
	for (int i = 0; i < NumClouds; i++)
	{
		Clouds[i].Object->Release();
	}
	if (first == this)
	{
		first = Next;
	}
	else
	{
		for (LH3DStorm* storm = first; storm->Next != NULL; storm = storm->Next)
		{
			if (storm->Next == this)
			{
				storm->Next = Next;
				break;
			}
		}
	}
}

LH3DStorm* LH3DStorm::CreateStorm(StormInfo& info)
{
	return new LH3DStorm(info);
}

void LH3DStorm::KillAllStormsInArea(LHPoint pos, float radius)
{
	LH3DStorm* next;
	for (LH3DStorm* storm = first; storm != NULL; storm = next)
	{
		next = storm->Next;
		float dx = storm->Position.x - pos.x;
		float dz = storm->Position.z - pos.z;
		float distance = (float)sqrt(dx * dx + dz * dz);
		if (distance < radius + storm->Info.OuterRadius)
		{
			KillStorm(storm);
		}
	}
}

void LH3DStorm::KillStorm(LH3DStorm* storm)
{
	if (storm != NULL && storm->Killed == 0)
	{
		storm->Killed = 1;
	}
}

static void DeleteStorm(LH3DStorm* storm)
{
	if (storm != NULL)
	{
		delete storm;
	}
}

void LH3DStorm::KillAll()
{
	LH3DStorm* next;
	for (LH3DStorm* storm = first; storm != NULL; storm = next)
	{
		next = storm->Next;
		KillStorm(storm);
	}
}

void LH3DStorm::ReallyKillAll()
{
	LH3DStorm* next;
	for (LH3DStorm* storm = first; storm != NULL; storm = next)
	{
		next = storm->Next;
		DeleteStorm(storm);
	}
}

void LH3DStorm::UpdateAll(float time)
{
	LH3DStorm* next;
	for (LH3DStorm* storm = first; storm != NULL; storm = next)
	{
		next = storm->Next;
		storm->Update(time);
		if (storm->Killed != 0)
		{
			storm->Killed++;
			if (storm->Killed > 2)
			{
				delete storm;
			}
		}
	}
}

void LH3DStorm::DebugDrawAll()
{
	for (LH3DStorm* storm = first; storm != NULL; storm = storm->Next)
	{
		storm->DebugDraw();
	}
}

void LH3DStorm::DrawCloudsAll()
{
	for (LH3DStorm* storm = first; storm != NULL; storm = storm->Next)
	{
		storm->DrawClouds();
	}
}

LH3DStorm* LH3DStorm::ValidateStormPointer(LH3DStorm* storm)
{
	for (LH3DStorm* it = first; it != NULL; it = it->Next)
	{
		if (storm == it && storm->Killed == 0)
		{
			return it;
		}
	}
	return NULL;
}

void LH3DStorm::CalcAtmos(LHPoint* point, WeatherInfo* info)
{
	if (point->x >= Position.x - CurrentOuterRadius && point->x <= Position.x + CurrentOuterRadius &&
	    point->z >= Position.z - CurrentOuterRadius && point->z <= Position.z + CurrentOuterRadius)
	{
		float dx = point->x - Position.x;
		float dz = point->z - Position.z;
		float distanceSquared = dx * dx + dz * dz;
		if (distanceSquared <= CurrentOuterRadius * CurrentOuterRadius)
		{
			float factor;
			if (distanceSquared <= CurrentInnerRadius * CurrentInnerRadius)
			{
				factor = 1.0f;
			}
			else
			{
				factor = 1.0f - ((float)sqrt(distanceSquared) - CurrentInnerRadius) /
				                    (CurrentOuterRadius - CurrentInnerRadius);
			}
			int weight = (int)(factor * CurrentIntensity * 256.0f);
			if (weight != 0)
			{
				info->Temperature =
					info->Temperature + (((Info.Weather.Temperature - info->Temperature) * weight) >> 8);
				info->Rain = WeatherInfo::Clip(info->Rain + ((Info.Weather.Rain * weight) >> 8));
				info->Snow = WeatherInfo::Clip(info->Snow + ((Info.Weather.Snow * weight) >> 8));
				info->Cloud = WeatherInfo::Clip(info->Cloud + ((Info.Weather.Cloud * weight) >> 8));
				info->WindX = WeatherInfo::Clip(info->WindX + ((Info.Weather.WindX * weight) >> 8));
				info->WindZ = WeatherInfo::Clip(info->WindZ + ((Info.Weather.WindZ * weight) >> 8));
			}
		}
	}
}

void LH3DStorm::DebugDraw()
{
	LH3DColor color(255, 255, 255, (uint8_t)(CurrentIntensity * 255.0f));
	if (this == LH3DAtmos::neareststorm)
	{
		color.g = 0;
		color.b = 0;
	}
	float   radius = Info.OuterRadius;
	LHPoint previous(Position.x, Position.y, Position.z + radius);
	previous.y = LH3DIsland::GetAltitude(previous) + 1.0f;
	for (int i = 1; i <= 32; i++)
	{
		if (i & 1)
		{
			radius = Info.InnerRadius;
		}
		else
		{
			radius = Info.OuterRadius;
		}
		float   angle = (float)i * (TWO_PI / 32.0f);
		LHPoint current(sin(angle) * radius + Position.x, Position.y, cos(angle) * radius + Position.z);
		current.y = LH3DIsland::GetAltitude(current) + 1.0f;
		unsigned long pointColor;
		unsigned long specular;
		LH3DIsland::GetColorAndSpecularWithFog(&current, &pointColor, &specular);
		LH3DLine::AddLine(previous, current, &color, NULL);
		previous = current;
	}
}

LH3DStorm* LH3DStorm::Update(float time)
{
	float lifetime = Lifetime + time;
	Lifetime = lifetime;
	if (lifetime >= Info.Time)
	{
		KillStorm(this);
		return NULL;
	}
	if (lifetime < Info.Fade)
	{
		CurrentIntensity = lifetime * Info.Intensity / Info.Fade;
		CurrentInnerRadius = lifetime * Info.InnerRadius / Info.Fade;
	}
	else if (Info.Time - Info.Fade < lifetime)
	{
		float remaining = Info.Time - lifetime;
		CurrentIntensity = remaining * Info.Intensity / Info.Fade;
		CurrentInnerRadius = remaining * Info.InnerRadius / Info.Fade;
	}
	else
	{
		CurrentIntensity = Info.Intensity;
		CurrentInnerRadius = Info.InnerRadius;
	}
	Position = Info.Pos;
	if (Radius != 0.0f)
	{
		float   step = time * Radius;
		LHPoint delta = Position - Destination;
		float   distance = (float)sqrt(delta.x * delta.x + delta.z * delta.z);
		if (distance > 0.001f)
		{
			float ratio;
			if (step >= distance)
			{
				ratio = 1.0f;
			}
			else
			{
				ratio = step / distance;
			}
			LHPoint move(Destination.x - Position.x, 0.0f, Destination.z - Position.z);
			move *= ratio;
			Position += move;
			Info.Pos = Position;
			Travelling = false;
		}
		else
		{
			Position = Destination;
			Info.Pos = Destination;
			Travelling = true;
		}
	}
	CurrentOuterRadius = Info.OuterRadius;
	int snow = (int)((float)Info.Weather.Snow * Info.field_0x40 * CurrentIntensity);
	if (snow != 0 && LH3DAtmos::scv != NULL)
	{
		LH3DAtmos::scv->AddSnow(Position.x, Position.z, CurrentInnerRadius, Info.OuterRadius,
		                        (float)snow * time * 0.03f);
	}
	if (Lifetime > Info.Fade && g_randcallback != NULL)
	{
		LHPoint strike = Info.Pos;
		strike.y = LH3DIsland::GetAltitude(strike) + Info.Height;
		float forkMax = Info.ForkLightningMax;
		if (forkMax != 0.0f)
		{
			ForkTimer -= time;
			if (ForkTimer <= 0.0f)
			{
				ForkTimer = g_randcallback(Info.ForkLightningMin, forkMax);
				Sheet.Trigger(Info.Pos, Info.OuterRadius, 0.5f);
				if (g_forkcallback != NULL)
				{
					g_forkcallback(this, strike, Info.OuterRadius);
				}
			}
		}
		float sheetMax = Info.SheetLightningMax;
		if (sheetMax != 0.0f)
		{
			SheetTimer -= time;
			if (SheetTimer <= 0.0f)
			{
				SheetTimer = g_randcallback(Info.SheetLightningMin, sheetMax);
				Sheet.Trigger(Info.Pos, Info.OuterRadius, 1.0f);
				if (g_sheetcallback != NULL)
				{
					g_sheetcallback(this, strike, Info.OuterRadius);
				}
			}
		}
	}
	Sheet.UpdateGame(time);
	return this;
}

void LH3DStorm::DrawClouds()
{
	if (Info.Clouds <= 0)
	{
		return;
	}
	if (Info.Clouds > LH3D_STORM_MAX_CLOUDS)
	{
		Info.Clouds = LH3D_STORM_MAX_CLOUDS;
	}
	if (NumClouds < Info.Clouds)
	{
		Clouds[NumClouds].Object = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		LH3DMist* mist = Clouds[NumClouds].Object;
		mist->SetColorSpecular(0xffffffff, 0);
		mist->Ratio = Random(2.5f, 5.0f);
		mist->Flags |= LH3D_MIST_FLAG_USE_RATIO;
		mist->SetDynamicLighting(true);
		Clouds[NumClouds].Scale = Random(0.01f, 0.015f) * 2.0f;
		Clouds[NumClouds].Pos.x = Random(-1.0f, 1.0f);
		Clouds[NumClouds].Pos.y = Random(-10.0f, 10.0f) + Info.Height;
		Clouds[NumClouds].Pos.z = Random(-1.0f, 1.0f);
		Clouds[NumClouds].Delay = 0;
		NumClouds++;
	}
	float shade = 1.0f - Info.Shade * 0.5f;
	for (int i = 0; i < NumClouds; i++)
	{
		LH3DStormCloud& cloud = Clouds[i];
		LH3DMist*       mist = cloud.Object;
		if (cloud.Delay != 0)
		{
			cloud.Delay--;
			cloud.Pos += cloud.Velocity;
		}
		else
		{
			cloud.Target.x = Random(-1.0f, 1.0f);
			cloud.Target.y = Random(0.0f, 20.0f) + Info.Height;
			cloud.Target.z = Random(-1.0f, 1.0f);
			cloud.Velocity = (cloud.Target - cloud.Pos) * 0.0025f;
			cloud.Delay = 400;
		}
		LHPoint* position = (LHPoint*)&mist->matrix._41;
		position->x = (CurrentInnerRadius + CurrentOuterRadius) * cloud.Pos.x * 0.5f + Position.x;
		mist->matrix._43 = (CurrentInnerRadius + CurrentOuterRadius) * cloud.Pos.z * 0.5f + Position.z;
		mist->Scale = (CurrentInnerRadius + CurrentOuterRadius) * cloud.Scale;
		position->y = LH3DIsland::GetAltitude(*position);
		mist->matrix._42 += cloud.Pos.y;
		LH3DColor color = LH3DSky::topcol;
		if (Info.Shade > 0.0f)
		{
			color.r = (uint8_t)(color.r * shade);
			color.g = (uint8_t)(color.g * shade);
			color.b = (uint8_t)(color.b * shade);
		}
		color.a = (uint8_t)(color.a * (CurrentIntensity * 0.75f));
		unsigned long flash = (unsigned long)(Sheet.Brightness * 127.0f);
		if (flash > 0xff)
		{
			flash = 0xff;
		}
		unsigned long specular = RGBA_MAKE(flash, flash, flash, flash);
		unsigned long fog = LH3DIsland::GetFogValue(position, specular, (unsigned long*)&color);
		mist->SetColorSpecular(color.GetColor(), fog);
		if (color.a > 5)
		{
			mist->AddDrawing();
		}
	}
	float shadow = (Info.Shade + 0.7f) * CurrentIntensity;
	if (shadow > 1.0f)
	{
		shadow = 1.0f;
	}
	if (shadow > 0.01f && LH3DLevelOfDetail::g_b_draw_clouds_shadow)
	{
		DynamicLightAndShadow::AddLight(&Position, shadowtex, LH3D_STORM_SHADOW_SIZE, true, shadow,
		                                DynamicLightAndShadow::LIGHT_TYPE_SHADOW, false);
	}
}
