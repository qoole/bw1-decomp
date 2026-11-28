#include "LH3DHair.h"

#include <string.h> /* For memcpy */

#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For LHFile */

#include "LH3DObjectHair.h"  /* For LH3DObjectHair */
#include <Black/HairGroup.h> /* For HairGroup */

#define HAIR_MAX_ANGLE                     1.5707964f
#define HAIR_CLAMP_RANGE(value, low, high) ((value) > (low) ? ((value) < (high) ? (value) : (high)) : (low))
#define HAIR_CLAMP_UNIT(value)             HAIR_CLAMP_RANGE(value, 0.0f, 1.0f)
#define HAIR_CLAMP_ANGLE(value)                                                                                        \
	((value) > -HAIR_MAX_ANGLE ? ((value) < HAIR_MAX_ANGLE ? (value) : HAIR_MAX_ANGLE) : -HAIR_MAX_ANGLE)

LH3DHair::LH3DHair()
{
	Points = NULL;
	for (int i = 0; i < 3; i++)
	{
		Angles[2][i] = 0.0f;
		Angles[1][i] = 0.0f;
		Angles[0][i] = 0.0f;
	}
	Flags = 0;
}

uint32_t LH3DHair::GetFirstFlag() const
{
	return Flags & LH3D_HAIR_FLAG_FIRST;
}

void LH3DHair::ToggleFirstFlag()
{
	Flags ^= LH3D_HAIR_FLAG_FIRST;
}

void LH3DHair::SetSecondFlag()
{
	Flags |= LH3D_HAIR_FLAG_SECOND;
}

void LH3DHair::ClearSecondFlag()
{
	Flags &= 0xfffd;
}

float LH3DHair::BlendFloat(const float* values) const
{
	return hair_group->BlendFloat(values);
}

void LH3DHair::Init(const MeshIntersect* source, HairGroup* group)
{
	hair_group = group;
	intersect = *source;
	int count = group->PointsPerHair * 3;
	Points = new LHPoint[count];
	for (int i = 0; i < count; i++)
	{
		LHPoint* point = &Points[i];
		point->z = 0.0f;
		point->y = 0.0f;
		point->x = 0.0f;
	}
}

void LH3DHair::SetFirstAngle(float angle)
{
	Angles[0][hair_group->Axis] = HAIR_CLAMP_ANGLE(angle);
}

void LH3DHair::SetSecondAngle(float angle)
{
	Angles[1][hair_group->Axis] = HAIR_CLAMP_ANGLE(angle);
}

void LH3DHair::SetThirdAngle(float angle)
{
	Angles[2][hair_group->Axis] = HAIR_CLAMP_ANGLE(angle);
}

void LH3DHair::ReadBinary(LHFile* file, int param_3, int point_count, HairGroup* group)
{
	Flags = file->ReadLong();
	intersect.ReadBinary(file);
	for (int i = 0; i < 3; i++)
	{
		Angles[0][i] = file->ReadFloat();
		Angles[1][i] = file->ReadFloat();
		Angles[2][i] = file->ReadFloat();
	}
	Points = new LHPoint[point_count * 3];
	hair_group = group;
}

void LH3DHair::WriteBinary(LHFile* file)
{
	file->WriteLong(Flags);
	intersect.WriteBinary(file);
	for (int i = 0; i < 3; i++)
	{
		file->WriteFloat(Angles[0][i]);
		file->WriteFloat(Angles[1][i]);
		file->WriteFloat(Angles[2][i]);
	}
}

void HairGroup::Init(int param_1)
{
	hairs = NULL;
	HairCount = 0;
	Active = true;
	PointsPerHair = 6;
	field_0x60 = 1;
	for (int i = 0; i < 3; i++)
	{
		field_0x20[i] = 0x80;
		field_0x14[i] = 0x80;
		field_0x8[i] = 0x80;
		field_0x2c[i] = 0.5f;
		field_0x44[i] = 0.5f;
		field_0x38[i] = 0.125f;
		field_0x50[i] = 0.05f;
	}
	Axis = 0;
	Blend = 0.0f;
}

void HairGroup::AddHair(const MeshIntersect* source)
{
	LH3DHair* new_hairs = new LH3DHair[HairCount + 1];
	if (HairCount != 0)
	{
		memcpy(new_hairs, hairs, HairCount * sizeof(LH3DHair));
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Points = NULL;
		}
		delete[] hairs;
	}
	hairs = new_hairs;
	new_hairs[HairCount].Init(source, this);
	HairCount++;
}

