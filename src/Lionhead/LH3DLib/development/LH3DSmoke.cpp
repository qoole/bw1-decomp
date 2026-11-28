#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <string.h>

#include "LH3DMem.h"
#include "LH3DSmoke.h"
#include "LH3DSprite.h"
#include "LH3DRender.h"
#include "LH3DTech.h"
#include "LH3DZSorter.h"
#include "LHRandom.h"

#include "LH3DBoundingBox.h"
#include "LH3DMist.h"
#include "LH3DObject.h"
#include "LH3DStaticObject.h"

inline LH3DStaticObject::~LH3DStaticObject()
{
	g_count_static_object--;
}

LH3DMesh* LH3DMist::g_mist_mesh;
LH3DMist* LH3DMist::g_first_mist;

bool32_t LH3DMist::Close()
{
	if (g_mist_mesh != NULL)
	{
		g_mist_mesh->Release();
		g_mist_mesh = NULL;
	}
	return true;
}

LH3DMist::LH3DMist()
{
	if (g_mist_mesh == NULL)
	{
		uint32_t length;
		LHFileLength(".\Data\Landscape\mist.l3d", &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(".\Data\Landscape\mist.l3d", data, length, NULL);
		g_mist_mesh = LH3DMesh::Create(data, true);
		LH3DMem::Free(data);
	}
	field_0x98 = 0;
	Flags = 0;
	field_0x84 = (int)Random(0.0f, 16.0f) & 0xf;
	Scale = 1.0f;
	Ratio = 3.0f;
	Alpha = 0x80;
	next = g_first_mist;
	g_first_mist = this;
	LH3DMeshedObject::SetMesh(g_mist_mesh, NULL, NULL);
	specular = 0;
	color = 0x80ffffff;
}

bool32_t LH3DObject::IsPreSetup()
{
	return HumanShadowed | SuperSortedPolys | FastBlending | Human | VisageId;
}

float LH3DObject::GetU()
{
	return u;
}

float LH3DObject::GetV()
{
	return v;
}

void __fastcall LH3DObject::SetNoSnow(bool32_t no_snow)
{
	Flags2 = (Flags2 & ~LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW) |
	         ((no_snow & 1) << LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW_BIT);
}

bool32_t LH3DObject::IsNoSnow()
{
	return (Flags2 >> LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW_BIT) & 1;
}

void LH3DObject::SetPosition(float x, float y, float z)
{
	matrix.Translation(LHPoint(x, y, z));
}

void __fastcall LH3DObject::SetColorSpecular(unsigned long color, unsigned long specular)
{
	this->color = color;
	this->specular = specular;
}

void __fastcall LH3DObject::SetWindowColor(unsigned long color)
{
	WindowColor = LH3DColor(color);
}

void __fastcall LH3DObject::SetSnowlevel(int level)
{
	SnowLevel = level;
}

void __fastcall LH3DObject::SetNeedSorting(bool32_t value)
{
	if (value)
	{
		NeedSorting = true;
	}
	else
	{
		NeedSorting = false;
	}
}

bool32_t LH3DObject::IsNeedSorting()
{
	return NeedSorting;
}

bool32_t LH3DObject::IsDynamicLighting()
{
	return DynamicLighting;
}

void __fastcall LH3DObject::SetEnumFlag(bool32_t flag)
{
	if (flag)
	{
		EnumFlag = true;
	}
	else
	{
		EnumFlag = false;
	}
}

bool32_t LH3DObject::GetEnumFlag()
{
	return EnumFlag;
}

void __fastcall LH3DObject::SetSpecialLight(bool32_t special_light)
{
	if (special_light)
	{
		Flags2 |= LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	}
	else
	{
		Flags2 &= ~LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	}
}

bool32_t LH3DObject::GetSpecialLight()
{
	return (Flags2 >> 3) & 1;
}

void __fastcall LH3DObject::SetDontDraw(bool32_t dont_draw)
{
	if (dont_draw)
	{
		Flags2 |= LH3D_OBJECT_FLAGS2_DONT_DRAW;
	}
	else
	{
		Flags2 &= ~LH3D_OBJECT_FLAGS2_DONT_DRAW;
	}
}

bool32_t LH3DObject::GetDontDraw()
{
	return (Flags2 >> 4) & 1;
}

bool32_t LH3DObject::IsCastDynamicShadow()
{
	return CastDynamicShadow;
}

void __fastcall LH3DObject::SetShadowOnTexture(bool32_t shadow_on_texture)
{
	if (shadow_on_texture)
	{
		ShadowOnTexture = true;
	}
	else
	{
		ShadowOnTexture = false;
	}
}

bool32_t LH3DObject::IsShadowOnTexture()
{
	return ShadowOnTexture;
}

void __fastcall LH3DObject::SetShadowOnTextureChroma(bool32_t shadow_on_texture_chroma)
{
	if (shadow_on_texture_chroma)
	{
		ShadowOnTextureChroma = true;
	}
	else
	{
		ShadowOnTextureChroma = false;
	}
}

bool32_t LH3DObject::IsShadowOnTextureChroma()
{
	return ShadowOnTextureChroma;
}

bool32_t LH3DObject::IsDisappear()
{
	return Disappear;
}

bool32_t LH3DObject::IsNeedClipping()
{
	return NeedClipping || (Flags2 & LH3D_OBJECT_FLAGS2_NEED_CLIPPING);
}

int LH3DObject::GetVisageId()
{
	return VisageId;
}

void __fastcall LH3DObject::SetVisage(long visage_id)
{
	VisageId = visage_id;
}

bool32_t LH3DObject::IsHuman()
{
	return Human;
}

void LH3DObject::SetHuman()
{
	Human = 1;
}

bool32_t LH3DObject::IsInBuild()
{
	return InBuild;
}

void __fastcall LH3DObject::SetInBuild(bool32_t in_build)
{
	if (in_build)
	{
		InBuild = true;
	}
	else
	{
		InBuild = false;
	}
}

bool32_t LH3DObject::IsHumanShadowed()
{
	return HumanShadowed;
}

void __fastcall LH3DObject::SetHumanShadowed(bool32_t human_shadowed)
{
	if (human_shadowed)
	{
		HumanShadowed = true;
	}
	else
	{
		HumanShadowed = false;
	}
}

bool32_t LH3DObject::IsGlowing()
{
	return Glowing;
}

void __fastcall LH3DObject::SetIsGlowing(bool32_t is_glowing)
{
	if (is_glowing)
	{
		Glowing = true;
	}
	else
	{
		Glowing = false;
	}
}

bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

void __fastcall LH3DObject::SetSuperSortedPolys(bool32_t super_sorted_polys)
{
	if (super_sorted_polys)
	{
		SuperSortedPolys = true;
	}
	else
	{
		SuperSortedPolys = false;
	}
}

bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

void __fastcall LH3DObject::SetFastBlending(float blend, LH3DMesh* mesh1, LH3DMesh* mesh2)
{
	if (blend < 0.0f)
	{
		blend = 0.0f;
	}
	else if (blend > 1.0f)
	{
		blend = 1.0f;
	}
	GetMesh()->Blend(mesh1, mesh2, blend, false);
	float alpha = blend * 255.0f;
	Alpha = (uint8_t)alpha;
	FastBlendingMesh = mesh2;
	if (alpha != 0.0f)
	{
		FastBlending = true;
	}
}

void __fastcall LH3DObject::SetNeedTilling(bool32_t need_tilling)
{
	if (need_tilling)
	{
		NeedTilling = true;
	}
	else
	{
		NeedTilling = false;
	}
}

bool32_t LH3DObject::IsNeedTilling()
{
	return NeedTilling;
}

void __fastcall LH3DObject::SetAnimatedUV(bool32_t animated)
{
	if (animated)
	{
		AnimatedUV = true;
	}
	else
	{
		AnimatedUV = false;
	}
}

bool32_t LH3DObject::IsAnimatedUV()
{
	return AnimatedUV;
}

void LH3DObject::SetAnimatedUV(float u_speed, float v_speed)
{
	if (u_speed == 0.0f && v_speed == 0.0f)
	{
		SetAnimatedUV(false);
		v = 0.0f;
		u = 0.0f;
	}
	else
	{
		u = u_speed;
		v = v_speed;
		SetAnimatedUV(true);
	}
}

bool32_t LH3DObject::IsComplex()
{
	return false;
}

bool32_t LH3DObject::IsAnimated()
{
	return false;
}

bool32_t LH3DObject::IsHDO()
{
	return false;
}

void LH3DObject::SetHDO() {}

long LH3DObject::GetLod()
{
	return Lod;
}

void __fastcall LH3DObject::SetStatus(long status)
{
	Status = status;
}

long LH3DObject::GetStatus()
{
	return Status;
}

bool32_t LH3DObject::IsMorphWithLand()
{
	return false;
}

bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

bool32_t LH3DObject::IsTemple()
{
	return false;
}

bool32_t LH3DObject::IsChangedSize()
{
	return false;
}

void LH3DObject::SetTempleLife(float life) {}

LH3DMesh* LH3DObject::GetTempleEntrance()
{
	return NULL;
}

bool32_t LH3DObject::ProcessAlignement()
{
	return false;
}

void LH3DObject::SetStage(float stage) {}

long LH3DObject::GetStage(float scale)
{
	return 127;
}

float LH3DObject::GetStage()
{
	return 0.5f;
}

void LH3DObject::SetNasty(float nasty) {}

float LH3DObject::GetNasty()
{
	return 0.5f;
}

void LH3DObject::InitTemple(LHPoint* point, float percent_built) {}

void __fastcall LH3DObject::SetPaper(bool32_t paper) {}

bool32_t LH3DObject::IsPaper()
{
	return false;
}

void LH3DObject::DrawPartialyBuilt(float built) {}

void LH3DObject::DrawSpecialLight(float time, unsigned long special_color) {}

void LH3DObject::DrawExtraMetric() {}

void LH3DObject::DrawTextureShadow32x32(SubCollideDataRender* collide, SRTextured* rasterizer, TShadowInfo* shadow) {}

bool32_t __fastcall LH3DObject::GetExtraPos(long index, LHMatrix* matrix)
{
	return false;
}

bool32_t LH3DObject::GetNewEP(long index, long type, LHMatrix* matrix)
{
	return false;
}

long LH3DObject::HowManyNewEp(long type)
{
	return 0;
}

bool32_t LH3DMist::IsFootPrintOnTexture()
{
	return false;
}

bool32_t LH3DMist::DrawWithClipping()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDS_SCALE;
	box.centre.SetNull();
	if (!box.CheckRegionOnScreen(this))
	{
		return false;
	}
	Draw();
	return true;
}

