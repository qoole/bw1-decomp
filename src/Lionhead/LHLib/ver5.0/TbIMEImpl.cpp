#include <Lionhead/LHLib/ver5.0/TbIMEImpl.h>

namespace slim
{
int MultiByteToWide(wchar_t* buffer, const char* text, int max_chars)
{
	int length = MultiByteToWideChar(CP_ACP, 0, text, -1, buffer, max_chars - 1);
	buffer[0xff] = 0;
	return length;
}

ImeContext::ImeContext(HWND window)
{
	Window = window;
	Context = ImmGetContext(window);
}

ImeContext::~ImeContext()
{
	if (Context != NULL)
	{
		ImmReleaseContext(Window, Context);
	}
}

int ImeContext::GetCompositionString(DWORD index, wchar_t* buffer, int max_chars)
{
	char text[0x200];
	int  length = ImmGetCompositionStringA(Context, index, text, sizeof(text));
	if (length >= 0)
	{
		text[length] = 0;
		length = MultiByteToWide(buffer, text, max_chars);
	}
	return length;
}

void ImeContext::SetCandidateWindow(DWORD list_index, DWORD start, DWORD end)
{
	Notify(NI_SETCANDIDATE_PAGESIZE, list_index, end - start);
	Notify(NI_SETCANDIDATE_PAGESTART, list_index, start);
}

BOOL ImeContext::Notify(DWORD action, DWORD index, DWORD value)
{
	return ImmNotifyIME(Context, action, index, value);
}

BOOL ImeContext::GetOpenStatus()
{
	return ImmGetOpenStatus(Context);
}

BOOL ImeContext::SetOpenStatus(BOOL open)
{
	return ImmSetOpenStatus(Context, open);
}

BOOL ImeContext::SetCompositionWindow(COMPOSITIONFORM* form)
{
	return ImmSetCompositionWindow(Context, form);
}

DWORD ImeContext::GetCandidateList(DWORD index, CANDIDATELIST* list, DWORD length)
{
	return ImmGetCandidateListA(Context, index, list, length);
}

TbIMEImpl::TbIMEImpl() : Composing(false), Window(NULL), Associated(false), Context(NULL), SelectedIndex(-1)
{
	Composition[0] = 0;
	Result[0] = 0;
	field_0x608[0] = 0;
	CompositionReading[0] = 0;
}

void TbIMEImpl::StartComposition()
{
	Composing = true;
}

void TbIMEImpl::EndComposition()
{
	Composing = false;
	Composition[0] = 0;
}

void TbIMEImpl::UpdateComposition(HWND window)
{
	ImeContext context(window);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_COMPSTR, Composition, 0x100) < 0)
		{
			Composition[0] = 0;
		}
	}
}

void TbIMEImpl::UpdateResult(HWND window)
{
	ImeContext context(window);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_RESULTSTR, Result, 0x100) < 0)
		{
			Result[0] = 0;
		}
	}
}

void TbIMEImpl::UpdateCompositionReading(HWND window)
{
	ImeContext context(window);
	if (context.Context != NULL)
	{
		if (context.GetCompositionString(GCS_COMPREADSTR, CompositionReading, 0x100) < 0)
		{
			CompositionReading[0] = 0;
		}
	}
}

TbIMEImpl::~TbIMEImpl()
{
	if (Context != NULL)
	{
		if (Associated && Window != NULL)
		{
			ImmAssociateContext(Window, NULL);
		}
		ImmDestroyContext(Context);
	}
}

BOOL TbIMEImpl::SendWideChar(HWND window, unsigned int code, LPARAM l)
{
	if (code & 0xff00)
	{
		code &= 0xffff;
		code = (code >> 8) | ((code & 0xff) << 8);
	}
	else
	{
		code &= 0xffff;
	}
	DWORD wide = 0;
	if (MultiByteToWideChar(CP_ACP, 0, (char*)&code, strlen((char*)&code), (wchar_t*)&wide, 1) == 1)
	{
		SendMessage(window, WM_IME_WIDE_CHAR, wide & 0xffff, l);
	}
	return TRUE;
}