void HairGroup::DeleteHair(int index)
{
	if (HairCount == 0)
	{
		return;
	}
	if (HairCount == 1)
	{
		delete[] hairs;
		HairCount = 0;
		return;
	}
	LH3DHair* new_hairs = new LH3DHair[HairCount - 1];
	int       j = 0;
	for (int i = 0; i < HairCount; i++)
	{
		if (i != index)
		{
			new_hairs[j] = hairs[i];
			hairs[i].Points = NULL;
			j++;
		}
	}
	delete[] hairs;
	hairs = new_hairs;
	HairCount--;
}

void HairGroup::Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material)
{
	Mesh = mesh;
	Height = height;
	Material = material;
	if (Active)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Update(time_step);
		}
	}
}

void HairGroup::Draw()
{
	if (Active && PointsPerHair)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Draw();
		}
	}
}

void HairGroup::ReallocPoints()
{
	for (int i = 0; i < HairCount; i++)
	{
		delete hairs[i].Points;
		hairs[i].Points = new LHPoint[PointsPerHair * 3];
	}
}

void HairGroup::SetField60(int value)
{
	if (value >= 0)
	{
		field_0x60 = value;
	}
}

void HairGroup::SetPointsPerHair(int count)
{
	if (count >= 2 && count <= 11)
	{
		PointsPerHair = count;
	}
	ReallocPoints();
}

void HairGroup::SetParamC(float value)
{
	field_0x44[Axis] = HAIR_CLAMP_UNIT(value);
}

void HairGroup::SetParamD(float value)
{
	field_0x50[Axis] = HAIR_CLAMP_UNIT(value);
}

void HairGroup::SetParamA(float value)
{
	field_0x2c[Axis] = HAIR_CLAMP_UNIT(value);
}

void HairGroup::SetParamB(float value)
{
	field_0x38[Axis] = HAIR_CLAMP_RANGE(value, 0.0f, 0.25f);
}

void HairGroup::SetColourA(float value)
{
	field_0x8[Axis] = (int)HAIR_CLAMP_RANGE(value, 0.0f, 255.0f);
}

void HairGroup::SetColourB(float value)
{
	field_0x14[Axis] = (int)HAIR_CLAMP_RANGE(value, 0.0f, 255.0f);
}

void HairGroup::SetColourC(float value)
{
	field_0x20[Axis] = (int)HAIR_CLAMP_RANGE(value, 0.0f, 255.0f);
}

void HairGroup::WriteBinary(LHFile* file)
{
	int i;
	file->WriteLong(0);
	file->WriteLong(HairCount);
	file->WriteLong(PointsPerHair);
	file->WriteLong(field_0x60);
	for (i = 0; i < 3; i++)
	{
		file->WriteLong(field_0x8[i]);
		file->WriteLong(field_0x14[i]);
		file->WriteLong(field_0x20[i]);
		file->WriteFloat(field_0x2c[i]);
		file->WriteFloat(field_0x38[i]);
		file->WriteFloat(field_0x44[i]);
		file->WriteFloat(field_0x50[i]);
	}
	for (i = 0; i < HairCount; i++)
	{
		hairs[i].WriteBinary(file);
	}
}

void HairGroup::ReadBinary(LHFile* file)
{
	int  i;
	long version = file->ReadLong();
	HairCount = file->ReadLong();
	PointsPerHair = file->ReadLong();
	field_0x60 = file->ReadLong();
	for (i = 0; i < 3; i++)
	{
		field_0x8[i] = file->ReadLong();
		field_0x14[i] = file->ReadLong();
		field_0x20[i] = file->ReadLong();
		field_0x2c[i] = file->ReadFloat();
		field_0x38[i] = file->ReadFloat();
		field_0x44[i] = file->ReadFloat();
		field_0x50[i] = file->ReadFloat();
	}
	hairs = new LH3DHair[HairCount];
	for (i = 0; i < HairCount; i++)
	{
		hairs[i].ReadBinary(file, version, PointsPerHair, this);
	}
	Active = PointsPerHair != 0;
}

void LH3DObjectHair::Init(int count, HairGroup** groups)
{
	HairCount = count;
	hairs = groups;
}

void LH3DObjectHair::Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material)
{
	for (int i = 0; i < HairCount; i++)
	{
		hairs[i]->Update(mesh, time_step, height, material);
	}
}

void LH3DObjectHair::Draw() const
{
	for (int i = 0; i < HairCount; i++)
	{
		hairs[i]->Draw();
	}
}
