#ifndef BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include "EditorIconBase.h" /* For class EditorIconBase */

// Forward Declares

class EditorIconPDM;

class PDMStrip : public EditorIconBase
{
public:
	uint8_t field_0x4[0x60];

	// BW1W120 00523800
	PDMStrip(int param_1);
	// BW1W120 00523910
	~PDMStrip();

	// BW1W120 00523860
	virtual LHRegion* GetRegion();
	// BW1W120 00523ab0
	virtual int Process();
	// BW1W120 00523bd0
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00523870
	virtual int IsActive();

	// BW1W120 00523e80
	EditorIconPDM* AddPDM(char* text, int param_2, int param_3);
	// BW1W120 00523fb0
	EditorIconPDM* FindPDM(char* text);
};
static_assert(sizeof(PDMStrip) == 0x64, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H */
