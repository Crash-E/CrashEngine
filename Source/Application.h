#pragma once

#include "Globals.h"

#include <algorithm>
#include <vector>

class Module;
class ResourceModule;
class TimerModule;
class TriangleModule;
class ShaderDescModule;
class SamplerModule;
class CameraModule;
class D3D12Module;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

	ResourceModule* getResourceModule() const { return resource; }
	TimerModule* getTimerModule() const { return timer; }
	D3D12Module* getD3D12() const { return d3d12; }
	TriangleModule* getTriangleModule() const { return triangle; }
	SamplerModule* getSamplerModule() const { return sampler; }
	ShaderDescModule* getShaderDescModule() const { return shaderDesc; }
	CameraModule* getCameraModule() const { return camera; }
	const std::vector<Module*>& getModules() const { return modules; }

	bool                        isPaused() const { return paused; }
	bool                        setPaused(bool p) { paused = p; return paused; }

private:
	enum { MAX_FPS_TICKS = 30 };
	typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

	std::vector<Module*> modules;

	bool      paused = false;

	ResourceModule* resource = nullptr;
	TimerModule* timer = nullptr;
	D3D12Module* d3d12 = nullptr;
	TriangleModule* triangle = nullptr;
	ShaderDescModule* shaderDesc = nullptr;
	SamplerModule* sampler = nullptr;
	CameraModule* camera = nullptr;	
};

extern Application* app;
