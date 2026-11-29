#ifndef BW1_DECOMP_CREATURE_SELECT_INCLUDED_H
#define BW1_DECOMP_CREATURE_SELECT_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/Prss.h> /* For struct Prss */

#include "Packet.h" /* For enum PACKET_TYPE */

#define CREATURE_SELECT_MENU_WIDTH                  144
#define CREATURE_SELECT_MENU_HEIGHT                 24
#define CREATURE_SELECT_BUTTON_WIDTH                12
#define CREATURE_SELECT_ROW_HEIGHT                  12
#define CREATURE_SELECT_OTHER_CREATURE_PLAYER_COUNT 1

enum CREATURE_SELECT_TYPE
{
	CREATURE_SELECT_TYPE_NEW,
	CREATURE_SELECT_TYPE_OTHER,
	CREATURE_SELECT_TYPE_CONVERT,
};

enum CREATURE_SELECT_BUTTON
{
	CREATURE_SELECT_BUTTON_NONE,
	CREATURE_SELECT_BUTTON_CREATE,
	CREATURE_SELECT_BUTTON_LOAD,
	CREATURE_SELECT_BUTTON_CHOOSE,
	CREATURE_SELECT_BUTTON_REMOVE,
	CREATURE_SELECT_BUTTON_REMOVE_OTHER,
	CREATURE_SELECT_BUTTON_CANCEL,
};

class CreatureSelect : public Prss
{
public:
	bool32_t             MainMenu;
	CREATURE_SELECT_TYPE Type;

	// BW1W120 inlined BW1M119 null
	CreatureSelect() { MainMenu = true; }

	// BW1W120 004f7190 BW1M119 null
	static CreatureSelect* Create(Prss* parent);

	// Override methods

	// BW1W120 004f7210 BW1M119 inlined
	virtual Prss* ProcessTurn();
	// BW1W120 004f7250 BW1M119 inlined
	virtual void Display();
	// BW1W120 004f74d0 BW1M119 inlined
	virtual void ClickFunction(int id, int button, int data);

	// Non-virtual methods

	// BW1W120 004f75b0 BW1M119 inlined
	void ChooseCreature(int creature_type);
};

static_assert(sizeof(CreatureSelect) == 0x18, "CreatureSelect size is incorrect");

#endif /* BW1_DECOMP_CREATURE_SELECT_INCLUDED_H */
