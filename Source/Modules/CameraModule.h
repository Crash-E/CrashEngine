#pragma once

#include "Module.h"

struct CameraSettings
{
	float fov = XM_PIDIV4;
	float nearPlane = 0.1f;
	float farPlane = 1000.0f;
	float moveSpeed = 5.0f;
	float shiftMultiplier = 2.0f;
	float rotateSpeed = 1.5f;
	float mouseSensitivity = 3.0f;
	float zoomSpeed = 1.0f;
	bool invertY = false;
};



class CameraModule : public Module
{
public:
	CameraModule();
	~CameraModule();

	void update(double dt) override;

	Matrix getViewMatrix() const;
	Matrix getProjectionMatrix() const;

	const char* getName() const override { return "Camera"; }
	void drawEditor() override;

private:
	float addPitch(float angle);
	void rotate(const Vector3& axis, float angle);
	void orbit(int dx, int dy, const Vector3& pivot);
	void focus(const Vector3& center, float radius);

	bool wasFDown = false;
	bool wasDragging = false;

	Vector3 position = Vector3(0.0f, 10.0f, 10.0f);
	Vector3 front = Vector3(0.0f, -1.0f, -1.0f);
	Vector3 up = Vector3::Up;
	float aspect = 16.0f / 9.0f;
	int lastMouseX = 0;
	int lastMouseY = 0;
	int lastWheel = 0;

	CameraSettings settings;

	void resetView();
	void rebuildUp();
};