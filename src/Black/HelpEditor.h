#ifndef BW1_DECOMP_HELP_EDITOR_INCLUDED_H
#define BW1_DECOMP_HELP_EDITOR_INCLUDED_H

#include <re_common.h> /* For bool32_t */

// Forward Declares

class EditorIconPDM;
class PDMStrip;

#define HELP_EDITOR_TEXT_LENGTH 300

class HelpEditor
{
public:
	int       field_0x0;
	int       Active;  /* 0x4 */
	PDMStrip* Strip;   /* 0x8 */
	bool32_t  SetHelp; /* 0xc */

	// BW1W120 005c4320
	HelpEditor();
	// BW1W120 005c4410
	~HelpEditor();

	// BW1W120 005c4430
	void Open();
	// BW1W120 005c4440
	void Close();
	// BW1W120 005c4450
	void Process();
	// BW1W120 005c44b0
	void Draw();
	// BW1W120 005c44c0
	int GetHeight(int param_1, int param_2, int param_3);
	// BW1W120 005c44d0
	EditorIconPDM* GetPDM(int index);
};

#endif /* BW1_DECOMP_HELP_EDITOR_INCLUDED_H */
