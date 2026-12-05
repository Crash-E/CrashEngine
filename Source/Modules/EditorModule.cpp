#include "Globals.h"
#include "EditorModule.h"
#include "Application.h"
#include "TimerModule.h"
#include "D3D12Module.h"
#include "TriangleModule.h"

void EditorModule::update(double dt)
{
	drawMenuBar();

	TimerModule* timer = app->getTimerModule();

	fpsLog.push_back((float)(1.0 / timer->getRealDt()));
	msLog.push_back((float)(timer->getRealDt() * 1000.0));

	if (fpsLog.size() > 100) fpsLog.erase(fpsLog.begin());
	if (msLog.size() > 100) msLog.erase(msLog.begin());

	if (showTimers)        drawTimersWindow();
	if (showConsole)       drawConsoleWindow();
	if (showHardware)      drawHardwareWindow();
	if (showWindowOptions) drawWindowOptionsWindow();
	if (showGraphics)      drawGraphicsWindow();
	if (showAbout)         drawAboutWindow();

}

void EditorModule::drawMenuBar()
{
	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("View"))
		{
			ImGui::MenuItem("Graphics", nullptr, &showGraphics);
			ImGui::MenuItem("Timers", nullptr, &showTimers);
			ImGui::MenuItem("Console", nullptr, &showConsole);
			ImGui::MenuItem("Window Options", nullptr, &showWindowOptions);
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Help"))
		{
			ImGui::MenuItem("Hardware", nullptr, &showHardware);
			ImGui::MenuItem("About", nullptr, &showAbout);
			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}
}

void EditorModule::drawTimersWindow()
{
	TimerModule* timer = app->getTimerModule();

	ImGui::Begin("Timers", &showTimers);

	ImGui::Text("FPS: %.1f", 1.0 / timer->getRealDt());
	ImGui::Text("Real time: %.3f", timer->getRealTime());
	ImGui::Text("Game time: %.3f", timer->getGameTime());
	ImGui::Text("Real dt: %.4f", timer->getRealDt());
	ImGui::Text("Game dt: %.4f", timer->getGameDt());
	ImGui::Text("Frame: %d", timer->getFrameCount());


	if (ImGui::Button("Play"))
		timer->play();
	ImGui::SameLine();
	if (ImGui::Button("Pause"))
		timer->pause();
	ImGui::SameLine();
	if (ImGui::Button("Step"))
		timer->step();

	float scale = (float)timer->getTimeScale();
	if (ImGui::SliderFloat("Time scale", &scale, 0.0f, 4.0f))
		timer->setTimeScale(scale);

	if (ImGui::Button("0.5x")) timer->setTimeScale(0.5);
	ImGui::SameLine();
	if (ImGui::Button("1x"))   timer->setTimeScale(1.0);
	ImGui::SameLine();
	if (ImGui::Button("2x"))   timer->setTimeScale(2.0);
	ImGui::SameLine();
	if (ImGui::Button("3x"))   timer->setTimeScale(3.0);
	ImGui::SameLine();
	if (ImGui::Button("4x"))   timer->setTimeScale(4.0);

	float maxfps = (float)timer->getMaxFps();
	if (ImGui::SliderFloat("MaxFps", &maxfps, 10.0f, 144.0f))
		timer->setMaxFps(maxfps);

	if (ImGui::Button("10 FPS")) timer->setMaxFps(10.0);
	ImGui::SameLine();
	if (ImGui::Button("30 FPS"))   timer->setMaxFps(30.0);
	ImGui::SameLine();
	if (ImGui::Button("60 FPS"))   timer->setMaxFps(60.0);
	ImGui::SameLine();
	if (ImGui::Button("120 FPS"))   timer->setMaxFps(120.0);
	ImGui::SameLine();
	if (ImGui::Button("144 FPS"))   timer->setMaxFps(144.0);

	char title[25];
	sprintf_s(title, 25, "Framerate %.1f", fpsLog.back());
	ImGui::PlotHistogram("##framerate", fpsLog.data(), (int)fpsLog.size(), 0, title, 0.0f, 160.0f, ImVec2(310, 100));
	sprintf_s(title, 25, "Milliseconds %.1f", msLog.back());
	ImGui::PlotHistogram("##milliseconds", msLog.data(), (int)msLog.size(), 0, title, 0.0f, 40.0f, ImVec2(310, 100));


	ImGui::End();

}

void EditorModule::drawConsoleWindow()
{
	ImGui::Begin("Console", &showConsole);

	if (ImGui::Button("Clear"))
		logLines.clear();

	for (const std::string& line : logLines)
		ImGui::TextUnformatted(line.c_str());

	ImGui::End();
}

