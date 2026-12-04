#include "LoaderAnon.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#define LOADER_ANON_DEFAULT_LOAD_ID "DMPJGR"

static bool32_t       ReadLinePending;
static unsigned char* ReadLineSource;

#ifdef VERSION_BW1WCI
LoaderAnon::LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id, char* version_prefix, long num_versions,
                       char** version_names)
{
	strcpy(DetailPrefix, detail_prefix);
	strcpy(EnumPrefix, enum_prefix);
	strcpy(VersionPrefix, version_prefix);
	if (load_id == NULL)
	{
		load_id = LOADER_ANON_DEFAULT_LOAD_ID;
	}
	strcpy(LoadId, load_id);
	Cursor = TextBuffer;
	Groups = NULL;
	CurrentGroup = NULL;
	ErrorCount = 0;
	NumTruncatedStrings = 0;
	NumVersions = num_versions;
	UseLoadId = true;
	VersionNames = version_names;
}

AnonField::~AnonField()
{
	delete[] Instances;
	delete Next;
}
#else
LoaderAnon::LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id)
{
	strcpy(DetailPrefix, detail_prefix);
	strcpy(EnumPrefix, enum_prefix);
	if (load_id == NULL)
	{
		strcpy(LoadId, LOADER_ANON_DEFAULT_LOAD_ID);
	}
	else
	{
		strcpy(LoadId, load_id);
	}
	Groups = NULL;
	CurrentGroup = NULL;
	ErrorCount = 0;
	NumTruncatedStrings = 0;
	UseLoadId = true;
	Cursor = TextBuffer;
}
#endif

AnonGroup* LoaderAnon::AddGroup(char* name)
{
	AnonGroup* group = NEW(55) AnonGroup;
	strcpy(group->Name, name);
	group->Next = Groups;
	group->Fields = NULL;
	Groups = group;
	return group;
}

AnonField* LoaderAnon::AddField(char* group_name, char* field_name, unsigned long position, unsigned long size,
                                char* load_ids)
{
	AnonField* field = NULL;
	AnonGroup* group = FindGroup(group_name);
	if (group != NULL)
	{
		field = NEW(74) AnonField;
		strcpy(field->Name, field_name);
		field->SubGroupName[0] = 0;
		field->NumInstances = 0;
		field->Size = size;
		field->Position = position;
		field->Instances = NULL;
		field->Next = NULL;
		field->HasLoadIds = false;
		if (load_ids != NULL && *load_ids != 0)
		{
			field->HasLoadIds = true;
			strcpy(field->LoadIds, load_ids);
		}
		group->AppendField(field);
	}
	else
	{
		ErrorCount++;
	}
	return field;
}

AnonGroup* LoaderAnon::FindGroup(char* name)
{
	if (name != NULL)
	{
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (_stricmp(group->Name, name) == 0)
			{
				return group;
			}
		}
	}
	return NULL;
}

void AnonGroup::AppendField(AnonField* field)
{
	if (Fields != NULL)
	{
		AnonField* last = Fields;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = field;
	}
	else
	{
		Fields = field;
	}
}