void LH3DMist::AddDrawing()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDS_SCALE;
	box.centre.SetNull();
	if (box.CheckRegionOnScreen(this))
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DMist::Draw,
		                                  LH3DTech::GetValueForZSorter(matrix.GetPos()), 0);
	}
}

LH3DMist::~LH3DMist()
{
	LH3DMist* previous = NULL;
	for (LH3DMist* mist = g_first_mist; mist != this; mist = mist->next)
	{
		previous = mist;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		g_first_mist = next;
	}
}

void LH3DMist::Release()
{
	delete this;
}

LH3DSmoke* LH3DSmoke::Create(const LHPoint* position)
{
	LHPoint point;
	if (position != NULL)
	{
		point = *position;
	}
	else
	{
		point.SetNull();
	}
	LH3DSmoke* smoke = (LH3DSmoke*)LH3DMem::Alloc(sizeof(LH3DSmoke));
	if (smoke != NULL)
	{
		memset(smoke, 0, sizeof(LH3DSmoke));
	}
	smoke->color = 0xffffff;
	smoke->sprite = LH3DSprite::Create(LH3D_SMOKE_PARTICLE_COUNT, false);
	smoke->pos.Set(point.x, point.y, point.z);
	smoke->material = NULL;
	smoke->offset.Set(0.0f, 1.0f, 0.0f);
	smoke->field_0x104 = 1.0f;
	for (int i = 0; i < LH3D_SMOKE_PARTICLE_COUNT; i++)
	{
		smoke->sprite[i].pos.x = 0.0f;
		smoke->sprite[i].pos.z = 0.0f;
		smoke->sprite[i].pos.y = i * 0.5f;
		smoke->sprite[i].pos.x += point.x;
		smoke->sprite[i].pos.y += point.y;
		smoke->sprite[i].pos.z += point.z;
		smoke->sprite[i].Frame = 0;
		smoke->field_0x14[i] = 1;
		smoke->field_0x20[i] = (int)(i * 90.0f);
		smoke->field_0x48[i] = Random(0.0f, 3.1415927f);
		smoke->field_0x70[i] = (int)Random(1.0f, 100.0f) & 1;
		smoke->field_0x7c[i].x = 0.0f;
		smoke->field_0x7c[i].y = 0.0f;
		smoke->field_0x7c[i].z = 0.0f;
	}
	return smoke;
}

void LH3DSmoke::Release()
{
	sprite->Release();
	LH3DMem::Free(this);
}

void LH3DSmoke::AddDrawing()
{
	if (State != 3)
	{
		float dx = pos.x - LH3DTech::g_camera.pos.x;
		float dy = pos.y - LH3DTech::g_camera.pos.y;
		float dz = pos.z - LH3DTech::g_camera.pos.z;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DSmoke::Draw,
		                                  dx * dx + dy * dy + dz * dz, 0);
	}
}
