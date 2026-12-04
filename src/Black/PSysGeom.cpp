#include <math.h> /* For fmod, log, pow, sin, sqrt */

#include "PSysGeom.h"

#include "ZeroPointConstants.h"

#include "GameTimeConstants.h"

#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMath.h>     /* For PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For LH3DRender::CreateMaterial */

#include "GJMesh.h"       /* For class GJMesh, class GJPrimitive */
#include "GJUtils.h"      /* For boundf, GJUtils::CreateSharedTexture */
#include "Player.h"       /* For class GPlayer */
#include "PSysAtomCore.h" /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"  /* For class PSysManager */
#include "PSysPCreator.h" /* For class RenderParticleGJMeshRotatingUV */
#include "PSysRules.h"    /* For class UR_RingSpin, class ZR_SurfRevol */

static const float UVTextureScale = 1.0f / 256.0f;

const float TestFunnelHeightScale = 3.0f;
const float TestFunnelParabHeightScale = 3.0f;
const float TestFunnelSpoutHeightScale = 3.0f;
const float TestFunnelSpoutHeightRate = 2.0f;
const float TestFunnelSpoutRadiusScale = 1.5f;

void TestDisk::Eval(float t, float* radius, float* height) const
{
	*radius = t;
	*height = 0.0f;
}

void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v)
{
	for (long i = 0; i < uvs->Size; i++)
	{
		(*uvs)[i].U *= scale_u;
		(*uvs)[i].V *= scale_v;
	}
}

void ZR_SurfRevol::OffsetUVs(const GJVector<UVCoord>& base, long num_u, long num_v, GJVector<UVCoord>* dest,
                             float amount) const
{
	long index = 0;
	for (long v = 0; v < num_v; v++)
	{
		float t = 1.0f - (float)v / (num_v - 1);
		float scale = t * t;
		for (long u = 0; u < num_u; u++)
		{
			(*dest)[index].U = scale * MaxUVChange * amount + base[index].U;
			index++;
		}
	}
}

void ZR_SurfRevol::OffsetVertices(const GJVector<LHPoint>& base, long num_u, long num_v, GJVector<LHPoint>* dest,
                                  float amount) const
{
	long index = 0;
	for (long v = 0; v < num_v; v++)
	{
		LHMatrix rotation;
		rotation.SetRotationY((float)v / (num_v - 1) * MaxVertexChange * amount);
		for (long u = 0; u < num_u; u++)
		{
			(*dest)[index] = base[index];
			rotation.TransformVector((*dest)[index]);
			index++;
		}
	}
}

ZR_SurfRevol::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	NeedsInit = true;
	Particle = NULL;
	Material = NULL;
	NumU = 0;
	NumV = 0;
	field_0x5c = 0;
}

ZR_SurfRevol::CollectionData::~CollectionData()
{
	if (Material != NULL)
	{
		Material->texture = NULL;
	}
}

ZR_SurfRevol::ZR_SurfRevol(PersistentOwner* owner) : AtomCreateRule(owner)
{
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x3f = true;
	MaterialUseTextureAlpha = true;
	ColorA = ColorR = ColorG = ColorB = 255;
	TextureWidth = TextureHeight = 256;
	SpeedU = 0.1f;
	SpeedV = 0.1f;
	UseLighting = true;
	NumU = 10;
	NumV = 10;
	UseSphere = true;
	ChangeSpecColor = true;
	FunctionIndex = SURF_REVOL_FUNCTION_DISK;
	SpecColorB = SpecColorG = SpecColorR = 0;
	FadeAlphas = false;
	ClampToLandscape = false;
	DoRaiseAboveLandscape = false;
	HeightAboveLandscape = 0.0f;
	RaiseAboveLandscapeRadius = 0.0f;
	MaxUVChange = 1.0f;
	MaxVertexChange = 1.0f;
	ChangeFrequency = 1.0f;
	AlphaFadeIn = 0.4f;
	AlphaFadeOut = 0.4f;
	field_0x80 = 10.0f;
	Scale = 1.0f;
}

ZR_SurfRevol::~ZR_SurfRevol() {}

