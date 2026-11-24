#pragma once
#ifndef UNICODE
#define UNICODE
#endif // !UNICODE

#include <windows.h>
#include "FrameBuffer.h"

class BaseWindow
{
private:
	HWND m_hwnd;
	FrameBuffer* m_frameBuffer = nullptr;
public:
	BaseWindow() : m_hwnd(NULL) {}

	BOOL Create(
		PCWSTR lpWindowName,
		DWORD dwStyle,
		DWORD dwExStyle = 0,
		int x = CW_USEDEFAULT,
		int y = CW_USEDEFAULT,
		int nWidth = CW_USEDEFAULT,
		int nHeight = CW_USEDEFAULT,
		HWND hWndParent = NULL,
		HMENU hMenu = NULL
	);

	HWND GetHWND() const { return m_hwnd; }

	static LRESULT CALLBACK StaticWindowProc(HWND hwnd, UINT msg, WPARAM wPara, LPARAM lParam);

	void SetFrameBuffer(FrameBuffer* fb) 
	{
		m_frameBuffer = fb;
		if (fb)
		{
			RECT rc;
			GetClientRect(m_hwnd, &rc);
			fb->Resize(rc.right - rc.left, rc.bottom - rc.top);
		}
	}

	void Present(const FrameBuffer& fb, HDC hdc);
	void Present(const FrameBuffer& fb);

private:
	LRESULT MemberWndProc(UINT msg, WPARAM wParam, LPARAM lParam);

	void OnPaint(HDC hdc);

	void OnResize(int width, int height);
};

