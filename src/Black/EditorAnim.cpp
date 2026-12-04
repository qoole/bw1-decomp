#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMenu.h> /* For error_message */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "EditorAnim.h"

#include "ColourConstants.h" /* For White */

AnimEdit* AnimEdit::Create(Prss* parent, Morphable* subject, long anim_index)
{
	AnimEdit* animEdit = NEW(110) AnimEdit(subject, anim_index);
	animEdit->Parent = parent;
	animEdit->Sub = NULL;
	animEdit->Active = true;
	setfocus(animEdit);
	return animEdit;
}

void AnimEdit::SaveUndo()
{
	delete UndoAnims[EDITOR_ANIM_UNDO_COUNT - 1];
	for (int i = EDITOR_ANIM_UNDO_COUNT - 1; i > 0; i--)
	{
		UndoAnims[i] = UndoAnims[i - 1];
	}
	UndoAnims[0] = NEW(445) CAnim(Anim);
}

void AnimEdit::Undo()
{
	if (UndoAnims[0] != NULL)
	{
		delete Anim;
		Anim = NEW(453) CAnim(UndoAnims[0]);
		Subject->AnimSets[Subject->CurrentMesh].anims[AnimIndex] = Anim;
		for (int i = 0; i < EDITOR_ANIM_UNDO_COUNT - 1; i++)
		{
			UndoAnims[i] = UndoAnims[i + 1];
		}
		UndoAnims[EDITOR_ANIM_UNDO_COUNT - 1] = NULL;
	}
	else
	{
		error_message(this, "Undo buffer is empty");
	}
}

long AnimEdit::FindBone(long bone, bool32_t positions)
{
	long found = -1;
	if (!positions)
	{
		for (int i = 0; i < Anim->AngleCount; i++)
		{
			if (Anim->AngleBones[i] == bone)
			{
				found = i;
			}
		}
	}
	else
	{
		for (int j = 0; j < Anim->PositionCount; j++)
		{
			if (Anim->PositionBones[j] == bone)
			{
				found = j;
			}
		}
	}
	return found;
}

void AnimEdit::ClearUndo()
{
	for (int i = 0; i < EDITOR_ANIM_UNDO_COUNT; i++)
	{
		delete UndoAnims[i];
		UndoAnims[i] = NULL;
	}
}
