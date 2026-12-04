#ifndef BW1_DECOMP_LOADER_ANON_INCLUDED_H
#define BW1_DECOMP_LOADER_ANON_INCLUDED_H

#include <assert.h>
#include <stdint.h>

#include <re_common.h>

class LHFile;
struct AnonField;

#define LOADER_ANON_LOAD_ID_SIZE 12
#define LOADER_ANON_STRING_SIZE  0x200
#define LOADER_ANON_END_OF_DATA  0xff

enum LOADER_ANON_PARSE_MODE
{
	LOADER_ANON_PARSE_MODE_FIELD_NAME = 0,
	LOADER_ANON_PARSE_MODE_SIZE = 1,
	LOADER_ANON_PARSE_MODE_SUB_GROUP_NAME = 2,
	LOADER_ANON_PARSE_MODE_LOAD_IDS = 3,
};

union AnonValue {
	unsigned long Integer;
	float         Real;
	char          String[LOADER_ANON_STRING_SIZE];
};

#ifdef VERSION_BW1WCI
struct AnonField;

struct AnonInstance
{
	uint8_t       field_0x0[0x2e0];
	AnonField*    Field;
	AnonInstance* Next;
};

struct AnonField
{
	uint8_t        field_0x0[0x11c];
	AnonInstance** Instances;
	AnonField*     Next;
	long           NumVersions;

	// BW1WCI 0060afd0 BW1MCI119 0111bf60
	~AnonField();
};

struct AnonGroup
{
	uint8_t    field_0x0[0x88];
	AnonField* Fields;
	AnonGroup* Next;
	uint32_t   field_0x90;

	// BW1WCI inlined BW1MCI119 011a5850
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}
};
#else
struct AnonInstance
{
	char          Name[0x60];
	AnonValue     Value;
	char          SubInstanceName[0x80];
	AnonField*    Field;
	AnonInstance* Next;

	// BW1W120 0042fc40 BW1M119 0118c4d0
	~AnonInstance() { delete Next; }
};

struct AnonField
{
	char          Name[0x80];
	char          SubGroupName[0x80];
	char          LoadIds[LOADER_ANON_LOAD_ID_SIZE];
	uint32_t      NumInstances;
	uint16_t      field_0x110;
	uint16_t      Size;
	uint8_t       Position;
	bool32_t      HasLoadIds;
	AnonInstance* Instances;
	AnonField*    Next;

	// BW1W120 0042fc70 BW1M119 inlined
	~AnonField()
	{
		delete Instances;
		delete Next;
	}

	// BW1W120 005f2e20 BW1M119 01109b20
	AnonInstance* AddInstance(char* name, float value);
	// BW1W120 005f2d80 BW1M119 01109c30
	AnonInstance* AddInstance(char* name, unsigned long value);
	// BW1W120 005f2ec0 BW1M119 011099e0
	AnonInstance* AddInstance(char* name, char* value);
};

struct AnonGroup
{
	char       Name[0x88];
	AnonField* Fields;
	AnonGroup* Next;
	uint32_t   field_0x90;

	// BW1W120 0042fcc0 BW1M119 0118c400
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}

	// BW1W120 005f2d40 BW1M119 inlined
	void AppendField(AnonField* field);
};
#endif

struct LoaderAnon
{
	AnonGroup* Groups;
	AnonGroup* CurrentGroup;
	char       DetailPrefix[0x80];
	char       EnumPrefix[0x80];
#ifdef VERSION_BW1WCI
	char VersionPrefix[0x80];
#endif
	char           LoadId[LOADER_ANON_LOAD_ID_SIZE];
	bool32_t       UseLoadId;
	unsigned char  TextBuffer[0x2000];
	unsigned char* Cursor;
	uint32_t       ErrorCount;
	uint32_t       NumTruncatedStrings;
#ifdef VERSION_BW1WCI
	char** VersionNames;
	long   NumVersions;
#endif

#ifdef VERSION_BW1WCI
	// BW1WCI 0060aa80 BW1MCI119 0111c500
	LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id, char* version_prefix, long num_versions,
	           char** version_names);
#else
	// BW1W120 005f2af0 BW1M119 01109ea0
	LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id);
#endif
	// BW1W120 0042fbb0 BW1M119 inlined
	~LoaderAnon() { delete Groups; }

	// BW1W120 005f2bb0 BW1M119 inlined
	AnonGroup* AddGroup(char* name);
	// BW1W120 005f2c10 BW1M119 01109d40
	AnonField* AddField(char* group_name, char* field_name, unsigned long position, unsigned long size, char* load_ids);
	// BW1W120 005f2d00 BW1M119 inlined
	AnonGroup* FindGroup(char* name);
	// BW1W120 005f2f90 BW1M119 011096d0
	unsigned long LoadData(char* info_str, char* id, unsigned long* buffer);
#ifdef VERSION_BW1WCI
	// BW1WCI 0060b200 BW1MCI119 0111bb70
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer, long& version);
	// BW1WCI inlined BW1MCI119 011b3bc0
	uint32_t Error() { return ++ErrorCount; }
#else
	// BW1W120 005f3120 BW1M119 01109630
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer);
#endif
	// BW1W120 005f3160 BW1M119 inlined
	bool32_t MatchesLoadId(AnonField* field);
	// BW1W120 005f3210 BW1M119 01109530
	char* IdFromPos(char* group_name, unsigned long index);
	// BW1W120 005f3250 BW1M119 inlined
	void SetValue(void* destination, unsigned long size, unsigned long value);
	// BW1W120 005f3290 BW1M119 011093d0
	void SetValue(void* destination, unsigned long size, char* value);
	// BW1W120 005f32f0 BW1M119 011090c0
	void ReadVariableFile(char* file_name);
	// BW1W120 005f35b0 BW1M119 01108f30
	unsigned char* ReadLineFromBuffer(unsigned char* line, long max_length, unsigned char* buffer);
	// BW1W120 005f3680 BW1M119 01108b90
	void StoreFieldNames(char* line);
	// BW1W120 005f39b0 BW1M119 01108860
	void StoreInstances(char* line);
	// BW1W120 005f3bb0 BW1M119 inlined
	AnonField* FindFieldByPosition(AnonGroup* group, uint8_t position);
	// BW1W120 005f3be0 BW1M119 inlined
	void RemoveCharacter(char* destination, char* source, char character);
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(LoaderAnon) == 0x21ac, "Data type is of wrong size");
#else
static_assert(sizeof(LoaderAnon) == 0x2124, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_LOADER_ANON_INCLUDED_H */
