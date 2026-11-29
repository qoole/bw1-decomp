#include "TOMnavigator.h"

#include <windows.h> /* For CP_ACP, MB_PRECOMPOSED, MultiByteToWideChar, WideCharToMultiByte */

#include <string.h> /* For strcpy, strlen */
#include <wchar.h>  /* For wcscpy, wcslen */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "TextConversion.h" /* For class TextConversion */

TextConversion::TextConversion(wchar_t* text)
{
	int length = wcslen(text) + 2;
	Wide = new wchar_t[length];
	wcscpy(Wide, text);
	Narrow = new char[length];
	int converted = WideCharToMultiByte(CP_ACP, 0, text, -1, Narrow, length, NULL, NULL);
	Narrow[converted] = 0;
}

TextConversion::TextConversion(char* text)
{
	Narrow = new char[strlen(text) + 2];
	strcpy(Narrow, text);
	int length = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, -1, Wide, 0);
	Wide = new wchar_t[length + 1];
	int converted = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, strlen(text), Wide, length);
	Wide[converted] = 0;
}

TextConversion::~TextConversion()
{
	if (Narrow != NULL)
		delete Narrow;
	if (Wide != NULL)
		delete Wide;
}

NavigatorHeapNode NavigatorHeap::Pop()
{
	Count--;
	Swap(0, Count);
	SiftDown(0);
	return Nodes[Count];
}

void NavigatorHeap::Push(NavigatorHeapNode node)
{
	Nodes[Count] = node;
	Count++;
	SiftUp(Count - 1);
}

NavigatorHeap::NavigatorHeap(int capacity)
{
	Count = 0;
	Nodes = NEW(31) NavigatorHeapNode[capacity];
}

NavigatorHeap::~NavigatorHeap()
{
	delete[] Nodes;
}

void NavigatorHeap::Swap(int first, int second)
{
	NavigatorHeapNode temp;
	temp = Nodes[first];
	Nodes[first] = Nodes[second];
	Nodes[second] = temp;
}

void NavigatorHeap::SiftDown(int index)
{
	for (;;)
	{
		int child = 2 * index + 1;
		int right = 2 * index + 2;
		if (right < Count)
		{
			if (Nodes[right].Priority > Nodes[child].Priority)
				child = right;
		}
		else if (child >= Count)
			break;
		if (Nodes[child].Priority <= Nodes[index].Priority)
			break;
		Swap(child, index);
		index = child;
	}
}

void NavigatorHeap::SiftUp(int index)
{
	while (index)
	{
		int parent = (index - 1) / 2;
		if (Nodes[parent].Priority >= Nodes[index].Priority)
			break;
		Swap(parent, index);
		index = parent;
	}
}

NavigatorHeapNode::NavigatorHeapNode(int priority, int value)
{
	Value = value;
	Priority = priority;
}

NavigatorHeapNode::NavigatorHeapNode()
{
	Value = 0;
	Priority = 0;
}
