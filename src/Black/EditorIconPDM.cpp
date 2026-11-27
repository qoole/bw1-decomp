#include "EditorIconPDM.h"

#include <string.h> /* For strcmp */

#include "CellSize.h" /* For CellSize */

static float unused[2] = {0.0f, 0.0f};

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>  /* For PI_OVER_2 */

EditorIconPDM::EditorIconPDM(const LHRegion& region, char* text, int param_3, int flags)
	: EditorIconBool(LHRegion(region.X1(), region.Y1(), region.Width(), (unsigned long)TextHeight), Open, text, NULL,
                     flags)
{
	Place.SetOwner(this);
	PDMRegion = region;
	Flags = flags;
	Open = false;
}

EditorIconPDM::~EditorIconPDM()
{
	Items.DeleteAll();
}

void EditorIconPDM::Draw(bool32_t parent_active)
{
	EditorIconBool::Draw(Active | parent_active);
	if (Open)
	{
		for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
		{
			if (icon->Processed && !icon->field_0x40)
			{
				icon->Draw(parent_active);
			}
		}
	}
}

int EditorIconPDM::Process()
{
	UpdatePlace();
	int result = EditorIconBool::Process();
	if (Open)
	{
		for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
		{
			result |= icon->Process();
		}
	}
	return result;
}

void EditorIconPDM::ProcessAtPlace(EditorIconPlace& place)
{
	long height = GetPDMRegion()->Height();
	GetPDMRegion()->SetXYWH(place.X, place.Y, place.GetWidth(), height);
	Process();
	place.Y = Place.Y;
}

void EditorIconPDM::UpdatePlace()
{
	long y = GetPDMRegion()->Y1();
	long x = GetPDMRegion()->X1();
	Place.Start(x, y, GetTotalHeight());
	SetRegion(Place);
}

void EditorIconPDM::SetRegion(EditorIconPlace& place)
{
	long height = GetPDMRegion()->Height();
	GetPDMRegion()->SetXYWH(place.X, place.Y, place.GetWidth(), height);
	Place.X = place.X;
	Place.Y = place.Y;
	EditorIconShow::SetRegion(Place);
	if (Open)
	{
		Place.X += EditorIconPlace::Indent;
		for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
		{
			icon->SetRegion(Place);
		}
		Place.X -= EditorIconPlace::Indent;
	}
	place.Y = Place.Y;
}

bool32_t EditorIconPDM::HasText(const char* text)
{
	if (Text != NULL && strcmp(text, Text) == 0)
	{
		return true;
	}
	return false;
}

EditorIconPDM* EditorIconPDM::AddPDM(char* text, int param_2, int param_3)
{
	EditorIconPDM* pdm = CreatePDM(*GetPDMRegion(), text, param_2, param_3);
	if (pdm != NULL)
	{
		Items.AddToEnd(pdm);
		return pdm;
	}
	return NULL;
}

EditorIconShow* EditorIconPDM::Add(EditorIconShow* icon)
{
	Items.AddToEnd(icon);
	return icon;
}

EditorIconPDM* EditorIconPDM::CreatePDM(const LHRegion& region, char* text, int param_3, int flags)
{
	return NEW(132) EditorIconPDM(region, text, param_3, flags);
}

EditorIconPDM* EditorIconPDM::FindPDM(char* text)
{
	if (HasText(text))
	{
		return this;
	}
	for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
	{
		EditorIconPDM* pdm = dynamic_cast<EditorIconPDM*>(icon);
		if (pdm != NULL && pdm->HasText(text))
		{
			return pdm;
		}
	}
	return NULL;
}

EditorIconShow* EditorIconPDM::Find(char* text)
{
	for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
	{
		if (icon->Text != NULL && strcmp(text, icon->Text) == 0)
		{
			return icon;
		}
	}
	return NULL;
}

int EditorIconPDM::IsIconActive(char* text)
{
	for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
	{
		if (icon->Text != NULL && strcmp(text, icon->Text) == 0)
		{
			return icon->Active;
		}
	}
	return false;
}

int EditorIconPDM::GetTotalHeight()
{
	int height = GetRegion()->Height();
	if (Open)
	{
		for (EditorIconShow* icon = NULL; (icon = Items.FindNext(icon)) != NULL;)
		{
			height += icon->GetRegion()->Height();
		}
	}
	return height;
}

void EditorIconPDM::DeleteAll()
{
	Items.DeleteAll();
}

void EditorIconPDM::Remove(EditorIconShow* icon)
{
	if (icon != NULL)
	{
		Items.Remove(icon);
	}
}
