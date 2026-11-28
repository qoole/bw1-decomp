#define BW1_MORPHABLE_OBJECT_MEMBERS

struct LH3DMaterial;
struct LH3DTexture;

LH3DMaterial* HairMaterial;

static LH3DTexture* HairTexture;

#include "GameTimeConstants.h"
#include "CreatureAnimInfo.h" /* For struct AnimInfo */
#include "Morphable.h"

#include "ColourConstants.h" /* For White */

#include <math.h>    /* For fabs */
#include <string.h>  /* For strcat, strcpy */
#include <windows.h> /* For min */

#include <Lionhead/LH3DLib/development/CAnim.h>             /* For struct CAnim */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>          /* For struct LH3DAnimSet */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DHair.h>          /* For struct LH3DHair */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For LH3DObject::Create */
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>    /* For LH3DObjectHair */
#include <Lionhead/LHFile/ver3.0/LHFile.h>                  /* For LHFile */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>          /* For LHReleasedFile */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>    /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DRender.h>    /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>   /* For LH3DTexture::Create */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>              /* For LH_MOUSE_IMAGE_TYPE_HIDDEN */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>             /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                /* For NEW */

#include "FrontEnd.h"  /* For FrontEnd::SetCursorOn */
#include "HairGroup.h" /* For struct HairGroup */

static char morphableErrorMessage[0x100];

struct Morphable_field_0x4314_t
{
	int                       Type;
	int                       Time;
	int                       Sound;
	int                       Param;
	Morphable_field_0x4314_t* Next;
};

LH3DAnimSet::LH3DAnimSet()
{
	for (int i = 0; i < 0xe8; i++)
	{
		loaded[i] = 0;
		offset[i] = 0;
		anims[i] = NULL;
	}
}

LH3DAnimSet::~LH3DAnimSet()
{
	for (int i = 0; i < 0xe8; i++)
	{
		delete anims[i];
	}
}

void morphable_error(char* message, char* detail)
{
	strcpy(morphableErrorMessage, message);
	strcat(morphableErrorMessage, detail);
}

Morphable::~Morphable()
{
	int i;
	int j;
	int k;
	DynamicShadow->Release();
	delete L3dHairGroup;
	for (i = 0; i < 8; i++)
	{
		if (meshes[i])
		{
			meshes[i]->Release();
			meshes[i] = NULL;
		}
	}
	if (TransformedMatrices)
	{
		delete TransformedMatrices;
	}
	if (BaseMatrices)
	{
		delete BaseMatrices;
	}
	if (InverseBaseMatrices)
	{
		delete InverseBaseMatrices;
	}
	for (j = 0; j < MORPHABLE_ANIM_COUNT; j++)
	{
		Morphable_field_0x4314_t* event = field_0x4314[j];
		while (event)
		{
			Morphable_field_0x4314_t* current = event;
			event = event->Next;
			delete current;
		}
	}
	for (k = 0; k < HairGroupCount; k++)
	{
		HairGroup* group = HairGroups[k];
		if (group)
		{
			delete[] group->hairs;
			delete group;
		}
		HairGroups[k] = NULL;
	}
}

void Morphable::MorphInit(LHPoint& point, long param_3, void* param_4)
{
	DynamicShadow = (LH3DComplexObject*)LH3DObject::Create(LH3DObject::COMPLEX);
	DynamicShadow->SetDynamicLighting(true);
	field_0x4 = (uintptr_t)param_4;
	L3dHairGroup = NEW(110) LH3DObjectHair;
	L3dHairGroup->Init(0, NULL);
	DynamicShadow->hair = L3dHairGroup;
	NumBoneMatrices = 0;
	position.x = point.x;
	position.y = point.y;
	position.z = point.z;
	field_0x88 = param_3;
	Inactive = true;
	Heading = 0.0f;
	field_0xa0 = 0.0f;
	EvilGood = 0.0f;
	field_0xa8 = 0.0f;
	ThinFat = 0.0f;
	field_0xb0 = 0.0f;
	WeakStrong = 0.0f;
	field_0x8c = 0.0f;
	field_0x4824 = 1;
	HairGroupCount = 0;
	Size1 = 1.0f;
	CurrentMesh = -1;
	frame = NULL;
	BaseMatrices = NULL;
	InverseBaseMatrices = NULL;
	TransformedMatrices = NULL;
	int i;
	for (i = 0; i < 8; i++)
	{
		meshes[i] = NULL;
		names[i].string[0] = '\0';
	}
	for (i = 0; i < 4; i++)
	{
		CycleAnim[i] = NULL;
		CycleTime[i] = 0;
		CycleWeight[i] = 0.0f;
	}
	for (i = 0; i < MORPHABLE_ANIM_COUNT; i++)
	{
		field_0x4314[i] = NULL;
	}
	NumSoundEffects = 0;
	field_0x4830 = 0;
	CycleWeight[0] = 1.0f;
}

