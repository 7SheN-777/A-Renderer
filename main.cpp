#ifndef UNICODE
#define UNICODE
#endif // !UNICODE
#include "BaseWindow.h"
#include "Render.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
	BaseWindow window;

	if (!window.Create(L"My window", WS_OVERLAPPEDWINDOW))
	{
		return 0;
	}

	RECT rc;
	GetClientRect(window.GetHWND(), &rc);
	int w = rc.right - rc.left;
	int h = rc.bottom - rc.top;

	FrameBuffer fb(w, h);
	window.SetFrameBuffer(&fb);

	LARGE_INTEGER freq, start, now;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&start);

	bool running = true;

	MSG msg = {};
	
	while (running)
	{
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
			{
				running = false;
			}

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		QueryPerformanceCounter(&now);
		float time = float(now.QuadPart - start.QuadPart) / float(freq.QuadPart);

		Render(fb, time);
		window.Present(fb);
	}

	return 0;
}