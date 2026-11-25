#include "Language.h"

#include <string> /* Unused here; see GameThingWithPos.h */

#include <Lionhead/LHDLL/ver1.0/LHDLL.h> /* For LHDLL */

#include "ColourConstants.h" /* For White */

GLanguage::GLanguage()
{
	Dll = NULL;
}

GLanguage::~GLanguage()
{
	if (Dll != NULL)
	{
		Dll->UnInitialise();
		Dll->UnLoad();
		Dll = NULL;
	}
}

void GLanguage::Load()
{
	Dll = LHDLL::Create("Plug Ins\\Language");
	if (Dll != NULL)
	{
		Dll->Load(NULL);
		Dll->Initialise();
	}
}
