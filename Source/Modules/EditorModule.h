#pragma once
#include "module.h"
#include <vector>

enum class WindowMode { Windowed, Borderless, Fullscreen };

class EditorModule : public Module
{
public:

	void update(double dt) override;

	

private:
	bool showAbout = false;
	bool showTimers = false;
	bool showConsole = false;
	bool showHardware = false;
	bool showWindowOptions = false;
	bool showGraphics = false;

	RECT savedRect = {};
	WindowMode windowMode = WindowMode::Windowed;

	std::vector<float> fpsLog;
	std::vector<float> msLog;

	int windowWidth = 1280;
	int windowHeight = 720;

	void applyWindowSize();
	void setWindowMode(WindowMode newMode);

	void drawMenuBar();
	void drawTimersWindow();
	void drawConsoleWindow();
	void drawHardwareWindow();
	void drawWindowOptionsWindow();
	void drawGraphicsWindow();
	void drawAboutWindow();
};

