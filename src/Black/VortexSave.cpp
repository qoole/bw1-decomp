#include "VortexSave.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strcpy, strlen */
#include <windows.h>

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Game.h"
#include "GameOSFile.h"
#include "Object.h"
#include "Setup.h"

VortexSave::VortexSave()
{
	GlobalSaveCount++;
}

VortexSave::VortexSave(char* file_name, bool read)
{
	char path[0x100];
	char directory[0x100];

	Read = read;
	GGame::g_game->path_creator.GetSaveGamePath(directory);
	sprintf(path, "%s\\%s", directory, file_name);
	FileName = NEW(23) char[strlen(path) + 1];
	strcpy(FileName, path);
	Count = 0;
	File = NEW(26) LHReleasedOSFile;

	LH_FILE_MODE   mode = read ? LH_FILE_READ_ONLY : LH_FILE_NEW;
	LH_FILE_RESULT result = File->Open(path, mode);
	if (result != LH_FILE_RESULT_OK)
	{
		if (mode == LH_FILE_READ_ONLY)
		{
			result = File->Open(path, LH_FILE_NEW);
		}
		if (result != LH_FILE_RESULT_OK)
		{
			if (File != NULL)
			{
				delete File;
			}
			File = NULL;
		}
	}
	GlobalSaveCount++;
}

VortexSave::~VortexSave()
{
	if (File != NULL)
	{
		File->Close();
		if (File != NULL)
		{
			delete File;
		}
	}
	delete FileName;
}

bool VortexSave::Push(Object* object, const MapCoords& coords)
{
	MapCoords pos = coords;
	return object->SaveObject(*File, &pos) == 1 ? true : false;
}

bool VortexSave::Pop(const MapCoords& coords, GameThing** thing)
{
	char line[1000];

	Count++;
	GSetup::ScriptPosOffset = &coords;
	GSetup::ScriptPlayerOverride = GGame::g_game->MyPlayer()->player_number;
	GSetup::ScriptTribeOverride = SCRIPT_OVERRIDE_NONE;
	LHSys::TheSystem.script.InitIfLevel();
	LHSys::TheSystem.script.SetVariables(GSetup::FeatureMapCommands, GSetup::FeatureMapCommandProcess, NULL);
	if (LHSys::TheSystem.script.LoadOneLine(*File, line))
	{
		*thing = GSetup::LastObject;
		return true;
	}
	*thing = NULL;
	return false;
}

bool VortexSave::OpenFile()
{
	LH_FILE_MODE mode = Read ? LH_FILE_READ_ONLY : LH_FILE_READ_WRITE;
	return File->Open(FileName, mode) == LH_FILE_RESULT_OK ? true : false;
}

bool32_t VortexSave::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		char path[MAX_PATH];
		sprintf(path, "%svor", file.Filename);
		file.WriteIt(Read);
		file.WriteIt(Count);
		file.WriteArray(FileName, strlen(FileName) + 1);
		file.WriteArray(path, strlen(path) + 1);

		uint32_t position = 0;
		File->Seek(0, LH_SEEK_CURRENT, &position);
		File->Close();
		CopyFileA(FileName, path, FALSE);
		if (OpenFile())
		{
			File->Seek(position, LH_SEEK_BEGIN, NULL);
		}
		return true;
	}
	return false;
}

bool32_t VortexSave::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		char path[MAX_PATH];
		file.ReadIt(Read);
		file.ReadIt(Count);
		file.ReadArray(path);
		FileName = NEW(157) char[strlen(path) + 1];
		strcpy(FileName, path);
		file.ReadArray(path);
		CopyFileA(path, FileName, FALSE);
		return true;
	}
	return false;
}

void VortexSave::ResolveLoad()
{
	char line[1000];

	if (File == NULL)
	{
		File = NEW(174) LHReleasedOSFile;
	}
	if (OpenFile())
	{
		if (Read)
		{
			LHSys::TheSystem.script.DontProcessNumLines(*File, line, Count);
		}
		else
		{
			uint32_t position = 0;
			File->Seek(0, LH_SEEK_END, &position);
		}
	}
}