AnonInstance* AnonField::AddInstance(char* name, unsigned long value)
{
	AnonInstance* instance = NEW(155) AnonInstance;
	strcpy(instance->Name, name);
	instance->Value.Integer = value;
	instance->SubInstanceName[0] = 0;
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, float value)
{
	AnonInstance* instance = NEW(196) AnonInstance;
	strcpy(instance->Name, name);
	instance->Value.Real = value;
	instance->SubInstanceName[0] = 0;
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

AnonInstance* AnonField::AddInstance(char* name, char* value)
{
	AnonInstance* instance = NEW(230) AnonInstance;
	strcpy(instance->Name, name);
	instance->SubInstanceName[0] = 0;
	strcpy(instance->Value.String, value);
	instance->Field = this;
	instance->Next = NULL;
	NumInstances++;
	if (Instances != NULL)
	{
		AnonInstance* last = Instances;
		while (last->Next != NULL)
		{
			last = last->Next;
		}
		last->Next = instance;
	}
	else
	{
		Instances = instance;
	}
	return instance;
}

unsigned long LoaderAnon::LoadData(char* info_str, char* id, unsigned long* buffer)
{
	unsigned long loaded = 0;
	bool32_t      found = false;
	AnonInstance* instance;
	AnonGroup*    group = FindGroup(info_str);
	if (group != NULL)
	{
		AnonField* field = group->Fields;
		if (field != NULL)
		{
			char* destination = (char*)buffer;
			for (; field != NULL; field = field->Next)
			{
				instance = field->Instances;
				while (instance != NULL)
				{
					if (_stricmp(instance->Name, id) == 0)
					{
						break;
					}
					instance = instance->Next;
				}
				if (instance == NULL)
				{
					if (!found)
					{
						SetValue(destination, field->Size, 0UL);
						destination += field->Size;
						ErrorCount++;
					}
				}
				else
				{
					found = true;
					if (MatchesLoadId(field))
					{
						if (instance->SubInstanceName[0] != 0)
						{
							if (strlen(field->SubGroupName) != 0)
							{
								unsigned long count = LoadData(field->SubGroupName, instance->SubInstanceName,
								                               (unsigned long*)destination);
								if (count != 0)
								{
									destination += count;
									loaded += count;
								}
							}
							else
							{
								SetValue(destination, field->Size, 0UL);
								destination += field->Size;
								ErrorCount++;
							}
						}
						else
						{
							if (field->Size > sizeof(unsigned long))
							{
								SetValue(destination, field->Size, instance->Value.String);
							}
							else
							{
								SetValue(destination, field->Size, instance->Value.Integer);
							}
							destination += field->Size;
							loaded += field->Size;
						}
					}
				}
			}
			return loaded;
		}
	}
	else
	{
		ErrorCount++;
	}
	return 0;
}

#ifndef VERSION_BW1WCI
unsigned long LoaderAnon::LoadData(char* info_str, unsigned long index, unsigned long* buffer)
{
	char* id = IdFromPos(info_str, index);
	if (id != NULL)
	{
		return LoadData(info_str, id, buffer);
	}
	return 0;
}
#endif

bool32_t LoaderAnon::MatchesLoadId(AnonField* field)
{
	if (field->HasLoadIds)
	{
		if (UseLoadId)
		{
			for (uint32_t i = 0; i < strlen(LoadId); i++)
			{
				for (uint32_t j = 0; j < strlen(field->LoadIds); j++)
				{
					if (LoadId[i] == field->LoadIds[j])
					{
						return true;
					}
				}
			}
		}
		return false;
	}
	return true;
}

char* LoaderAnon::IdFromPos(char* group_name, unsigned long index)
{
	unsigned long i = 0;
	AnonGroup*    group = FindGroup(group_name);
	if (group != NULL && group->Fields != NULL)
	{
		AnonInstance* instance = group->Fields->Instances;
		while (instance != NULL)
		{
			if (index == i)
			{
				return instance->Name;
			}
			instance = instance->Next;
			i++;
		}
	}
	return NULL;
}

void LoaderAnon::SetValue(void* destination, unsigned long size, unsigned long value)
{
	if (size == sizeof(uint8_t))
	{
		*(uint8_t*)destination = (uint8_t)value;
	}
	else if (size == sizeof(uint16_t))
	{
		*(uint16_t*)destination = (uint16_t)value;
	}
	else if (size == sizeof(unsigned long))
	{
		*(unsigned long*)destination = value;
	}
}

void LoaderAnon::SetValue(void* destination, unsigned long size, char* value)
{
	if (strlen(value) > size)
	{
		NumTruncatedStrings++;
	}
	for (unsigned long i = 0; i < size; i++)
	{
		((char*)destination)[i] = value[i];
	}
	((char*)destination)[size - 1] = 0;
}

void LoaderAnon::ReadVariableFile(char* file_name)
{
	uint32_t length;
	if (LHFileLength(file_name, &length) != LH_FILE_RESULT_OK || length <= 0)
	{
		ErrorCount++;
		return;
	}
	unsigned char* data = (unsigned char*)LHSys::TheSystem.mem.Alloc(length + 1);
	if (data == NULL)
	{
		ErrorCount++;
		return;
	}
	if (LHLoadData(file_name, data, length + 1, NULL) != 0)
	{
		LHSys::TheSystem.mem.Free(data);
		ErrorCount++;
		return;
	}
	char detailTag[100];
	char enumTag[100];
	data[length] = LOADER_ANON_END_OF_DATA;
	memset(TextBuffer, 0, sizeof(TextBuffer));
	ReadLineFromBuffer(NULL, 0, data);
	while (ReadLineFromBuffer(TextBuffer, sizeof(TextBuffer), data) != NULL)
	{
		Cursor = TextBuffer;
		while (*Cursor == '	' || *Cursor == ' ')
		{
			Cursor++;
		}
		if (_strnicmp((char*)Cursor, "#", 1) != 0 && _strnicmp((char*)Cursor, "//", 2) != 0 &&
		    strlen((char*)Cursor) != 0)
		{
			sprintf(detailTag, "%sEND", DetailPrefix);
			sprintf(enumTag, "%sEND", EnumPrefix);
			if (_strnicmp((char*)Cursor, detailTag, strlen(detailTag)) == 0 ||
			    _strnicmp((char*)Cursor, enumTag, strlen(enumTag)) == 0)
			{
				CurrentGroup = NULL;
			}
			else
			{
				strcpy(detailTag, DetailPrefix);
				strcpy(enumTag, EnumPrefix);
				if (_strnicmp((char*)Cursor, detailTag, strlen(detailTag)) == 0 ||
				    _strnicmp((char*)Cursor, enumTag, strlen(enumTag)) == 0)
				{
					StoreFieldNames((char*)Cursor);
				}
				else if (strlen((char*)Cursor) != 0)
				{
					StoreInstances((char*)Cursor);
				}
			}
		}
	}
	LHSys::TheSystem.mem.Free(data);
}

unsigned char* LoaderAnon::ReadLineFromBuffer(unsigned char* line, long max_length, unsigned char* buffer)
{
	long count = 0;
	if (ReadLinePending)
	{
		ReadLinePending = false;
		if (line != NULL)
		{
			return NULL;
		}
	}
	if (line == NULL)
	{
		if (max_length != 0)
		{
			ReadLinePending = true;
			return NULL;
		}
		ReadLineSource = buffer;
		return NULL;
	}
	*line = 0;
	while (*ReadLineSource != '\n')
	{
		if (count >= max_length || *ReadLineSource == LOADER_ANON_END_OF_DATA)
		{
			break;
		}
		*line++ = *ReadLineSource++;
		count++;
	}
	if (count != 0)
	{
		if (*ReadLineSource != LOADER_ANON_END_OF_DATA)
		{
			line[-1] = 0;
			ReadLineSource++;
			return ReadLineSource;
		}
		if (count == max_length)
		{
			*line = 0;
		}
		else
		{
			line[-1] = 0;
		}
		return ReadLineSource;
	}
	return NULL;
}

void LoaderAnon::StoreFieldNames(char* line)
{
	unsigned long position = 0;
	CurrentGroup = AddGroup(strtok(line, "\t"));
	char* token = strtok(NULL, "\t");
	while (token != NULL)
	{
		char                   fieldName[100];
		char                   subGroupName[100];
		char                   loadIds[100];
		unsigned long          size = sizeof(unsigned long);
		LOADER_ANON_PARSE_MODE mode = LOADER_ANON_PARSE_MODE_FIELD_NAME;
		char*                  fieldNameEnd = fieldName;
		char*                  subGroupNameEnd = subGroupName;
		char*                  loadIdsEnd = loadIds;
		memset(fieldName, 0, sizeof(fieldName));
		memset(subGroupName, 0, sizeof(subGroupName));
		memset(loadIds, 0, sizeof(loadIds));
		for (uint32_t i = 0; i < strlen(token); i++)
		{
			if (token[i] == ':')
			{
				char* value = &token[i + 1];
				if (_strnicmp(value, DetailPrefix, strlen(DetailPrefix)) == 0)
				{
					mode = LOADER_ANON_PARSE_MODE_SUB_GROUP_NAME;
				}
				else if (_strnicmp(value, EnumPrefix, strlen(EnumPrefix)) == 0)
				{
					mode = LOADER_ANON_PARSE_MODE_SUB_GROUP_NAME;
				}
				else if (sscanf(value, "%d", &size) > 0)
				{
					mode = LOADER_ANON_PARSE_MODE_SIZE;
				}
				else
				{
					mode = *value == '$' ? LOADER_ANON_PARSE_MODE_LOAD_IDS : LOADER_ANON_PARSE_MODE_FIELD_NAME;
				}
			}
			else if (token[i] != ' ')
			{
				switch (mode)
				{
				case LOADER_ANON_PARSE_MODE_FIELD_NAME:
					*fieldNameEnd++ = token[i];
					break;
				case LOADER_ANON_PARSE_MODE_SUB_GROUP_NAME:
					*subGroupNameEnd++ = token[i];
					break;
				case LOADER_ANON_PARSE_MODE_LOAD_IDS:
					*loadIdsEnd++ = token[i];
					break;
				}
			}
		}
		if (subGroupName[0] == 0)
		{
			strcpy(subGroupName, fieldName);
		}
		position++;
		if (size > LOADER_ANON_STRING_SIZE)
		{
			size = LOADER_ANON_STRING_SIZE;
			NumTruncatedStrings++;
		}
		AnonField* field = AddField(CurrentGroup->Name, fieldName, position, size, loadIds);
		for (AnonGroup* group = Groups; group != NULL; group = group->Next)
		{
			if (group == CurrentGroup)
			{
				continue;
			}
			if (_stricmp(group->Name, subGroupName) == 0)
			{
				strcpy(field->SubGroupName, subGroupName);
				break;
			}
		}
		if (field->SubGroupName[0] == 0)
		{
			if (_strnicmp(subGroupName, DetailPrefix, strlen(DetailPrefix)) == 0 ||
			    _strnicmp(subGroupName, EnumPrefix, strlen(EnumPrefix)) == 0 || strcmp(subGroupName, fieldName) != 0)
			{
				ErrorCount++;
			}
		}
		token = strtok(NULL, "\t");
	}
}

void LoaderAnon::StoreInstances(char* line)
{
	char          stringValue[LOADER_ANON_STRING_SIZE];
	char          referenceName[100];
	char          instanceName[100];
	int           position = 0;
	float         realValue;
	unsigned long integerValue;
	if (CurrentGroup != NULL)
	{
		char* token = strtok(line, "	");
		RemoveCharacter(instanceName, token, ' ');
		token = strtok(NULL, "	");
		while (token != NULL)
		{
			position++;
			AnonField* field = FindFieldByPosition(CurrentGroup, position);
			if (field != NULL)
			{
				if (sscanf(token, "%d.%d", &integerValue, &integerValue) > 1)
				{
					if (sscanf(token, "%f", &realValue) > 0)
					{
						field->AddInstance(instanceName, realValue);
					}
				}
				else if (sscanf(token, "%d", &integerValue) > 0)
				{
					field->AddInstance(instanceName, integerValue);
				}
				else if (*token == '*')
				{
					token++;
					for (AnonInstance* instance = field->Instances; instance != NULL; instance = instance->Next)
					{
						if (_stricmp(instance->Name, token) == 0)
						{
							AnonInstance* copy = field->AddInstance(instanceName, 0UL);
							copy->Value.Integer = instance->Value.Integer;
							strcpy(copy->SubInstanceName, instance->SubInstanceName);
							break;
						}
					}
				}
				else if (*token == '"')
				{
					RemoveCharacter(stringValue, token, '"');
					field->AddInstance(instanceName, stringValue);
				}
				else
				{
					AnonInstance* instance = field->AddInstance(instanceName, 0UL);
					RemoveCharacter(referenceName, token, ' ');
					strcpy(instance->SubInstanceName, referenceName);
				}
			}
			token = strtok(NULL, "	");
		}
	}
	else
	{
		ErrorCount++;
	}
}

AnonField* LoaderAnon::FindFieldByPosition(AnonGroup* group, uint8_t position)
{
	AnonField* field = group->Fields;
	while (field != NULL)
	{
		if (field->Position == position)
		{
			return field;
		}
		field = field->Next;
	}
	return NULL;
}

void LoaderAnon::RemoveCharacter(char* destination, char* source, char character)
{
	uint32_t i = 0;
	uint32_t length = 0;
	for (; i < strlen(source); i++)
	{
		if (source[i] != character)
		{
			destination[length++] = source[i];
		}
	}
	destination[length] = 0;
}
