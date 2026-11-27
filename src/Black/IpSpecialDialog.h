#ifndef BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H
#define BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "DialogBoxBase.h" /* For struct DialogBoxBase */

struct SetupButton;
struct SetupEdit;
struct SetupStaticText;

enum IP_SPECIAL_DIALOG_MODE
{
	IP_SPECIAL_DIALOG_MODE_TEXT_REPLY = -2,
	IP_SPECIAL_DIALOG_MODE_YES_NO = -1,
	IP_SPECIAL_DIALOG_MODE_IP_ADDRESS = 0,
};

enum IP_SPECIAL_DIALOG_CONTROL_ID
{
	IP_SPECIAL_DIALOG_CONTROL_ID_YES = 2000,
	IP_SPECIAL_DIALOG_CONTROL_ID_NO,
	IP_SPECIAL_DIALOG_CONTROL_ID_REPLY,
	IP_SPECIAL_DIALOG_CONTROL_ID_MESSAGE,
};

class IPSpecialDialog : public DialogBoxBase
{
public:
	// Descriptive singleton name.
	// BW1W120 00d189c8
	static IPSpecialDialog* Instance;
	IP_SPECIAL_DIALOG_MODE  Mode;
	SetupButton*            YesButton;
	SetupButton*            NoButton;
	SetupEdit*              ReplyEdit;
	SetupStaticText*        MessageText;
	bool                    JoinedRoom;

	// BW1W120 005dd460 BW1M119 01107f20
	IPSpecialDialog();
	// BW1W120 005dd490 BW1M119 01107e90
	~IPSpecialDialog();
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 inlined
	wchar_t* GetReplyText();
	// BW1W120 005dd670 BW1M119 01107380
	static void __stdcall ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y);
	// Override methods

	// BW1W120 005dd4a0 BW1M119 01107cc0
	virtual void Init(uint32_t width, uint32_t height,
	                  void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int));
	// BW1W120 005dd620 BW1M119 01107c70
	virtual void Destroy();
	// Ninth vtable slot.
	// BW1W120 005dd630 BW1M119 01107bd0
	virtual void InitControls();
};

static_assert(sizeof(IPSpecialDialog) == 0x28, "IPSpecialDialog size is incorrect");

// BW1W120 005dd370 BW1M119 01107fa0
void TimIPSpecial(wchar_t* text, void* data);

#endif /* BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H */
