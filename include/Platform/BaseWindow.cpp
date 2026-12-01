#include "BaseWindow.h"
#include <windowsx.h>

BOOL BaseWindow::Create(
	PCWSTR lpWindowName,
	DWORD dwStyle,
	DWORD dwExStyle,
	int x,
	int y,
	int nWidth,
	int nHeight,
	HWND hWndParent,
	HMENU hMenu
)
{
	WNDCLASS wc = {};
	wc.lpfnWndProc = BaseWindow::StaticWindowProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpszClassName = L"BaseWindowClass";
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

	RegisterClass(&wc);

	m_hwnd = CreateWindowEx(
		dwExStyle,
		L"BaseWindowClass",
		lpWindowName,
		dwStyle,
		x, y, nWidth, nHeight,
		hWndParent,
		hMenu,
		GetModuleHandle(NULL),
		this
	);

	if (m_hwnd == NULL)
		return FALSE;

	ShowWindow(m_hwnd, SW_SHOW);
	UpdateWindow(m_hwnd);

	return TRUE;
}

LRESULT CALLBACK BaseWindow::StaticWindowProc(HWND hwnd, UINT msg, WPARAM wPara, LPARAM lParam)
{
	BaseWindow* pThis = nullptr;

	if (msg == WM_NCCREATE)
	{
		CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
		pThis = reinterpret_cast<BaseWindow*>(pCreate->lpCreateParams);
		SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
		pThis->m_hwnd = hwnd;
	}
	else
	{
		pThis = reinterpret_cast<BaseWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
	}

	if (pThis)
	{
		return pThis->MemberWndProc(msg, wPara, lParam);
	}
	else
	{
		return DefWindowProc(hwnd, msg, wPara, lParam);
	}
}



LRESULT BaseWindow::MemberWndProc(UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_RBUTTONDOWN:
		if (m_rightDrag)
		{
			m_lastMouse = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			SetCapture(m_hwnd);
			m_dragging = GetCapture() == m_hwnd;
			return 0;
		}
		break;
	case WM_MOUSEMOVE:
		if (m_dragging && (wParam & MK_RBUTTON))
		{
			const POINT next{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			m_rightDrag(next.x - m_lastMouse.x, next.y - m_lastMouse.y);
			m_lastMouse = next;
			return 0;
		}
		break;
	case WM_RBUTTONUP:
	case WM_KILLFOCUS:
	case WM_CANCELMODE:
		if (m_dragging && GetCapture() == m_hwnd) ReleaseCapture();
		m_dragging = false;
		break;
	case WM_CAPTURECHANGED:
		m_dragging = false;
		break;
	case WM_PAINT:{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(m_hwnd, &ps);
		OnPaint(hdc);
		EndPaint(m_hwnd, &ps);
		return 0;
	}
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_SIZE:
		OnResize(LOWORD(lParam), HIWORD(lParam));
		return 0;
	}
	return DefWindowProc(m_hwnd, msg, wParam, lParam);
}

void BaseWindow::Present(const FrameBuffer& fb, HDC hdc)
{
	if (!hdc || fb.Empty())
		return;

	BITMAPINFO BMI = {};
	BMI.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	BMI.bmiHeader.biWidth = fb.GetWidth();
	BMI.bmiHeader.biHeight = -fb.GetHeight();
	BMI.bmiHeader.biPlanes = 1;
	BMI.bmiHeader.biBitCount = 32;
	BMI.bmiHeader.biCompression = BI_RGB;

	StretchDIBits(
		hdc,
		0,0,fb.GetWidth(),fb.GetHeight(),
		0,0,fb.GetWidth(),fb.GetHeight(),
		fb.Data(),
		&BMI,
		DIB_RGB_COLORS,
		SRCCOPY
	);
}

void BaseWindow::Present(const FrameBuffer& fb) {
	HDC hdc = GetDC(m_hwnd);
	Present(fb, hdc);
	ReleaseDC(m_hwnd, hdc); 
}

void BaseWindow::OnPaint(HDC hdc)
{
	if(m_frameBuffer)
		Present(*m_frameBuffer, hdc);
}

void BaseWindow::OnResize(int width, int height)
{
	if(m_frameBuffer)
		m_frameBuffer->Resize(width, height);
}
