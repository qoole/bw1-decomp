#include "HelpEditor.h"

#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "EditorIconPDM.h"   /* For class EditorIconPDM */
#include "EditorIconStrip.h" /* For class PDMStrip */

__declspec(dllimport) int LHEditBox(const char* caption, const char* prompt, const char* text, int max_length,
                                    char* result);

static LHRegion HelpEditorRegion(0, 0, 90, 18);

char* HelpEditorPDMNames[] = {
	"SET>\t\t", //
};

HelpEditor::HelpEditor()
{
	Active = 0;
	SetHelp = false;
	Strip = NEW(21) PDMStrip(0);
	EditorIconPDM* pdm = Strip->AddPDM(HelpEditorPDMNames[0], 0, 0);
	if (pdm != NULL)
	{
		pdm->AddBool(SetHelp, "Set");
	}
}

HelpEditor::~HelpEditor()
{
	delete Strip;
}

void HelpEditor::Open() {}

void HelpEditor::Close() {}

void HelpEditor::Process()
{
	Active |= Strip->Process();
	if (SetHelp)
	{
		char text[HELP_EDITOR_TEXT_LENGTH + 1];
		LHEditBox("Set Help", "Prompt", "Default text", HELP_EDITOR_TEXT_LENGTH, text);
		SetHelp = false;
	}
}

void HelpEditor::Draw()
{
	Strip->Draw(false);
}

int HelpEditor::GetHeight(int param_1, int param_2, int param_3)
{
	return 20;
}

EditorIconPDM* HelpEditor::GetPDM(int index)
{
	return dynamic_cast<EditorIconPDM*>(Strip->FindPDM(HelpEditorPDMNames[index]));
}
