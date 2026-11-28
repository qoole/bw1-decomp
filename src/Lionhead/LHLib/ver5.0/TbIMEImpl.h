#ifndef BW1_DECOMP_TB_IME_IMPL_INCLUDED_H
#define BW1_DECOMP_TB_IME_IMPL_INCLUDED_H

#include <windows.h>
#include <imm.h>
#include <string>
#include <vector>

const UINT WM_IME_WIDE_CHAR = 0x410;

namespace slim
{
struct ImeContext
{
	HWND Window;
	HIMC Context;

	// BW1W120 007f45d0 BW1M119 null
	ImeContext(HWND window);
	// BW1W120 007f45f0 BW1M119 null
	~ImeContext();

	// BW1W120 007f4610 BW1M119 null
	int GetCompositionString(DWORD index, wchar_t* buffer, int max_chars);
	// BW1W120 007f4710 BW1M119 null
	void SetCandidateWindow(DWORD list_index, DWORD start, DWORD end);
	// BW1W120 007f4780 BW1M119 null
	BOOL Notify(DWORD action, DWORD index, DWORD value);
	// BW1W120 007f47a0 BW1M119 null
	BOOL GetOpenStatus();
	// BW1W120 007f47b0 BW1M119 null
	BOOL SetOpenStatus(BOOL open);
	// BW1W120 007f47d0 BW1M119 null
	BOOL SetCompositionWindow(COMPOSITIONFORM* form);
	// BW1W120 007f47f0 BW1M119 null
	DWORD GetCandidateList(DWORD index, CANDIDATELIST* list, DWORD length);
};

// BW1W120 007f4570 BW1M119 null
int MultiByteToWide(wchar_t* buffer, const char* text, int max_chars);

struct CandidatePage
{
	DWORD                     Selection;
	DWORD                     PageSize;
	DWORD                     PageStart;
	DWORD                     Count;
	std::vector<std::wstring> Entries;
	DWORD                     Style;
};

class TbIMEImpl
{
public:
	int                        State;
	wchar_t                    Composition[0x100];
	wchar_t                    Result[0x100];
	wchar_t                    CompositionReading[0x100];
	wchar_t                    field_0x608[0x100];
	std::vector<CandidatePage> Candidates;
	bool                       Composing;
	int                        ImeFlags;
	HWND                       Window;
	bool                       Associated;
	HIMC                       Context;
	int                        SelectedIndex;
	unsigned int               MaxLength;

	// BW1W120 007f4810 BW1M119 null
	TbIMEImpl();
	// BW1W120 007f48a0 BW1M119 null
	virtual ~TbIMEImpl();

	// BW1W120 007f4980 BW1M119 null
	void StartComposition();
	// BW1W120 007f4990 BW1M119 null
	void EndComposition();
	// BW1W120 007f49b0 BW1M119 null
	void UpdateComposition(HWND window);
	// BW1W120 007f4a00 BW1M119 null
	void UpdateResult(HWND window);
	// BW1W120 007f4a50 BW1M119 null
	void UpdateCompositionReading(HWND window);
	// BW1W120 007f4d00 BW1M119 null
	BOOL SendWideChar(HWND window, unsigned int code, LPARAM l);
	// BW1W120 007f4d90 BW1M119 null
	BOOL ProcessDBCSChar(HWND window, unsigned int ch, LPARAM l);
	// BW1W120 007f4c10 BW1M119 null
	void ClearCandidates();
	// BW1W120 007f4e80 BW1M119 null
	void SetupWindow(HWND window);
	// BW1W120 007f4f40 BW1M119 null
	bool ProcessNotify(HWND window, WPARAM command, LPARAM l);
	// BW1W120 007f5450 BW1M119 null
	void OpenCandidate(HWND window, DWORD mask);
	// BW1W120 007f5670 BW1M119 null
	void CloseCandidate(HWND window, DWORD mask);
	// BW1W120 007f57b0 BW1M119 null
	void ChangeCandidate(HWND window, DWORD mask);
	// BW1W120 007f4aa0 BW1M119 null
	void UpdateCompositionState(HWND window, WPARAM w, LPARAM l);
	// BW1W120 007f5040 BW1M119 null
	static HKL FindImeLayout(HKL layout);
	// BW1W120 007f5ef0 BW1M119 null
	DWORD SelectLayout(HKL layout);
	// BW1W120 007f51e0 BW1M119 null
	bool ProcessMessage(HWND window, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result);
};
} // namespace slim

#endif
