#ifndef BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For MAGIC_LIVING_INFO_LAST */

#include "LivingInfo.h" /* For struct GLivingInfo */

// Forward Declares

class Base;
class GBaseInfo;
class GObjectInfo;

class GMagicLivingInfo : public GLivingInfo
{
public:
	MAGIC_LIVING_INFO MagicLivingType; /* 0x1f4 */
	uint32_t          field_0x1f8;
	MESH_LIST         DetailMeshes[DETAIL_LEVEL_LAST];

	// Override methods

	// BW1W120 005fb900 BW1M119 inlined
	virtual MESH_LIST GetMesh() const { return DetailMeshes[DETAIL_LEVEL_NORMAL]; }
	// BW1W120 005fb910 BW1M119 inlined
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = MAGIC_LIVING_INFO_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00d37dc8
	static GMagicLivingInfo Infos[MAGIC_LIVING_INFO_LAST];
};
#ifndef VERSION_BW1WCI
static_assert(sizeof(GMagicLivingInfo) == 0x208, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H */
