#pragma once

#include "Module.h"
#include <vector>
#include <functional>

enum class WindowMode { Windowed, Borderless, Fullscreen };

class EditorModule : public Module
{
public:
	bool init() override;
	void update(double dt) override;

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

	WindowMode windowMode = WindowMode::Windowed;
	RECT savedRect = {};
	int windowWidth = 1280;
	int windowHeight = 720;
};