uint32_t Morphable::AddHairGroup()
{
	if (HairGroupCount < 8)
	{
		HairGroups[HairGroupCount] = NEW(155) HairGroup;
		HairGroups[HairGroupCount]->Init(0x14);
		HairGroupCount++;
		L3dHairGroup->Init(HairGroupCount, HairGroups);
		DynamicShadow->hair = L3dHairGroup;
		return true;
	}
	return false;
}

void Morphable::RemoveHairGroup(int index)
{
	HairGroup* group = HairGroups[index];
	if (group)
	{
		delete[] group->hairs;
		delete group;
	}
	HairGroups[index] = NULL;
	HairGroupCount--;
	if (HairGroupCount != 0)
	{
		HairGroups[index] = HairGroups[HairGroupCount];
	}
	L3dHairGroup->Init(HairGroupCount, HairGroups);
	if (HairGroupCount == 0)
	{
		DynamicShadow->hair = NULL;
	}
}

void Morphable::ToggleHair()
{
	field_0x4824 ^= 1;
	for (int i = 0; i < HairGroupCount; i++)
	{
		if (field_0x4824)
		{
			HairGroups[i]->field_0x0 = HairGroups[i]->Count0x5c != 0;
		}
		else
		{
			HairGroups[i]->field_0x0 = false;
		}
	}
}

void Morphable::SetActive()
{
	Inactive = false;
	if (field_0x88 == 1)
	{
		LHSys::TheSystem.mouse.SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, 0);
	}
}

void Morphable::SetInactive()
{
	Inactive = true;
	CycleTime[0] = 0;
	CycleWeight[0] = 1.0f;
	for (int i = 0; i < 3; i++)
	{
		CycleAnim[i + 1] = NULL;
		CycleWeight[i + 1] = 0.0f;
	}
	if (field_0x88 == 1)
	{
		FrontEnd::SetCursorOn();
	}
}

void Morphable::SetCycleAnim(long anim)
{
	if (anim == -1)
	{
		CycleAnim[0] = NULL;
		return;
	}
	CycleAnim[0] = GetAnim(anim, 0);
	CycleWeight[0] = 1.0f;
}

CAnim* Morphable::GetAnimIfValid(long anim)
{
	if (anim == -1)
	{
		return NULL;
	}
	return GetAnim(anim, 0);
}

void Morphable::AddSoundEvent(float fraction, int sound, int param, bool flag)
{
	if (NumSoundEffects == 16)
	{
		return;
	}
	int      i = 0;
	bool32_t found = false;
	while (i < NumSoundEffects && !found)
	{
		if (fraction > SoundEffects[i].Fraction)
		{
			i++;
		}
		else
		{
			found = true;
		}
	}
	for (int j = NumSoundEffects; j > i; j--)
	{
		SoundEffects[j] = SoundEffects[j - 1];
	}
	MorphableSoundEffect* effect = &SoundEffects[i];
	effect->Fraction = fraction;
	effect->Sound = sound;
	effect->Param = param;
	effect->Flag = flag;
	NumSoundEffects++;
}

void Morphable::CheckSounds(long anim, long old_time, long new_time)
{
	if (old_time == new_time)
	{
		return;
	}
	for (Morphable_field_0x4314_t* event = field_0x4314[anim]; event; event = event->Next)
	{
		if (event->Time >= old_time && event->Time < new_time)
		{
			switch (event->Type)
			{
			case 0:
			case 2:
				AddSoundEvent((float)(event->Time - old_time) / (new_time - old_time), event->Sound, event->Param,
				              event->Type == 2);
				break;
			case 1:
				HairGroups[event->Sound]->field_0x0 = event->Param == 0;
				break;
			}
		}
	}
}

long Morphable::AdvanceCyclic(long anim, long time, long delta)
{
	CAnim* animation = GetAnim(anim, 0);
	long   newTime = time + delta;
	if (delta == 0)
	{
		return time;
	}
	CheckSounds(anim, time, newTime);
	if (newTime >= animation->Duration)
	{
		newTime -= animation->Duration;
		if (newTime > 0)
		{
			CheckSounds(anim, time - animation->Duration, newTime);
		}
	}
	if (newTime >= animation->Duration)
	{
		newTime = animation->Duration - 1;
	}
	return newTime;
}

long Morphable::AdvanceSimple(long anim, long time, long delta)
{
	CAnim* animation = GetAnim(anim, 0);
	long   newTime = min(animation->Duration, time + delta);
	CheckSounds(anim, time, newTime);
	return newTime;
}

void Morphable::LoadAllAndClose()
{
	for (int set = 1; set < 6; set++)
	{
		for (int i = 0; i < MORPHABLE_ANIM_COUNT; i++)
		{
			if (AnimSets[set].loaded[i] == 1)
			{
				if (file.FileMode == LH_FILE_READ_ONLY && file.SegmentOpenFlag &&
				    AnimSets[set].offset[i] < file.SegmentSize)
				{
					file.SetLHFilePointer(file.SegmentName, AnimSets[set].offset[i]);
				}
				AnimSets[set].anims[i] = NEW(541) CAnim;
				AnimSets[set].anims[i]->ReadBinary(&file);
				AnimSets[set].loaded[i] = 2;
			}
		}
	}
	file.CloseSegment();
	file.Close();
}

