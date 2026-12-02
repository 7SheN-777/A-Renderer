#ifndef UNICODE
#define UNICODE
#endif // !UNICODE
#include "BaseWindow.h"
#include "World/WorldFactory.h"
#include <shellapi.h>
#include <string_view>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (!argv)
		return 1;

	WorldKind kind = WorldKind::TwoD;
	std::filesystem::path sceneFile = L"scenes/boxes.json";
	for (int i = 1; i < argc; ++i)
	{
		const std::wstring_view arg(argv[i]);
		if (arg == L"--scene")
		{
			if (++i == argc || std::wstring_view(argv[i]).substr(0, 2) == L"--")
			{
				LocalFree(argv);
				MessageBoxW(nullptr, L"--scene requires a JSON file path", L"Scene selection", MB_ICONERROR);
				return 1;
			}
			sceneFile = argv[i];
			kind = WorldKind::ThreeD;
		}
		else if (arg == L"--3d")
			kind = WorldKind::ThreeD;
		else if (arg == L"--2d")
			kind = WorldKind::TwoD;
	}
	LocalFree(argv);

	const wchar_t* worldTitle = kind == WorldKind::ThreeD ? L"3D World" : L"2D World";
	BaseWindow window;

	if (!window.Create(worldTitle, WS_OVERLAPPEDWINDOW))
	{
		return 0;
	}

	RECT rc;
	GetClientRect(window.GetHWND(), &rc);

	FrameBuffer fb(rc.right - rc.left, rc.bottom - rc.top);
	window.SetFrameBuffer(&fb);

	std::unique_ptr<IWorld> world;
	try
	{
		world = CreateWorld(kind, fb, sceneFile);
	}
	catch (const std::exception& error)
	{
		MessageBoxA(window.GetHWND(), error.what(), "World initialization failed", MB_ICONERROR);
		return 1;
	}
	if (kind == WorldKind::ThreeD)
		window.SetRightDragHandler([&world](int dx, int dy) { world->OnMouseLook(dx, dy); });
	int viewportWidth = fb.GetWidth();
	int viewportHeight = fb.GetHeight();
	world->OnResize(viewportWidth, viewportHeight);

	LARGE_INTEGER freq, prev, now;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&prev);

	bool running = true;

	//FPS
	int FrameCount = 0;
	float FPSTimer = 0.0f;
	float FPS = 0.0f;


	MSG msg = {};

	while (running)
	{
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
			{
				running = false;
			}

			if (msg.hwnd == window.GetHWND() && msg.message == WM_KEYDOWN && !(msg.lParam & (1L << 30)))
				world->OnKeyPressed(static_cast<unsigned int>(msg.wParam));

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		if (!running) break;
		if (fb.Empty())
		{
			WaitMessage();
			QueryPerformanceCounter(&prev);
			continue;
		}

		// 计算真实帧间隔
		QueryPerformanceCounter(&now);

		float deltaTime =
			float(now.QuadPart - prev.QuadPart) /
			float(freq.QuadPart);

		prev = now;

		// 显示 FPS
		FrameCount++;
		FPSTimer += deltaTime;

		if (FPSTimer >= 1.0f)
		{
			FPS = FrameCount / FPSTimer;

			wchar_t Title[128];
			swprintf_s(Title, L"%ls | FPS: %.1f", worldTitle, FPS);

			SetWindowTextW(window.GetHWND(), Title);

			FrameCount = 0;
			FPSTimer = 0.0f;
		}



		if (fb.GetWidth() != viewportWidth || fb.GetHeight() != viewportHeight)
		{
			viewportWidth = fb.GetWidth();
			viewportHeight = fb.GetHeight();
			world->OnResize(viewportWidth, viewportHeight);
		}

		world->Update(deltaTime);
		world->Render();
		window.Present(fb);
	}

	return 0;
}