bool ZR_SurfRevol::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->NeedsInit)
	{
		data->NumU = NumU;
		data->NumV = NumV;
		data->Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                            GJUtils::CreateSharedTexture(TextureFileName.c_str()));
		GJUtils::SetMaterialProperties(data->Material, *(const MaterialProperties*)&UseAdditiveAlpha);
		AtomCore* core = AtomCore::Create();
		data->Particle = NEW(776) RenderParticleGJMeshRotatingUV();
		data->Particle->FollowLandscape = ClampToLandscape;
		core->Particle = data->Particle;
		collection->InitNewAtom(core, NextGroups);
		core->Colour = LH3DColor(ColorR, ColorG, ColorB, ColorA);
		core->Specular = LH3DColor(SpecColorR, SpecColorG, SpecColorB, 0).GetColor();
		core->BaseScale *= Scale;
		FuncT* func;
		switch (FunctionIndex)
		{
		case SURF_REVOL_FUNCTION_DISK:
			func = NEW(793) TestDisk;
			break;
		case SURF_REVOL_FUNCTION_FUNNEL:
			func = NEW(796) TestFunnel;
			break;
		case SURF_REVOL_FUNCTION_FUNNEL_SPOUT:
			func = NEW(799) TestFunnelSpout;
			break;
		case SURF_REVOL_FUNCTION_FUNNEL_PARAB:
			func = NEW(802) TestFunnelParab;
			break;
		default:
			func = NEW(806) TestDisk;
			break;
		}
		LH3DColor colour(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX,
		                 LH3D_COLOR_CHANNEL_MAX);
		if (ChangeSpecColor)
		{
			GPlayer* player = collection->Manager->GetPlayer();
			if (player != NULL)
			{
				colour = player->GetPlayer3DColor();
			}
		}
		CreateSurfaceRevolution(&data->Particle->Mesh, data->NumU, data->NumV, *func, FadeAlphas, AlphaFadeIn,
		                        AlphaFadeOut, ChangeSpecColor, colour);
		if (UseLighting)
		{
			data->Particle->Mesh.ComputeNormalsFromTriangles();
		}
		GJPrimitive* primitive = data->Particle->Mesh.SubMeshes.Data[0].Primitives.Data;
		primitive->Material = data->Material;
		ScaleUVs(&primitive->UVs, TextureHeight * UVTextureScale, TextureWidth * UVTextureScale);
		data->BaseUVs = primitive->UVs;
		data->BasePositions = primitive->Positions;
		data->Particle->WrapU = TextureWidth * UVTextureScale;
		data->Particle->WrapV = TextureHeight * UVTextureScale;
		data->field_0x5c = 0;
		if (DoRaiseAboveLandscape)
		{
			if (MaxVertexChange != 0.0f)
			{
				OffsetVertices(data->BasePositions, data->NumU, data->NumV, &primitive->Positions, 1.0f);
			}
			if (MaxUVChange != 0.0f)
			{
				OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &primitive->UVs, 1.0f);
			}
			LHMatrix matrix;
			core->CalculateGlobalPos(&matrix);
			SplitTrianglesByLandscapeTriangles(matrix, &data->Particle->Mesh);
		}
	}
	if (!DoRaiseAboveLandscape)
	{
		float        wobble = (float)sin(fmod(collection->GetAge() * ChangeFrequency, TWO_PI));
		GJPrimitive* primitive = data->Particle->Mesh.SubMeshes.Data[0].Primitives.Data;
		if (MaxVertexChange != 0.0f)
		{
			OffsetVertices(data->BasePositions, data->NumU, data->NumV, &primitive->Positions, wobble);
		}
		if (MaxUVChange != 0.0f)
		{
			OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &primitive->UVs, wobble);
		}
	}
	data->Particle->NextU += PSysManager::TimeStep * SpeedU;
	data->Particle->NextV += PSysManager::TimeStep * SpeedV;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
	}
	data->NeedsInit = false;
	return true;
}

void TestFunnel::Eval(float t, float* radius, float* height) const
{
	*radius = t;
	*height = (float)sqrt(t) - 1.0f;
	*height *= TestFunnelHeightScale;
}

void TestFunnelParab::Eval(float t, float* radius, float* height) const
{
	*radius = t;
	*height = t * t - 1.0f;
	*height *= TestFunnelParabHeightScale;
}

void TestFunnelSpout::Eval(float t, float* radius, float* height) const
{
	*radius = TestFunnelSpoutRadiusScale * t;
	*height = (float)sqrt(TestFunnelSpoutHeightRate * t) - 1.0f;
	*height *= TestFunnelSpoutHeightScale;
}

bool UR_RingSpin::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	long numAtoms = collection->Atoms.Count;
	if (data->NeedsInit)
	{
		float step = 1.0f / numAtoms;
		data->NeedsInit = false;
		long index = 0;
		for (AtomCore* core = collection->Atoms.First; core != NULL; core = core->Next)
		{
			LHMatrix matrix;
			matrix.SetRotationY(index * step * PI_F);
			core->SetRotationMatrix(matrix);
			index++;
		}
	}
	float stepInverse = 1.0f / (numAtoms - 1.0f);
	float period = NRevols * AngularVelocity;
	float phase = (float)fmod(collection->GetAge(), period);
	float fraction = boundf(0.0f, PercentToUse * 0.01f, 1.0f);
	long  index = 0;
	for (AtomCore* core = collection->Atoms.First; core != NULL; core = core->Next)
	{
		float path = phase / period;
		float bend = (index * fraction * stepInverse + 1.0f) * 0.5f;
		float curve;
		if (path < 0.5f)
		{
			curve = (float)pow(path * 2.0f, (float)log(1.0f - bend) * OneOverLogHalf) * 0.5f;
		}
		else
		{
			curve = 1.0f - (float)pow(2.0f - path * 2.0f, (float)log(1.0f - bend) * OneOverLogHalf) * 0.5f;
		}
		LHMatrix matrix;
		matrix.SetIdentity();
		matrix.PostRotateY(NRevols * curve * TWO_PI);
		core->SetRotationMatrix(matrix);
		index++;
	}
	return true;
}

UR_RingSpin::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	NeedsInit = true;
}

UR_RingSpin::CollectionData::~CollectionData() {}
