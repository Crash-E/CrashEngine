#include "Globals.h"
#include "Timer.h"


void Timer::Start()
{
	startTime = Clock::now();
	stopped = false;            
}

void Timer::Stop() 
{
	stopTime = Clock::now();
	stopped = true;
		
}

long long Timer::Read() const
{

	Clock::time_point A;
	if (stopped) {
		A = stopTime;
	}
	else {
		A = Clock::now();
	}

	return std::chrono::duration_cast<std::chrono::milliseconds>(A - startTime).count();

}

long long Timer::ReadMicro() const
{

	Clock::time_point A;
	if (stopped) {
		A = stopTime;
	}
	else {
		A = Clock::now();
	}

	return std::chrono::duration_cast<std::chrono::microseconds>(A - startTime).count();

}