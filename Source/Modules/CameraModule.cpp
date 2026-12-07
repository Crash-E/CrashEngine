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
		position += front * (wheelDelta / 120.0f) * zoomSpeed;

	TriangleModule* quad = app->getTriangleModule();
	if (keys.F && !wasFDown && !ImGui::GetIO().WantCaptureKeyboard)
		focus(quad->getQuadPosition(), quad->getQuadRadius());
	wasFDown = keys.F;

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
	lastMouseX = mouse.x;
	lastMouseY = mouse.y;

	// orbit around the quad, nothing else this frame
	if (orbiting)
	{
		orbit(dx, dy, app->getTriangleModule()->getQuadPosition());
		return;
	}

	float realDt = (float)app->getTimerModule()->getRealDt();
	float step = moveSpeed * realDt;
	if (keys.LeftShift || keys.RightShift)
		step *= 2.0f;
	float turn = rotateSpeed * realDt;

	Vector3 right = front.Cross(up);
	right.Normalize();

	if (keys.W) position += front * step;
	if (keys.S) position -= front * step;
	if (keys.D) position += right * step;
	if (keys.A) position -= right * step;
	if (keys.E) position += Vector3::Up * step;
	if (keys.Q) position -= Vector3::Up * step;

	rotate(Vector3::Up, -dx * mouseSensitivity);
	addPitch(-dy * mouseSensitivity);

	if (keys.Left)  rotate(Vector3::Up, turn);
	if (keys.Right) rotate(Vector3::Up, -turn);
	if (keys.Up)    addPitch(turn);
	if (keys.Down)  addPitch(-turn);
}

Matrix CameraModule::getViewMatrix() const
{
	Matrix world = Matrix::CreateWorld(position, front, up);
	return world.Invert();
}

Matrix CameraModule::getProjectionMatrix() const
{
	return Matrix::CreatePerspectiveFieldOfView(fov, aspect, nearPlane, farPlane);
}

void CameraModule::rotate(const Vector3& axis, float angle)
{
	Quaternion rotation = Quaternion::CreateFromAxisAngle(axis, angle);
	front = Vector3::Transform(front, rotation);
	up = Vector3::Transform(up, rotation);
	front.Normalize();
	up.Normalize();
}

float CameraModule::addPitch(float angle)
{
	const float limit = XMConvertToRadians(89.0f);

	float current = asinf(front.y);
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

	float yaw = -dx * mouseSensitivity;
	rotate(Vector3::Up, yaw);
	offset = Vector3::Transform(offset, Quaternion::CreateFromAxisAngle(Vector3::Up, yaw));

	Vector3 right = front.Cross(up);
	right.Normalize();
	float pitch = addPitch(-dy * mouseSensitivity);
	offset = Vector3::Transform(offset, Quaternion::CreateFromAxisAngle(right, pitch));

	position = pivot + offset;
	front = pivot - position;
	front.Normalize();
}

void CameraModule::focus(const Vector3& center, float radius)
{
	front = center - position;
	front.Normalize();

	Vector3 right = front.Cross(up);
	right.Normalize();
	up = right.Cross(front);
	up.Normalize();

	float distance = (radius / sinf(fov * 0.5f)) * 1.2f;

	position = center - front * distance;
}