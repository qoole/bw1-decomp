#ifndef BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>    /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For operator new(size_t, const char*, uint32_t) */

#include "EditorIcon.h"      /* For class EditorIconShow, EditorIconBool */
#include "EditorIconPlace.h" /* For class EditorIconPlace */

class EditorIconPDM : public EditorIconBool
{
public:
	EditorIconPlace               Place;     /* 0x150 */
	LHRegion                      PDMRegion; /* 0x170 */
	uint32_t                      field_0x180;
	bool32_t                      Open;
	LHLinkedList<EditorIconShow*> Items; /* 0x188 */

	// BW1W120 005220e0
	EditorIconPDM(const LHRegion& region, char* text, int param_3, int flags);

	// BW1W120 005222d0
	virtual int Process();
	// BW1W120 00522260
	virtual void Draw(bool32_t parent_active);
	// BW1W120 005221a0
	virtual LHRegion* GetPDMRegion() { return &PDMRegion; }
	// BW1W120 005223e0
	virtual void SetRegion(EditorIconPlace& place);

	// BW1W120 005221d0
	virtual ~EditorIconPDM();
	// BW1W120 00522610
	virtual EditorIconPDM* CreatePDM(const LHRegion& region, char* text, int param_3, int flags);

	// BW1W120 00522330
	void ProcessAtPlace(EditorIconPlace& place);
	// BW1W120 005223a0
	void UpdatePlace();
	// BW1W120 005224e0
	bool32_t HasText(const char* text);
	// BW1W120 00522530
	EditorIconPDM* AddPDM(char* text, int param_2, int param_3);
	// BW1W120 005225b0
	EditorIconShow* Add(EditorIconShow* icon);
	// BW1W120 00522650
	EditorIconPDM* FindPDM(char* text);
	// BW1W120 005226e0
	EditorIconShow* Find(char* text);
	// BW1W120 00522770
	int IsIconActive(char* text);
	// BW1W120 00522800
	int GetTotalHeight();
	// BW1W120 00522870
	void DeleteAll();
	// BW1W120 005228e0
	void Remove(EditorIconShow* icon);

	// TODO: fabricated name; the header inline that appends one show icon to the menu.
	void AddShow(const char* text)
	{
		Items.AddToEnd(NEW(43) EditorIconShow(*GetRegion(), text, 2, NULL, NULL, NULL, NULL));
	}

	void AddBool(int& value, const char* text)
	{
		Items.AddToEnd(NEW(87) EditorIconBool(*GetRegion(), value, text, NULL, 0));
	}
};
static_assert(sizeof(EditorIconPDM) == 0x190, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H */
