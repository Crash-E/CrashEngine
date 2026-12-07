#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"
#include "D3D12Module.h"
#include "TimerModule.h"
#include "EditorModule.h"
#include "ResourceModule.h"
#include "TriangleModule.h"
#include "ShaderDescModule.h"
#include "SamplerModule.h"
#include "CameraModule.h"

Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    timer = new TimerModule();
    modules.push_back(timer);
    d3d12 = new D3D12Module((HWND)hWnd);
    modules.push_back(d3d12);
    resource = new ResourceModule();
    modules.push_back(resource);
    shaderDesc = new ShaderDescModule();
    modules.push_back(shaderDesc);
	sampler = new SamplerModule();
    modules.push_back(sampler);
    triangle = new TriangleModule();
    modules.push_back(triangle);
	camera = new CameraModule();
	modules.push_back(camera);
    modules.push_back(new EditorModule());
    modules.push_back(new ModuleInput((HWND)hWnd));
}

Application::~Application()
{
    cleanUp();

	for(auto it = modules.rbegin(); it != modules.rend(); ++it)
    {
        delete *it;
    }
}
 
bool Application::init()
{
	bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update(timer->getGameDt());

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
        timer->limitFrame();
    }
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
