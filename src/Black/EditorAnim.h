#ifndef BW1_DECOMP_EDITOR_ANIM_INCLUDED_H
#define BW1_DECOMP_EDITOR_ANIM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t */
#include <string.h> /* For memset */

#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/CAnim.h>   /* For struct CAnim, CANIM_MAX_BONES */
#include <Lionhead/LH3DLib/development/LH3DMem.h> /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/Prss.h>    /* For struct Prss */
#include <re_common.h>                            /* For bool32_t */

#include "Morphable.h" /* For class Morphable */

#define EDITOR_ANIM_UNDO_COUNT 40

class AnimEdit : public Prss
{
public:
	Morphable* Subject;
	int        Axis;
	int        DragStartX;
	int        DragStartY;
	float      FramesPerSecond;
	int        FrameCount;
	int        FrameTimeTotal;
	bool32_t   IsBaseAnim;
	bool32_t   BoneSelected[CANIM_MAX_BONES];
	long       AnimIndex;
	int        Frame;
	int        SelectedBoneIndex;
	bool32_t   field_0x23c;
	bool32_t   EditPositions;
	CAnim*     UndoAnims[EDITOR_ANIM_UNDO_COUNT];
	uint8_t    field_0x2e4[0x400];
	CAnim*     Anim;
	void*      BoneBuffer;
	bool32_t   field_0x6ec;

	AnimEdit(Morphable* subject, long anim_index)
	{
		Subject = subject;
		Axis = 0;
		FramesPerSecond = 0.0f;
		FrameCount = 0;
		FrameTimeTotal = 0;
		AnimIndex = anim_index;
		Frame = 0;
		SelectedBoneIndex = 0;
		field_0x23c = true;
		EditPositions = false;
		Anim = subject->GetAnim(anim_index, 0);
		BoneBuffer = LH3DMem::Alloc(Subject->GetNumBones() * 3);
		memset(BoneSelected, 0, sizeof(BoneSelected));
		memset(UndoAnims, 0, sizeof(UndoAnims));
		field_0x6ec = true;
		IsBaseAnim = anim_index == 0;
	}

	// Static methods

	// BW1W120 0051ccfb BW1M119 inlined
	static AnimEdit* Create(Prss* parent, Morphable* subject, long anim_index);

	// Override methods

	// BW1W120 0051cde0 BW1M119 inlined
	virtual Prss* ProcessTurn();
	// BW1W120 0051d460 BW1M119 inlined
	virtual void Display();
	// BW1W120 0051de20 BW1M119 inlined
	virtual void PrssKey(LH_KEY param_1, uint16_t param_2);
	// BW1W120 0051e370 BW1M119 inlined
	virtual void ClickFunction(int param_1, int param_2, int param_3);

	// Non-virtual methods

	// BW1W120 0051dce0 BW1M119 inlined
	void SaveUndo();
	// BW1W120 0051dd60 BW1M119 inlined
	void Undo();
	// BW1W120 0051ea10 BW1M119 inlined
	long FindBone(long bone, bool32_t positions);
	// BW1W120 0051ed60 BW1M119 inlined
	void ClearUndo();
};
static_assert(sizeof(AnimEdit) == 0x6f0, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ANIM_INCLUDED_H */
