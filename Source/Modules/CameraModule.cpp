#include "Globals.h"
#include "CameraModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "TimerModule.h"
#include "ModuleInput.h"
#include "Keyboard.h"
#include "Mouse.h" 
#include "TriangleModule.h"

CameraModule::CameraModule()
{
	front.Normalize();
}

CameraModule::~CameraModule()
{
}

void CameraModule::update(double dt)
{
	D3D12Module* d3d12 = app->getD3D12();
	aspect = float(d3d12->getWidth()) / float(d3d12->getHeight());

	DirectX::Mouse::State mouse = DirectX::Mouse::Get().GetState();
	DirectX::Keyboard::State keys = DirectX::Keyboard::Get().GetState();

	int wheelDelta = mouse.scrollWheelValue - lastWheel;
	lastWheel = mouse.scrollWheelValue;
	if (wheelDelta != 0 && !ImGui::GetIO().WantCaptureMouse)
		position += front * (wheelDelta / 120.0f) * settings.zoomSpeed;

	TriangleModule* quad = app->getTriangleModule();
	if (keys.F && !wasFDown && !ImGui::GetIO().WantCaptureKeyboard)
		focus(quad->getQuadPosition(), quad->getQuadRadius());
	wasFDown = keys.F;

	if (!ImGui::GetIO().WantCaptureKeyboard)
	{
		float turn = settings.rotateSpeed * (float)app->getTimerModule()->getRealDt();
		if (keys.Left)  rotate(Vector3::Up, turn);
		if (keys.Right) rotate(Vector3::Up, -turn);
		if (keys.Up)    addPitch(turn);
		if (keys.Down)  addPitch(-turn);
	}

	bool looking = mouse.rightButton;
	bool orbiting = (keys.LeftAlt || keys.RightAlt) && mouse.leftButton && !ImGui::GetIO().WantCaptureMouse;

	if (!looking && !orbiting)
	{
		wasDragging = false;
		return;
	}

	if (!wasDragging)
	{
		lastMouseX = mouse.x;
		lastMouseY = mouse.y;
		wasDragging = true;
	}

	int dx = mouse.x - lastMouseX;
	int dy = mouse.y - lastMouseY;
	if (settings.invertY)
		dy = -dy;
	lastMouseX = mouse.x;
	lastMouseY = mouse.y;

	if (orbiting)
	{
		orbit(dx, dy, quad->getQuadPosition());
		return;
	}

	float realDt = (float)app->getTimerModule()->getRealDt();
	float step = settings.moveSpeed * realDt;
	if (keys.LeftShift || keys.RightShift)
		step *= settings.shiftMultiplier;
	float turn = settings.rotateSpeed * realDt;

	Vector3 right = front.Cross(up);
	right.Normalize();

	if (keys.W) position += front * step;
	if (keys.S) position -= front * step;
	if (keys.D) position += right * step;
	if (keys.A) position -= right * step;
	if (keys.E) position += Vector3::Up * step;
	if (keys.Q) position -= Vector3::Up * step;

	rotate(Vector3::Up, -dx * settings.mouseSensitivity * 0.001f);
	addPitch(-dy * settings.mouseSensitivity * 0.001f);
}

Matrix CameraModule::getViewMatrix() const
{
	Matrix world = Matrix::CreateWorld(position, front, up);
	return world.Invert();
}

Matrix CameraModule::getProjectionMatrix() const
{
	return Matrix::CreatePerspectiveFieldOfView(settings.fov, aspect, settings.nearPlane, settings.farPlane);
}

void CameraModule::rotate(const Vector3& axis, float angle)
{
	Quaternion rotation = Quaternion::CreateFromAxisAngle(axis, angle);
	front = Vector3::Transform(front, rotation);
	rebuildUp();
}

float CameraModule::addPitch(float angle)
{
	constexpr float limit = XMConvertToRadians(89.0f);

	float current = asinf(std::clamp(front.y, -1.0f, 1.0f));
	float clamped = std::clamp(current + angle, -limit, limit);
	float applied = clamped - current;

	Vector3 right = front.Cross(up);
	right.Normalize();
	rotate(right, applied);

	return applied;
}

void CameraModule::orbit(int dx, int dy, const Vector3& pivot)
{
	Vector3 offset = position - pivot;

	float yaw = -dx * settings.mouseSensitivity * 0.001f;
	rotate(Vector3::Up, yaw);
	offset = Vector3::Transform(offset, Quaternion::CreateFromAxisAngle(Vector3::Up, yaw));

	Vector3 right = front.Cross(up);
	right.Normalize();
	float pitch = addPitch(-dy * settings.mouseSensitivity * 0.001f);
	offset = Vector3::Transform(offset, Quaternion::CreateFromAxisAngle(right, pitch));

	position = pivot + offset;
	front = pivot - position;
	front.Normalize();
	rebuildUp();
}

void CameraModule::focus(const Vector3& center, float radius)
{
	front = center - position;
	front.Normalize();

	rebuildUp();

	float distance = (radius / sinf(settings.fov * 0.5f)) * 1.2f;

	position = center - front * distance;
}

void CameraModule::resetView()
{
	position = Vector3(0.0f, 10.0f, 10.0f);
	front = Vector3(0.0f, -1.0f, -1.0f);
	front.Normalize();
	up = Vector3::Up;
}

void CameraModule::rebuildUp()
{
	Vector3 right = front.Cross(Vector3::Up);
	right.Normalize();
	up = right.Cross(front);
	up.Normalize();
}

void CameraModule::drawEditor()
{
	if (ImGui::CollapsingHeader("Lens", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("lens"))
	{
		settingLabel("Field of view");
		float fovDegrees = XMConvertToDegrees(settings.fov);
		if (ImGui::InputFloat("##fov", &fovDegrees, 1.0f, 10.0f, "%.1f"))
			settings.fov = XMConvertToRadians(std::clamp(fovDegrees, 30.0f, 120.0f));

		settingFloat("Near plane", settings.nearPlane, 0.01f, 0.01f, settings.farPlane - 0.01f);
		settingFloat("Far plane", settings.farPlane, 10.0f, settings.nearPlane + 0.01f, 10000.0f, "%.0f");
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Movement", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("movement"))
	{
		settingFloat("Move speed", settings.moveSpeed, 0.5f, 0.5f, 50.0f, "%.1f");
		settingFloat("Shift boost", settings.shiftMultiplier, 0.5f, 1.0f, 5.0f, "%.1f");
		settingFloat("Zoom speed", settings.zoomSpeed, 0.1f, 0.1f, 10.0f, "%.1f");
		settingFloat("Arrow turn speed", settings.rotateSpeed, 0.1f, 0.1f, 5.0f, "%.1f");
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Mouse", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("mouse"))
	{
		settingFloat("Sensitivity", settings.mouseSensitivity, 0.25f, 0.25f, 10.0f);
		settingBool("Invert Y", settings.invertY);
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("transform"))
	{
		settingLabel("Position");
		settingVector3("Position", position);

		TriangleModule* quad = app->getTriangleModule();
		if (ImGui::Button("Focus on quad"))
			focus(quad->getQuadPosition(), quad->getQuadRadius());
		ImGui::SameLine();
		if (ImGui::Button("Reset camera"))
		{
			settings = CameraSettings();
			resetView();
		}
	}
}