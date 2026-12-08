#pragma once

#include "Module.h"
#include <chrono>

class TimerModule :public Module
{
public:
	TimerModule();
	~TimerModule();

	bool init() override;
	void update(double dt) override;
	bool cleanUp() override;

	void limitFrame();
	void play() {paused = false;}
	void pause() {paused = true;}
	void step() { stepping = true; paused = false;}

	
	double getGameDt() const { return gameDt; }
	double getRealDt() const { return realDt; }
	double getGameTime() const { return gameTime; }
	double getRealTime() const { return realTime; }
	int getFrameCount() const { return frameCount; }
	bool isPaused() const { return paused; }
	double getTimeScale() const { return timeScale; }
	double getMaxFps() const { return maxFps; }
	const char* getName() const override { return "Timers"; }

	void setTimeScale(double scale) {
		if (scale >= 4.0)
			timeScale = 4.0;
		else if (scale <= 0.0)
			timeScale = 0.0;
		else
			timeScale = scale;
	}
	void setMaxFps(double fps) { maxFps = fps; }

	void drawEditor() override;
private:
	double realDt = 0.0;
	double gameDt = 0.0;
	
	float timeScale = 1.0;
	double realTime = 0.0;
	double gameTime = 0.0;
	int frameCount = 0;
	float maxFps = 60.0;

	bool paused = false;
	bool stepping = false;

	using Clock = std::chrono::steady_clock;
	Clock::time_point LastFrame;

	std::vector<float> fpsLog;
	std::vector<float> msLog;
};

