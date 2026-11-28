#include <Lionhead/LH3DLib/development/Glow.h>

#include "LH3DAtmos.h"
#include "LH3DMath.h"
#include "LH3DMesh.h"
#include "LH3DObject.h"
#include "LH3DTech.h"
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <math.h>

#define GLOW_SPRITE_FRAME 22
static const float GLOW_UV_PHASE = 52.0f;
static const float GLOW_UV_OFFSET = 0.375f;
static const float GLOW_CONE_HALF_ANGLE = DEGREES_TO_RADIANS * 0.5f;

#pragma optimize("y", off)
int AEChurchLight::AddUniqueEdge(unsigned char* seen, int* edges, int count, int a, int b)
{
	if (a == b)
	{
		return count;
	}
	if (a > b)
	{
		int swap = a;
		a = b;
		b = swap;
	}
	unsigned int difference = b - a;
	unsigned int hash = (((difference << 9) | (difference >> 5)) ^ a) & 0x3fff;
	if (seen[hash]++ != 0)
	{
		return count;
	}
	edges[count * 2] = a;
	edges[count * 2 + 1] = b;
	return count + 1;
}
#pragma optimize("", on)

void AEChurchLight::MirrorVertices(float height)
{
	LHPoint* vertex = Vertices;
	for (int i = 0; i < PairCount; i++, vertex += 2)
	{
		vertex[0].y = height - vertex[0].y;
		vertex[1].y = height - vertex[1].y;
	}
}

void AEChurchLight::SetSphere(float radius, LHPoint* centre)
{
	if (centre != NULL)
	{
		Centre = *centre;
	}
	if (radius != 0.0f)
	{
		Radius = radius;
	}
	LHPoint* vertex = Vertices;
	for (int i = 0; i < PairCount; i++, vertex += 2)
	{
		LHPoint offset = vertex[0] - Centre;
		float   scale = Radius / offset.GetNorme();
		offset = (vertex[0] - Centre) * scale;
		vertex[1] = vertex[0] + offset;
	}
}

void AEChurchLight::DrawLight()
{
	int remaining = VertexCount / 4;
	int first = 0;
	while (remaining != 0)
	{
		int count = remaining;
		if (count > QuadsPerDraw)
		{
			count = QuadsPerDraw;
		}
		LH3DTech::Draw3DWorldTriangle(count * 4, Vertices + first * 4, Colours + first * 4, UVs + first * 8, count * 2,
		                              Indices, Material, false);
		first += count;
		remaining -= count;
	}
}

void VolLightManager::Init(LH3DObject* object, float scale)
{
	LightCount = 0;
	if (object == NULL)
	{
		return;
	}
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL || !mesh->IsContainsNameData())
	{
		return;
	}
	SubmeshNameData* names = (SubmeshNameData*)mesh->GetNameData();
	int              i;
	for (i = 0; i < (int)names->Count; i++)
	{
		if (names->Names[i].LightFlags & 1)
		{
			LightCount++;
		}
	}
	Lights = new AEChurchLight[LightCount];
	int light = 0;
	for (i = 0; i < (int)names->Count; i++)
	{
		if (names->Names[i].LightFlags & 1)
		{
			LHMatrix* matrix = &object->matrix;
			LHPoint   local = names->Names[i].LightPosition;
			LHPoint   position;
			LHMATRIX_TRANSFORM_POINT(position, local, *matrix);
			Lights[light].Build(matrix, mesh->GetListPtrSubmesh()[i], 0x80808080, position,
			                    scale * names->Names[i].LightRadius * 0.55f);
			light++;
		}
	}
}

AEChurchLight::AEChurchLight()
{
	field_0x0 = 0;
}

GlowManager::GlowManager()
{
	Sprite = LH3DOrientSprite::Create(1, true);
	GlowTime = 0.0f;
	Sprite->SetSpecular(LH3DColor(0));
	Sprite->material = LH3DAtmos::mat1;
	Sprite->SetFrame(GLOW_SPRITE_FRAME);
	GlowData = NULL;
	GlowCount = 0;
	Colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	Points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	UVs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];
	Indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
}

GlowManager::~GlowManager()
{
	Sprite->Release();
	delete GlowData;
}

void GlowManager::Load(char* path)
{
	unsigned int length;
	LHFileLength(path, &length);
	delete GlowData;
	GlowData = new char[length];
	LHLoadData(path, GlowData, length, NULL);
	GlowCount = *(int*)((char*)GlowData + length - 4);
}

int GlowManager::ColourChannel(float value)
{
	int channel = (int)(value * 128.0f);
	if (channel > 255)
	{
		return 255;
	}
	return channel < 0 ? 0 : channel;
}

static float GlowSin(float angle)
{
	return (float)sin(angle);
}

