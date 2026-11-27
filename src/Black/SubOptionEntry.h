#ifndef BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H
#define BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t */

#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <re_common.h>                            /* For bool32_t */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */

// Forward Declares

struct CallbackData;
struct SubMeshDrawData;

class SubOptionEntry
{
public:
	uint8_t  SubMesh; /* 0x4 */
	bool32_t field_0x8;
	bool32_t field_0xc;
	int (*SetCallback)(CallbackData&); /* 0x10 */
	int (*GetCallback)(CallbackData&);

	// Constructors

	// BW1W120 0078da40 BW1M119 inlined
	SubOptionEntry(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&), unsigned char sub_mesh,
	               bool32_t param_4, bool32_t param_5);
	// BW1W120 0078da70 BW1M119 01119170
	~SubOptionEntry();

	// Virtual methods

	// BW1W120 0078da80 BW1M119 01119060
	virtual void     GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted) = 0;
	virtual void     UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data) = 0;
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers) = 0;
};
static_assert(sizeof(SubOptionEntry) == 0x18, "Data type is of wrong size");

class SubOptionEntryButton : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// Constructors

	// BW1W120 0078db20 BW1M119 01118fd0
	SubOptionEntryButton(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                     unsigned char sub_mesh);
	// BW1W120 0078db50 BW1M119 inlined
	~SubOptionEntryButton();

	// Override methods

	// BW1W120 0078db60 BW1M119 01118e50
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078dc40 BW1M119 01118d30
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078dcd0 BW1M119 01118ce0
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryButton) == 0x1c, "Data type is of wrong size");

class SubOptionEntryCheckBoxUnChecked : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// Constructors

	// BW1W120 0078dce0 BW1M119 01118c40
	SubOptionEntryCheckBoxUnChecked(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                                unsigned char sub_mesh);
	// BW1W120 0078dd10 BW1M119 inlined
	~SubOptionEntryCheckBoxUnChecked();

	// Override methods

	// BW1W120 0078dd20 BW1M119 01118b00
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078ddd0 BW1M119 011189e0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078de60 BW1M119 01118980
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryCheckBoxUnChecked) == 0x1c, "Data type is of wrong size");

class SubOptionEntryCheckBoxChecked : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// Constructors

	// BW1W120 0078de70 BW1M119 011188e0
	SubOptionEntryCheckBoxChecked(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                              unsigned char sub_mesh);
	// BW1W120 0078dea0 BW1M119 inlined
	~SubOptionEntryCheckBoxChecked();

	// Override methods

	// BW1W120 0078deb0 BW1M119 011187b0
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078df60 BW1M119 01118690
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078dff0 BW1M119 01118630
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryCheckBoxChecked) == 0x1c, "Data type is of wrong size");

class SubOptionEntrySlider : public SubOptionEntry
{
public:
	uint8_t field_0x18;

	// Constructors

	// BW1W120 0078e000 BW1M119 011185a0
	SubOptionEntrySlider(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&), unsigned char sub_mesh,
	                     unsigned char param_4);
	// BW1W120 0078e030 BW1M119 inlined
	~SubOptionEntrySlider();

	// Override methods

	// BW1W120 0078e040 BW1M119 01118530
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e060 BW1M119 011184d0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e070 BW1M119 01118480
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntrySlider) == 0x1c, "Data type is of wrong size");

class SubOptionEntryPicture : public SubOptionEntry
{
public:
	// Constructors

	// BW1W120 0078e080 BW1M119 011183f0
	SubOptionEntryPicture(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                      unsigned char sub_mesh);
	// BW1W120 0078e0b0 BW1M119 inlined
	~SubOptionEntryPicture();

	// Override methods

	// BW1W120 0078e0c0 BW1M119 01118290
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e190 BW1M119 01118190
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e1f0 BW1M119 01118140
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryPicture) == 0x18, "Data type is of wrong size");

class SubOptionEntryScroll : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */
	int      ScrollAmount;
	int      LastY; /* 0x20 */

	// Constructors

	// BW1W120 0078e200 BW1M119 011180b0
	SubOptionEntryScroll(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                     unsigned char sub_mesh);
	// BW1W120 0078e240 BW1M119 inlined
	~SubOptionEntryScroll();

	// Override methods

	// BW1W120 0078e250 BW1M119 01117f50
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e320 BW1M119 01117e00
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e3c0 BW1M119 01117db0
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryScroll) == 0x24, "Data type is of wrong size");

class SubOptionEntryText : public SubOptionEntry
{
public:
	// Constructors

	// BW1W120 0078e3d0 BW1M119 01117d20
	SubOptionEntryText(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&), unsigned char sub_mesh);
	// BW1W120 0078e400 BW1M119 inlined
	~SubOptionEntryText();

	// Override methods

	// BW1W120 0078e410 BW1M119 01117bd0
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e4e0 BW1M119 01117b70
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e4f0 BW1M119 01117a20
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryText) == 0x18, "Data type is of wrong size");

class SubOptionEntryListBox : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */
	int      ScrollAmount;
	int      LastY; /* 0x20 */

	// Constructors

	// BW1W120 0078e580 BW1M119 01117980
	SubOptionEntryListBox(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&),
	                      unsigned char sub_mesh);
	// BW1W120 0078e5c0 BW1M119 inlined
	~SubOptionEntryListBox();

	// Override methods

	// BW1W120 0078e5d0 BW1M119 01117820
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e6a0 BW1M119 011176d0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e750 BW1M119 01117680
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryListBox) == 0x24, "Data type is of wrong size");

class SubOptionEntryFrame : public SubOptionEntry
{
public:
	// Constructors

	// BW1W120 0078e760 BW1M119 011175f0
	SubOptionEntryFrame(int (*set_callback)(CallbackData&), int (*get_callback)(CallbackData&), unsigned char sub_mesh);
	// BW1W120 0078e790 BW1M119 inlined
	~SubOptionEntryFrame();

	// Override methods

	// BW1W120 0078e7a0 BW1M119 011174b0
	virtual void GetSubMeshData(SubMeshDrawData& sub_mesh_data, int param_2, int highlighted);
	// BW1W120 0078e850 BW1M119 01117450
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data);
	// BW1W120 0078e860 BW1M119 01117400
	virtual uint32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};
static_assert(sizeof(SubOptionEntryFrame) == 0x18, "Data type is of wrong size");

#endif /* BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H */
