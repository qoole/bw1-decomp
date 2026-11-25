#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include "TribeInfo.h"

#include <string.h>

GTribeInfo GTribeInfo::Infos[TRIBE_TYPE_LAST];

static float unused;

char* GTribeInfo::TribeTextArray[TRIBE_TYPE_LAST + 1] = {
	"CELTIC", "AFRICAN", "AZTEC", "JAPANESE", "INDIAN", "EGYPTIAN", "GREEK", "NORSE", "TIBETAN", "LAST_ERROR",
};

GTribeInfo* GTribeInfo::GetTribeFromText(const char* str)
{
	for (int i = 0; TribeTextArray[i][0] != '\0'; i++)
	{
		if (_stricmp(str, TribeTextArray[i]) == 0)
		{
			return &Infos[i];
		}
	}
	return NULL;
}
