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

	FrameBuffer fb(rc.right - rc.left, rc.bottom - rc.top);
	window.SetFrameBuffer(&fb);

	// 渲染器持有画布与相机；场景只负责数据与每帧更新
	Renderer renderer;
	renderer.Attach(&fb);

	DemoScene scene;

	LARGE_INTEGER freq, prev, now;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&prev);

	const Color clearColor{ 30, 30, 30, 255 };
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
		float deltaTime = float(now.QuadPart - prev.QuadPart) / float(freq.QuadPart);
		prev = now;

		// 限制单帧时间，避免窗口拖动或断点导致时间跳变
		deltaTime = std::min(deltaTime, 0.1f);

		// Scene 按真实帧时间更新
		scene.Update(deltaTime);

		renderer.BeginFrame(clearColor);
		scene.Draw(renderer);

		window.Present(fb);
	}

	return 0;
}
