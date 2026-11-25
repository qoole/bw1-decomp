#include <string.h> /* For strcmp, strcpy, strlen */
#include "ExtraFeatures.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h> /* For RegistryRetrieveString, RegistryRetrieveVal */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>  /* For LHVersion::EncryptBlock */
#include "Game.h"

#define BWSETUP_REGISTRY_KEY         "Software\\Lionhead Studios Ltd\\Black & White\\BWSetup"
#define CURRENT_VERSION_REGISTRY_KEY "Software\\Microsoft\\Windows\\CurrentVersion"
#define FEATURE_KEY_DATA_SIZE        1200

char* FeatureRegistryKey = BWSETUP_REGISTRY_KEY;
char* ProductIdRegistryKey = CURRENT_VERSION_REGISTRY_KEY;

FeatureTableEntry FeatureTable[] = {
	{"BWMP3Player", true},          //
	{"CreatureMusicMood", false},   //
	{"CreatureDanceLineIn", false}, //
	{"football", false},            //
	{"IntelP4", true},              //
};

bool BWCheckFeatureIsEnabled(char* feature)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(FeatureTable); i++)
	{
		if (strcmp(feature, FeatureTable[i].Name) == 0)
		{
			return BWCheckFeatureIsEnabled(&FeatureTable[i]);
		}
	}
	return false;
}

bool BWCheckFeatureIsEnabled(FeatureTableEntry* entry)
{
	char          productId[255] = {0};
	unsigned long productIdSize = sizeof(productId);
	uint32_t      checksum = BWGetFeatureChecksum(entry->Name);
	if (!entry->AllowedInMultiplayer)
	{
		if (GGame::g_game == NULL || GGame::g_game->IsMultiplayerGame())
		{
			return false;
		}
	}
	LH_REG_KEY_TYPE oldKey = LHRegistryGetCurrentKey();
	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_LOCAL_MACHINE);
	if (RegistryRetrieveString(ProductIdRegistryKey, "ProductId", productId, &productIdSize) == LH_FAIL)
	{
		LHRegistrySetCurrentKey(oldKey);
		return false;
	}
	LHRegistrySetCurrentKey(oldKey);
	uint32_t      productChecksum = BWGetFeatureChecksum(productId);
	uint32_t*     keys = (uint32_t*)NEW(84) uint8_t[FEATURE_KEY_DATA_SIZE];
	unsigned long keysSize = FEATURE_KEY_DATA_SIZE;
	if (RegistryRetrieveVal(FeatureRegistryKey, "BWFeatureKey", (uint8_t*)keys, &keysSize, REG_BINARY) == LH_OK)
	{
		uint32_t numKeys = keysSize / sizeof(uint32_t);
		if (numKeys != 0)
		{
			for (uint32_t i = 0; i < numKeys; i++)
			{
				if (productChecksum + keys[i] == checksum)
				{
					delete[] keys;
					return true;
				}
			}
		}
	}
	delete[] keys;
	return false;
}

uint32_t BWGetFeatureChecksum(char* text)
{
	uint32_t checksum = 0;
	char     block[256] = {0};
	uint32_t length = strlen(text);
	strcpy(block, text);
	LHVersion::EncryptBlock((uint8_t*)block, length);
	for (uint32_t i = 0; i < length; i++)
	{
		checksum += (block[i] & 0xff) << ((i * 8) % 32);
	}
	return checksum + length;
}
