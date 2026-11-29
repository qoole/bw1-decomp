#ifndef BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H
#define BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H

#include <assert.h> /* For static_assert */

struct NavigatorHeapNode
{
	int Priority; /* 0x0 */
	int Value;

	// Constructors

	// BW1W120 00735ba0 BW1M119 null
	NavigatorHeapNode();
	// BW1W120 00735b80 BW1M119 null
	NavigatorHeapNode(int priority, int value);
};

static_assert(sizeof(NavigatorHeapNode) == 0x8, "NavigatorHeapNode size is incorrect");

class NavigatorHeap
{
public:
	NavigatorHeapNode* Nodes; /* 0x0 */
	int                Count;

	// Constructors

	// BW1W120 00735a20 BW1M119 null
	NavigatorHeap(int capacity);
	// BW1W120 00735a80 BW1M119 null
	~NavigatorHeap();

	// Non-virtual methods

	// BW1W120 007359b0 BW1M119 null
	NavigatorHeapNode Pop();
	// BW1W120 007359f0 BW1M119 null
	void Push(NavigatorHeapNode node);
	// BW1W120 00735a90 BW1M119 null
	void Swap(int first, int second);
	// BW1W120 00735af0 BW1M119 null
	void SiftDown(int index);
	// BW1W120 00735b40 BW1M119 null
	void SiftUp(int index);
};

static_assert(sizeof(NavigatorHeap) == 0x8, "NavigatorHeap size is incorrect");

#endif /* BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H */
