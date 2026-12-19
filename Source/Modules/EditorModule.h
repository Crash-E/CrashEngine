#pragma once

#include "Module.h"
#include <vector>
#include <functional>

enum class WindowMode { Windowed, Borderless, Fullscreen };
class ImGuiPass;

class EditorModule : public Module
{
public:
	EditorModule();
	~EditorModule();

	bool init() override;
	void update(double dt) override;
	void render() override;
	bool cleanUp() override;

private:
	struct EditorWindow
	{
		const char* name;
		const char* menu;
		bool open;
		std::function<void()> draw;
	};

	void drawMenuBar();
	void drawConsoleWindow();
	void drawWindowOptionsWindow();
	void drawHardwareWindow();
	void drawAboutWindow();

	void setWindowMode(WindowMode newMode);
	void applyWindowSize();

	std::vector<EditorWindow> windows;
	std::unique_ptr<ImGuiPass> imguiPass;

	WindowMode windowMode = WindowMode::Windowed;
	RECT savedRect = {};
	int windowWidth = 1280;
	int windowHeight = 720;
};