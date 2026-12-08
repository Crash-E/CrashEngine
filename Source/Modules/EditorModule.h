#pragma once
#include "module.h"
#include <vector>

enum class WindowMode { Windowed, Borderless, Fullscreen };

class EditorModule : public Module
{
public:

	void update(double dt) override;
	bool init() override;
	

private:

	struct EditorWindow
	{
		const char* name;
		const char* menu;                 
		bool open;
		std::function<void()> draw;      
	};
	std::vector<EditorWindow> windows;

	RECT savedRect = {};
	WindowMode windowMode = WindowMode::Windowed;

	std::vector<float> fpsLog;
	std::vector<float> msLog;

	int windowWidth = 1280;
	int windowHeight = 720;

	void applyWindowSize();
	void setWindowMode(WindowMode newMode);

	void drawMenuBar();
	void drawConsoleWindow();
	void drawHardwareWindow();
	void drawWindowOptionsWindow();
	void drawAboutWindow();
};

