#include "Globals.h"
#include "TimerModule.h"
#include <timeapi.h>
#pragma comment(lib, "winmm.lib") 

TimerModule::TimerModule(){}

TimerModule::~TimerModule() {}


bool TimerModule::init()
{
	timeBeginPeriod(1);
	LastFrame = Clock::now();
	return true;
}

void TimerModule::update(double dt)
{
	Clock::time_point now = Clock::now();

	realDt = std::chrono::duration<double>(now - LastFrame).count();
	LastFrame = now;
	gameDt = paused ? 0.0 : realDt * timeScale;

	realTime += realDt;
	gameTime += gameDt;
	frameCount++;
	if (stepping)
	{
		paused = true;
		stepping = false;
	}
}

void TimerModule::limitFrame()
{
	double targetMs = 1000.0 / maxFps;
	double workMs = std::chrono::duration<double, std::milli>(Clock::now() - LastFrame).count();
	if (workMs < targetMs) 
	{
		Sleep(DWORD(targetMs - workMs));
	}
}

bool TimerModule::cleanUp()
{
	timeEndPeriod(1);
	return true;
}
