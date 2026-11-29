#include "PathCreator.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strcpy */

#include <Lionhead/LHFile/ver3.0/LHDir.h>             /* For struct LHDir */
#include <LHALL/Released/Headers/LHReleasedOSFile.h>  /* For class LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>         /* For RegistryRetrieveString */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h> /* For ProfileNameToKey */

#include "ColourConstants.h" /* For White */

PathCreator::PathCreator()
{
	DevBlack = "\\dev\\black";
	Profiles = "Profiles";
	SavedGames = "Saved Games";
	Pictures = "Pictures";
	Current = "Current";
	AutoSave = "20";
	ProfileKey = ProfileNameToKey(LHNetGetCurrentUsedProfile());

	char          gameDir[0x100];
	unsigned long size = sizeof(gameDir);
	strcpy(CurrentProfile, ProfileKey);
	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_USER);
	if (RegistryRetrieveString("Software\\Lionhead Studios Ltd\\Black & White", "GameDir", gameDir, &size) == LH_OK)
	{
		sprintf(GameDir, "%s", gameDir);
	}
	else
	{
		sprintf(GameDir, "%s", DevBlack);
	}
}

PathCreator::~PathCreator() {}

void PathCreator::UpdateCurrentProfile()
{
	ProfileKey = ProfileNameToKey(LHNetGetCurrentUsedProfile());
	strcpy(CurrentProfile, ProfileKey);
}

void PathCreator::GetProfilePath(char* path)
{
	sprintf(path, ".\\%s", Profiles);
}

void PathCreator::GetCurrentUserPath(char* path)
{
	char profilePath[0x100];
	GetProfilePath(profilePath);
	sprintf(path, "%s\\%s", profilePath, CurrentProfile);
}

void PathCreator::GetSaveGamePath(char* path)
{
	char userPath[0x100];
	GetCurrentUserPath(userPath);
	sprintf(path, "%s\\%s", userPath, SavedGames);
}

void PathCreator::GetSaveGamePicturesPath(char* path)
{
	char saveGamePath[0x100];
	GetSaveGamePath(saveGamePath);
	sprintf(path, "%s\\%s", saveGamePath, Pictures);
}

void PathCreator::GetCurrentGamePath(char* path)
{
	char userPath[0x100];
	GetCurrentUserPath(userPath);
	sprintf(path, "%s\\%s", userPath, Current);
}

void PathCreator::GetAutoSavePath(char* path)
{
	char saveGamePath[0x100];
	GetSaveGamePath(saveGamePath);
	sprintf(path, "%s\\%s", saveGamePath, AutoSave);
}

bool32_t PathCreator::CheckPathExists(char* path)
{
	LHReleasedOSFile file;
	LHDir            dir;
	if (file.DirFindFirst(path, &dir, FILE_ATTRIBUTE_DIRECTORY) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	file.DirFindEnd(&dir);
	return true;
}

bool32_t PathCreator::CheckFileExists(char* path)
{
	return LHOSFile::Exists(path) == LH_FILE_RESULT_OK;
}

bool32_t PathCreator::CreateDir(char* path)
{
	return CreateDirectoryA(path, NULL);
}

bool32_t PathCreator::DeleteDir(char* path)
{
	char             searchPath[MAX_PATH];
	char             filePath[MAX_PATH];
	WIN32_FIND_DATAA findData;

	sprintf(searchPath, "%s\\*.*", path);
	HANDLE handle = FindFirstFileA(searchPath, &findData);
	do
	{
		if (strcmp(findData.cFileName, ".") != 0 && strcmp(findData.cFileName, "..") != 0)
		{
			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				DeleteDir(findData.cFileName);
			}
			else
			{
				sprintf(filePath, "%s\\%s", path, findData.cFileName);
				DeleteFileA(filePath);
			}
		}
	} while (FindNextFileA(handle, &findData));
	FindClose(handle);
	RemoveDirectoryA(path);
	return true;
}

bool32_t PathCreator::CreateBlankFile(char* path, uint32_t size)
{
	LHReleasedOSFile file;
	uint8_t*         data = NEW(189) uint8_t[size];
	memset(data, 0xff, size);
	if (file.Open(path, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	uint32_t written;
	file.Write(data, size, &written);
	if (written != size)
	{
		return false;
	}
	file.Close();
	delete data;
	return true;
}

bool32_t PathCreator::CheckGameDirectory()
{
	char currentDir[MAX_PATH];
	GetCurrentDirectoryA(sizeof(currentDir), currentDir);
	return _stricmp(currentDir, GameDir) == 0;
}

bool32_t PathCreator::CheckProfilePath()
{
	char path[0x100];
	GetProfilePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentUserPath()
{
	char path[0x100];
	GetCurrentUserPath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGameDirectory()
{
	char path[0x100];
	GetSaveGamePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGamePicturesPath()
{
	char path[0x100];
	GetSaveGamePicturesPath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentGameDirectory()
{
	char path[0x100];
	GetCurrentGamePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentAutoSavePath()
{
	char path[0x100];
	GetAutoSavePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGamePaths()
{
	if (!CheckGameDirectory())
	{
		return false;
	}
	if (!CheckProfilePath())
	{
		return false;
	}
	if (!CheckCurrentUserPath())
	{
		return false;
	}
	if (!CheckSaveGameDirectory())
	{
		return false;
	}
	if (!CheckSaveGamePicturesPath())
	{
		return false;
	}
	if (!CheckCurrentGameDirectory())
	{
		return false;
	}
	return CheckCurrentAutoSavePath() != false;
}

bool32_t PathCreator::CheckAndRecreateSaveGamePaths()
{
	char path[MAX_PATH];
	if (!CheckGameDirectory())
	{
		SetCurrentDirectoryA(GameDir);
	}
	if (!CheckProfilePath())
	{
		GetProfilePath(path);
		CreateDir(path);
	}
	if (!CheckCurrentUserPath())
	{
		GetCurrentUserPath(path);
		CreateDir(path);
	}
	if (!CheckSaveGameDirectory())
	{
		GetSaveGamePath(path);
		CreateDir(path);
	}
	if (!CheckSaveGamePicturesPath())
	{
		GetSaveGamePicturesPath(path);
		CreateDir(path);
	}
	if (!CheckCurrentGameDirectory())
	{
		GetCurrentGamePath(path);
		CreateDir(path);
	}
	if (!CheckCurrentAutoSavePath())
	{
		GetAutoSavePath(path);
		CreateDir(path);
	}
	return true;
}