void EditorModule::drawHardwareWindow()
{
	ImGui::Begin("Hardware", &showHardware);

	SYSTEM_INFO sysInfo;
	GetSystemInfo(&sysInfo);

	MEMORYSTATUSEX mem = {};
	mem.dwLength = sizeof(mem);
	GlobalMemoryStatusEx(&mem);

	ImGui::Text("CPU cores: %u", sysInfo.dwNumberOfProcessors);
	ImGui::Text("System RAM: %.1f GB", mem.ullTotalPhys / (1024.0 * 1024.0 * 1024.0));
	ImGui::Text("RAM in use: %u%%", mem.dwMemoryLoad);

	ImGui::Separator();

	IDXGIAdapter4* adapter = app->getD3D12()->getAdapter();

	DXGI_ADAPTER_DESC1 desc = {};
	adapter->GetDesc1(&desc);

	DXGI_QUERY_VIDEO_MEMORY_INFO memInfo = {};
	adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memInfo);

	const double MB = 1024.0 * 1024.0;
	ImGui::Text("GPU: %ls", desc.Description);
	ImGui::Text("VRAM total: %.0f MB", desc.DedicatedVideoMemory / MB);
	ImGui::Text("VRAM budget: %.0f MB", memInfo.Budget / MB);
	ImGui::Text("VRAM in use: %.1f MB", memInfo.CurrentUsage / MB);

	ImGui::End();

}

void EditorModule::drawWindowOptionsWindow()
{
	ImGui::Begin("Window Options", &showWindowOptions);

	bool isFullscreen = (windowMode == WindowMode::Fullscreen);
	if (ImGui::Checkbox("Fullscreen", &isFullscreen))
		setWindowMode(isFullscreen ? WindowMode::Fullscreen : WindowMode::Windowed);

	bool isBorderless = (windowMode == WindowMode::Borderless);
	if (ImGui::Checkbox("Borderless", &isBorderless))
		setWindowMode(isBorderless ? WindowMode::Borderless : WindowMode::Windowed);

	ImGui::Separator();

	ImGui::InputInt("Width", &windowWidth);
	ImGui::InputInt("Height", &windowHeight);

	if (ImGui::Button("1280x720")) { windowWidth = 1280; windowHeight = 720;  applyWindowSize(); }
	ImGui::SameLine();
	if (ImGui::Button("1600x900")) { windowWidth = 1600; windowHeight = 900;  applyWindowSize(); }
	ImGui::SameLine();
	if (ImGui::Button("1920x1080")) { windowWidth = 1920; windowHeight = 1080; applyWindowSize(); }

	if (ImGui::Button("Apply"))
		applyWindowSize();

	ImGui::End();

}

void EditorModule::drawGraphicsWindow()
{
	ImGui::Begin("Graphics", &showGraphics);
	ImGui::ColorPicker4("Background", app->getD3D12()->getClearColor(),
		ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_AlphaBar);

	const char* samplerNames[] = { "Wrap + Bilinear", "Clamp + Bilinear", "Wrap + Point", "Clamp + Point" };

	int index = app->getTriangleModule()->getSamplerIndex();
	if (ImGui::Combo("Sampler", &index, samplerNames, IM_ARRAYSIZE(samplerNames)))
		app->getTriangleModule()->setSamplerIndex(index);

	ImGui::End();

}

void EditorModule::drawAboutWindow()
{
	ImGui::Begin("About", &showAbout);

	ImGui::Text("Crash Engine");
	ImGui::Text("Author: Walid Nakad");
	ImGui::Text("C++ engine made with DirectX");
	ImGui::Separator();

	ImGui::Text("Libraries:");
	ImGui::Text("	ImGui %s", IMGUI_VERSION);
	ImGui::Text("	DirectX12");
	ImGui::Separator();

	ImGui::Text("License: MIT");

	ImGui::End();


}

void EditorModule::setWindowMode(WindowMode newMode)
{
	if (newMode == windowMode)
		return;

	HWND hWnd = app->getD3D12()->getHwnd();

	if (newMode == WindowMode::Fullscreen)
		GetWindowRect(hWnd, &savedRect);

	LONG_PTR style = (newMode == WindowMode::Windowed)
		? (WS_OVERLAPPEDWINDOW | WS_VISIBLE)
		: (WS_POPUP | WS_VISIBLE);
	SetWindowLongPtr(hWnd, GWL_STYLE, style);

	if (newMode == WindowMode::Fullscreen)
	{
		MONITORINFO monitor = {};
		monitor.cbSize = sizeof(monitor);
		GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &monitor);
		RECT m = monitor.rcMonitor;

		SetWindowPos(hWnd, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top,
			SWP_FRAMECHANGED | SWP_SHOWWINDOW);
	}
	else if (windowMode == WindowMode::Fullscreen)
	{
		SetWindowPos(hWnd, nullptr,
			savedRect.left, savedRect.top,
			savedRect.right - savedRect.left, savedRect.bottom - savedRect.top,
			SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
	}
	else
	{
		SetWindowPos(hWnd, nullptr, 0, 0, 0, 0,
			SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
	}

	windowMode = newMode;
}

void EditorModule::applyWindowSize()
{
	HWND hWnd = app->getD3D12()->getHwnd();
	setWindowMode(WindowMode::Windowed);

	MONITORINFO monitor = {};
	monitor.cbSize = sizeof(monitor);
	GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &monitor);
	int maxW = monitor.rcMonitor.right - monitor.rcMonitor.left;
	int maxH = monitor.rcMonitor.bottom - monitor.rcMonitor.top;

	windowWidth = std::clamp(windowWidth, 320, maxW);
	windowHeight = std::clamp(windowHeight, 240, maxH);

	RECT r = { 0, 0, windowWidth, windowHeight };
	AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);

	SetWindowPos(hWnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
		SWP_NOMOVE | SWP_NOZORDER);
}