void GlowManager::DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size)
{
	Sprite->SetSize(size * 2.0f);
	Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
	Sprite->colour = colour;
	Sprite->SetPosition(point);
	Sprite->Draw();
}

void GlowManager::Draw(LH3DObject* object, float scale, bool draw_cones)
{
	GlowInfo* info = (GlowInfo*)GlowData;
	if (info != NULL)
	{
		VertexCount = 16;
		IndexCount = 48;
		for (int i = 0; i < 8; i++)
		{
			int next = ((i + 1) % 8) * 2;
			Indices[i * 6] = i * 2;
			Indices[i * 6 + 1] = i * 2 + 1;
			Indices[i * 6 + 2] = next + 1;
			Indices[i * 6 + 3] = next + 1;
			Indices[i * 6 + 4] = next;
			Indices[i * 6 + 5] = i * 2;
			UVs[i * 4] = 0.0625f;
			UVs[i * 4 + 1] = 0.0625f;
			UVs[i * 4 + 2] = 0.0625f;
			UVs[i * 4 + 3] = 0.0625f;
		}
		LHMatrix* objectMatrix = &object->matrix;
		for (int glow = 0; glow < GlowCount; glow++)
		{
			float   size = info->Colour.GetNorme() * info->Intensity * scale * 0.05f;
			LHPoint position = info->Position;
			Sprite->pos.x = objectMatrix->m[0] * position.x + objectMatrix->m[3] * position.y +
			                objectMatrix->m[6] * position.z + objectMatrix->m[9];
			Sprite->pos.y = objectMatrix->m[7] * position.z + objectMatrix->m[4] * position.y +
			                objectMatrix->m[1] * position.x + objectMatrix->m[10];
			Sprite->pos.z = objectMatrix->m[8] * position.z + objectMatrix->m[5] * position.y +
			                objectMatrix->m[2] * position.x + objectMatrix->m[11];
			Sprite->SetSize(size * 2.0f);
			if (info->Flags & 8)
			{
				Sprite->Flags |= LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
				LHMatrix matrix = info->Matrix;
				matrix.PostMultiply(*objectMatrix);
				Sprite->matrix = matrix;
			}
			else
			{
				Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
			}
			unsigned long colour = (0xff00 + ColourChannel(info->Colour.x)) << 8;
			colour = (colour + ColourChannel(info->Colour.y)) << 8;
			colour += ColourChannel(info->Colour.z);
			Sprite->colour = colour;
			Sprite->Draw();
			Sprite->colour = ((colour >> 1) & 0x7f7f7f) + 0xff808080;
			Sprite->SetSize(size * 1.2f);
			Sprite->Draw();
			if (info->Type == 1 && draw_cones && (info->Flags & 1))
			{
				unsigned long coneColour = (0xff00 + ColourChannel(info->Colour.x * 0.5f)) << 8;
				coneColour = (coneColour + ColourChannel(info->Colour.y * 0.5f)) << 8;
				coneColour += ColourChannel(info->Colour.z * 0.5f);
				LHPoint*   points = Points;
				float*     uvs = UVs;
				LH3DColor* colours = Colours;
				LHMatrix   matrix = info->Matrix;
				matrix.PostMultiply(*objectMatrix);
				float radius = (float)tan(GLOW_CONE_HALF_ANGLE * info->Angle) * info->Depth;
				GlowTime += LH3DTech::GetGameTimeInc() * 0.001f;
				float phase = GlowTime * 0.1f;
				for (int j = 0; j < 8; j++)
				{
					float   angle = j * QUARTER_PI_F;
					float   s = (float)sin(angle);
					float   c = (float)cos(angle);
					LHPoint far_point(s * radius, c * radius, -info->Depth);
					LHMATRIX_TRANSFORM_POINT(*points, far_point, matrix);
					points++;
					LHPoint near_point(s * size * (float)0.2, c * size * (float)0.2, 0.0f);
					LHMATRIX_TRANSFORM_POINT(*points, near_point, matrix);
					points++;
					*(unsigned long*)colours = 0xff000000;
					colours++;
					*(unsigned long*)colours = coneColour;
					colours++;
					*uvs++ = GlowSin(phase) * 0.1f + 0.625f;
					*uvs++ = GlowSin(23.0f - s) * 0.1f + GLOW_UV_OFFSET;
					*uvs++ = GlowSin(GLOW_UV_PHASE - s * 1.01f) * 0.1f + 0.625f;
					*uvs++ = GlowSin(s * 0.995f + 63.0f) * 0.1f + GLOW_UV_OFFSET;
					phase += QUARTER_PI_F;
				}
				LH3DTech::Draw3DWorldTriangle(VertexCount, Points, Colours, UVs, IndexCount / 3, Indices,
				                              LH3DAtmos::mat1, false);
			}
			info = (GlowInfo*)((char*)info + info->Size);
		}
	}
}
