#pragma once

#include <chrono>

class Timer
{
public:
	void Start();
	void Stop();

	long long Read() const;        // ms
	long long ReadMicro() const;   // µs

private:
	using Clock = std::chrono::steady_clock;

	Clock::time_point startTime;
	Clock::time_point stopTime;
	bool stopped = false;
};
