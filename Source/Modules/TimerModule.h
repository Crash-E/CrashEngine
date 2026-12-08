#pragma once

#include "Module.h"
#include <chrono>
#include <vector>
#include <algorithm>

class TimerModule : public Module
{
public:
	TimerModule();
	~TimerModule();

	bool init() override;
	void update(double dt) override;
	bool cleanUp() override;

	void limitFrame();

	double getGameDt() const { return gameDt; }
	double getRealDt() const { return realDt; }
	double getGameTime() const { return gameTime; }
	double getRealTime() const { return realTime; }
	int getFrameCount() const { return frameCount; }

	const char* getName() const override { return "Timers"; }
	void drawEditor() override;
private:
	using Clock = std::chrono::steady_clock;

	void setTimeScale(float scale) { timeScale = std::clamp(scale, 0.0f, 4.0f); }
	void setMaxFps(float fps) { maxFps = fps; }
	void play() { paused = false; }
	void pause() { paused = true; }
	void step() { stepping = true; paused = false; }
	bool isPaused() const { return paused; }

	double realDt = 0.0;
	double gameDt = 0.0;
	double realTime = 0.0;
	double gameTime = 0.0;
	int frameCount = 0;

	float timeScale = 1.0f;
	bool paused = false;
	bool stepping = false;

	float maxFps = 60.0f;

	Clock::time_point lastFrame;

	std::vector<float> fpsLog;
	std::vector<float> msLog;
};