void Morphable::SetAnimTime(int anim, int time)
{
	for (int i = 0; i < 6; i++)
	{
		CAnim* animation = GetSetAnim(anim, i, 0);
		if (animation)
		{
			animation->Duration = time;
		}
	}
}

void Morphable::SetPos(const LHPoint& pos)
{
	position.x = pos.x;
	position.y = pos.y;
	position.z = pos.z;
	LH3DMapCoords coords(position.x, position.z);
	position.y = LH3DIsland::GetAltitude(coords);
}

uint32_t Morphable::LoadExtraTexture()
{
	if (HairTexture)
	{
		return false;
	}
	HairTexture = LH3DTexture::Create("data\c_ape_hair.raw", 0x41, -1, NULL);
	if (!HairTexture)
	{
		return false;
	}
	if (HairMaterial)
	{
		delete HairMaterial;
	}
	HairMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, HairTexture);
	if (!HairMaterial)
	{
		return false;
	}
	HairMaterial->AlphaReference = 0x32;
	return true;
}

void Morphable::UpdateMorphing()
{
	if ((float)fabs(EvilGood - field_0xa0) >= 0.03f)
	{
		field_0xa0 = EvilGood;
		field_0xa8 = ThinFat;
		field_0xb0 = WeakStrong;
		MorphTexture();
		MorphAnims();
		MorphVertices();
		return;
	}
	if ((float)fabs(ThinFat - field_0xa8) >= 0.03f)
	{
		field_0xa8 = ThinFat;
		field_0xb0 = WeakStrong;
		MorphAnims();
		MorphVertices();
		return;
	}
	if ((float)fabs(WeakStrong - field_0xb0) >= 0.03f)
	{
		field_0xb0 = WeakStrong;
		MorphVertices();
	}
}

CAnim* Morphable::GetAnim(long anim_index, long param_3)
{
	if (CurrentMesh == 6 || CurrentMesh == 7)
	{
		return GetSetAnim(anim_index, 1, param_3);
	}
	return GetSetAnim(anim_index, CurrentMesh, param_3);
}

uint32_t LH3DAnimSet::ReadBinaryOld(LHFile* file, AnimInfo* info, AnimInfo* other_info)
{
	int index = 0;
	for (int category = 0; category < info->CategoryCount; category++)
	{
		for (int i = 0; i < info->Categories[category].AnimationCount; i++)
		{
			if (category < other_info->CategoryCount && i < other_info->Categories[category].AnimationCount)
			{
				long value = file->ReadLong();
				if (value)
				{
					loaded[index] = 2;
					offset[index] = value;
					anims[index] = NEW(1480) CAnim;
					anims[index]->ReadBinary(file);
					if (info->Categories[category].AnimationType[i] & 1)
					{
						anims[index]->Cyclic = true;
					}
					if (info->Categories[category].AnimationType[i] & 2)
					{
						anims[index]->Cyclic = false;
					}
				}
				else
				{
					anims[index] = NULL;
					loaded[index] = 0;
					offset[index] = 0;
				}
			}
			else
			{
				anims[index] = NULL;
				loaded[index] = 0;
				offset[index] = 0;
			}
			index++;
		}
	}
	return true;
}

uint32_t LH3DAnimSet::ReadBinaryNew(LHFile* file, AnimInfo* info, AnimInfo* other_info)
{
	int index = 0;
	for (int category = 0; category < info->CategoryCount; category++)
	{
		for (int i = 0; i < info->Categories[category].AnimationCount; i++)
		{
			if (category < other_info->CategoryCount && i < other_info->Categories[category].AnimationCount)
			{
				long value = file->ReadLong();
				anims[index] = NULL;
				if (value)
				{
					loaded[index] = 1;
					offset[index] = value;
				}
				else
				{
					loaded[index] = 0;
					offset[index] = 0;
				}
			}
			else
			{
				anims[index] = NULL;
				loaded[index] = 0;
				offset[index] = 0;
			}
			index++;
		}
	}
	long end = file->ReadLong();
	if (file->FileMode == LH_FILE_READ_ONLY && file->SegmentOpenFlag && (uint32_t)end < file->SegmentSize)
	{
		file->SetLHFilePointer(file->SegmentName, end);
	}
	return true;
}

void LH3DAnimSet::WriteBinary(LHFile* file, long count, CAnim* anim)
{
	int offset = (!file->SegmentOpenFlag ? 3 : file->CurrentFileOffset - file->SegmentOffset) + count * 4 + 4;
	int i;
	for (i = 0; i < count; i++)
	{
		if (loaded[i])
		{
			file->WriteLong(offset);
			if (i != 0)
			{
				CAnim* copy = NEW(1564) CAnim(anims[i], anim->frames[0]);
				anims[i]->Release();
				anims[i] = copy;
			}
			offset += anims[i]->GetWriteSize();
		}
		else
		{
			file->WriteLong(0);
		}
	}
	file->WriteLong(offset);
	for (i = 0; i < count; i++)
	{
		if (loaded[i])
		{
			anims[i]->WriteBinary(file);
		}
	}
}
