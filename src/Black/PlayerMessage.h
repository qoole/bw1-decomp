#ifndef BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H
#define BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/Prss.h> /* For struct Prss */

#define PLAYER_MESSAGE_INPUT_LENGTH 48

class PlayerMessage : public Prss
{
public:
	int Player; /* 0x10 */

	PlayerMessage(int player) { Player = player; }

	// BW1W120 0066b580 BW1M119 null
	static PlayerMessage* Create(Prss* parent, int player);

	// Override methods

	// BW1W120 0066b5e0 BW1M119 inlined
	virtual Prss* ProcessTurn();
	// BW1W120 0066b610 BW1M119 inlined
	virtual void Display();
	// BW1W120 0066b620 BW1M119 inlined
	virtual void ClickFunction(int id, int button, int data);
	// BW1W120 0066b630 BW1M119 inlined
	virtual void StringFunction(long id, char* text, int data);
};

#endif /* BW1_DECOMP_PLAYER_MESSAGE_INCLUDED_H */
