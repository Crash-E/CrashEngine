#include "Globals.h"
#include "EditorModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ShaderDescModule.h"
#include "SceneModule.h"
#include "ImGuiPass.h"
#include "ImGuizmo.h"


EditorModule::EditorModule()
{

}

EditorModule::~EditorModule()
{

}

bool EditorModule::init()
{
	D3D12Module* d3d12 = app->getD3D12();
	ShaderDescModule* descriptors = app->getShaderDescModule();
	UINT fontSlot = descriptors->AllocateDescriptor();
	imguiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), d3d12->getHwnd(), descriptors -> GetCPUHandle(fontSlot), descriptors->GetGPUHandle(fontSlot));

	ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;

	for (Module* module : app->getModules())
	{
		if (module->getName())
			windows.push_back({ module->getName(), "View", module->isEditorOpenByDefault(), [module]() { module->drawEditor(); } });
	}
	windows.push_back({ "Console",        "View", true,  [this]() { drawConsoleWindow(); } });
	windows.push_back({ "Window Options", "View", false, [this]() { drawWindowOptionsWindow(); } });
	windows.push_back({ "Hardware",       "Help", false, [this]() { drawHardwareWindow(); } });
	windows.push_back({ "About",          "Help", false, [this]() { drawAboutWindow(); } });

	return true;
}

void EditorModule::update(double dt)
{
	imguiPass->startFrame();
	ImGuizmo::BeginFrame();
	drawMenuBar();
	app->getSceneModule()->drawSceneWindow();

	for (EditorWindow& window : windows)
	{
		if (!window.open)
			continue;

		if (ImGui::Begin(window.name, &window.open))
			window.draw();
		ImGui::End();
	}
}

void EditorModule::render()
{
	D3D12Module* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getBackBufferRTV();
	commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

	ID3D12DescriptorHeap* heaps[] = { app->getShaderDescModule()->GetHeap() };
	commandList->SetDescriptorHeaps(1, heaps);

	imguiPass->record(commandList);

}

bool EditorModule::cleanUp()
{
	app->getD3D12()->flush();
	imguiPass.reset();

	return true;

}

void EditorModule::drawMenuBar()
{
	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("View"))
		{
			for (EditorWindow& window : windows)
				if (strcmp(window.menu, "View") == 0)
					ImGui::MenuItem(window.name, nullptr, &window.open);
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Help"))
		{
			for (EditorWindow& window : windows)
				if (strcmp(window.menu, "Help") == 0)
					ImGui::MenuItem(window.name, nullptr, &window.open);
			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}
}

void EditorModule::drawConsoleWindow()
{
	if (ImGui::Button("Clear"))
		logLines.clear();

	for (const std::string& line : logLines)
		ImGui::TextUnformatted(line.c_str());
}

void EditorModule::drawWindowOptionsWindow()
{
	if (ImGui::CollapsingHeader("Mode", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::RadioButton("Windowed", windowMode == WindowMode::Windowed))     setWindowMode(WindowMode::Windowed);
		ImGui::SameLine();
		if (ImGui::RadioButton("Borderless", windowMode == WindowMode::Borderless)) setWindowMode(WindowMode::Borderless);
		ImGui::SameLine();
		if (ImGui::RadioButton("Fullscreen", windowMode == WindowMode::Fullscreen)) setWindowMode(WindowMode::Fullscreen);
	}

	if (ImGui::CollapsingHeader("Size", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("size"))
	{
		settingLabel("Width");
		ImGui::InputInt("##width", &windowWidth);
		settingLabel("Height");
		ImGui::InputInt("##height", &windowHeight);

		settingLabel("");
		if (ImGui::Button("Apply")) applyWindowSize();

		settingLabel("Presets");
		if (ImGui::Button("720p")) { windowWidth = 1280; windowHeight = 720;  applyWindowSize(); }
		ImGui::SameLine();
		if (ImGui::Button("900p")) { windowWidth = 1600; windowHeight = 900;  applyWindowSize(); }
		ImGui::SameLine();
		if (ImGui::Button("1080p")) { windowWidth = 1920; windowHeight = 1080; applyWindowSize(); }

		ImGui::EndTable();
	}
}

void EditorModule::drawHardwareWindow()
{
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
}

void EditorModule::drawAboutWindow()
{
	ImGui::Text("Crash Engine");
	ImGui::Text("Author: Walid Nakad");
	ImGui::Text("C++ engine made with DirectX 12");
	ImGui::Separator();

	ImGui::Text("Libraries:");
	ImGui::Text("	Dear ImGui %s", IMGUI_VERSION);
	ImGui::Text("	DirectXTex");
	ImGui::Text("	DirectX Tool Kit");
	ImGui::Text("	debug-draw");
	ImGui::Text("	WinPixEventRuntime");
	ImGui::Separator();

	ImGui::Text("License: MIT");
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