BOOL TbIMEImpl::ProcessDBCSChar(HWND window, unsigned int ch, LPARAM l)
{
	BOOL handled = TRUE;
	if (IsDBCSLeadByte(ch))
	{
		MSG msg;
		int retries = 10;
		while (!PeekMessage(&msg, window, WM_CHAR, WM_CHAR, PM_REMOVE))
		{
			if (--retries == 0)
			{
				return TRUE;
			}
		}
		DWORD pair = (msg.wParam & 0xff) << 8 | (ch & 0xff);
		DWORD wide = 0;
		if (MultiByteToWideChar(CP_ACP, 0, (char*)&pair, 2, (wchar_t*)&wide, 1) == 1)
		{
			SendMessage(window, WM_IME_WIDE_CHAR, wide & 0xffff, l);
		}
	}
	else
	{
		handled = FALSE;
	}
	return handled;
}

void TbIMEImpl::ClearCandidates()
{
	Candidates.clear();
	Composition[0] = 0;
}

void TbIMEImpl::SetupWindow(HWND window)
{
	ImeContext context(window);
	if (context.Context != NULL)
	{
		if (!context.GetOpenStatus())
		{
			ClearCandidates();
			COMPOSITIONFORM point;
			point.dwStyle = CFS_POINT;
			point.ptCurrentPos.x = 0;
			point.ptCurrentPos.y = 0;
			context.SetCompositionWindow(&point);
		}
		COMPOSITIONFORM area;
		area.dwStyle = CFS_RECT;
		area.ptCurrentPos.x = 0;
		area.ptCurrentPos.y = 0;
		area.rcArea.bottom = 0;
		area.rcArea.top = 0;
		area.rcArea.left = 0;
		area.rcArea.right = 0;
		context.SetCompositionWindow(&area);
	}
}

bool TbIMEImpl::ProcessNotify(HWND window, WPARAM command, LPARAM l)
{
	switch (command)
	{
	case IMN_OPENCANDIDATE: {
		OpenCandidate(window, l);
		MSG msg;
		int pending = 200;
		while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE) && pending-- != 0)
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		return true;
	}
	case IMN_CLOSECANDIDATE:
		CloseCandidate(window, l);
		return true;
	case IMN_CHANGECANDIDATE:
		ChangeCandidate(window, l);
		return true;
	case IMN_SETOPENSTATUS:
		SetupWindow(window);
		return true;
	}
	return false;
}

DWORD TbIMEImpl::SelectLayout(HKL layout)
{
	char description[0x100];
	ImmGetDescriptionA(layout, description, sizeof(description));
	MultiByteToWide(field_0x608, description, 0x100);
	ImeFlags = -1;
	if (wcscmp(field_0x608, L"\x6ce8\x97f3\x8f38\x5165\x6cd5 4.1 \x7248") == 0)
	{
		ImeFlags &= ~1;
	}
	return ImmGetProperty(layout, IGP_PROPERTY);
}

bool TbIMEImpl::ProcessMessage(HWND window, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result)
{
	bool pass = true;
	switch (msg)
	{
	case WM_INPUTLANGCHANGEREQUEST: {
		HKL layout = FindImeLayout((HKL)l);
		if (layout != NULL)
		{
			l = (LPARAM)layout;
		}
		else
		{
			pass = false;
		}
		break;
	}
	case WM_INPUTLANGCHANGE:
		SelectLayout((HKL)l);
	case WM_IME_COMPOSITION:
		UpdateCompositionState(window, w, l);
		if (!(l & GCS_RESULTSTR))
		{
			result = 1;
			pass = false;
		}
		break;
	case WM_CHAR:
		if (ProcessDBCSChar(window, (WORD)w, l))
		{
			result = 1;
			pass = false;
		}
		break;
	case WM_IME_STARTCOMPOSITION:
		StartComposition();
		break;
	case WM_IME_ENDCOMPOSITION:
		EndComposition();
		break;
	case WM_IME_SETCONTEXT:
		l &= ~(ISC_SHOWUICOMPOSITIONWINDOW | ISC_SHOWUIGUIDELINE | ISC_SHOWUIALLCANDIDATEWINDOW);
		break;
	case WM_IME_NOTIFY:
		result = 1;
		pass = !ProcessNotify(window, w, l);
		break;
	case WM_IME_CHAR:
		if (SendWideChar(window, (WORD)w, l))
		{
			result = 1;
			pass = false;
		}
		break;
	}
	return pass;
}
} // namespace slim
