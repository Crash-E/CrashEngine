#include "Globals.h"
#include "TimerModule.h"
#include <timeapi.h>
#pragma comment(lib, "winmm.lib") 

TimerModule::TimerModule() {}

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

	fpsLog.push_back((float)(1.0 / realDt));
	msLog.push_back((float)(realDt * 1000.0));
	if (fpsLog.size() > 100) fpsLog.erase(fpsLog.begin());
	if (msLog.size() > 100) msLog.erase(msLog.begin());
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

void TimerModule::drawEditor()
{
	if (ImGui::CollapsingHeader("Stats", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("stats"))
	{
		settingText("FPS", "%.1f", 1.0 / realDt);
		settingText("Frame time", "%.2f ms", realDt * 1000.0);
		settingText("Frame", "%d", frameCount);
		settingText("Real time", "%.2f s", realTime);
		settingText("Game time", "%.2f s", gameTime);
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Playback", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::Button("Play"))  play();
		ImGui::SameLine();
		if (ImGui::Button("Pause")) pause();
		ImGui::SameLine();
		if (ImGui::Button("Step"))  step();
		ImGui::SameLine();
		if (paused) ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Paused");
		else        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "Playing");

		if (beginSettings("playback"))
		{
			settingFloat("Time scale", timeScale, 0.1f, 0.0f, 4.0f);
			settingLabel("Presets");
			if (ImGui::Button("0.5x")) timeScale = 0.5f;
			ImGui::SameLine();
			if (ImGui::Button("1x"))   timeScale = 1.0f;
			ImGui::SameLine();
			if (ImGui::Button("2x"))   timeScale = 2.0f;
			ImGui::SameLine();
			if (ImGui::Button("4x"))   timeScale = 4.0f;
			ImGui::EndTable();
		}
	}

	if (ImGui::CollapsingHeader("Frame limit", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("limit"))
	{
		settingFloat("Max FPS", maxFps, 10.0f, 10.0f, 144.0f, "%.0f");
		settingLabel("Presets");
		if (ImGui::Button("30"))  maxFps = 30.0f;
		ImGui::SameLine();
		if (ImGui::Button("60"))  maxFps = 60.0f;
		ImGui::SameLine();
		if (ImGui::Button("120")) maxFps = 120.0f;
		ImGui::SameLine();
		if (ImGui::Button("144")) maxFps = 144.0f;
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Graphs", ImGuiTreeNodeFlags_DefaultOpen))
	{
		char title[32];
		sprintf_s(title, "Framerate %.1f", fpsLog.back());
		ImGui::PlotHistogram("##framerate", fpsLog.data(), (int)fpsLog.size(), 0, title, 0.0f, 160.0f, ImVec2(-FLT_MIN, 80));
		sprintf_s(title, "Milliseconds %.1f", msLog.back());
		ImGui::PlotHistogram("##milliseconds", msLog.data(), (int)msLog.size(), 0, title, 0.0f, 40.0f, ImVec2(-FLT_MIN, 80));
	}
}