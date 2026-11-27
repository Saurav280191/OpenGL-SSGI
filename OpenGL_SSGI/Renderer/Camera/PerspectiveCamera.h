/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PerspectiveCamera.h
 * Description : Perspective camera class header
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "Camera.h"

class PerspectiveCamera : public Camera
{
public:
	PerspectiveCamera();
	~PerspectiveCamera();

	void Input(GLFWwindow* _window, float _deltaTime) override;
	void Update(float _deltaTime) override;
	
	// Call it if apect ratio changes
	void UpdateProjectionMatrix();
	void Zoom(float _zoomValue) override;

	void SetFov(float _fov);
	float GetFov();
private:
	double mCurrentMouseX;
	double mCurrentMouseY;
	double mLastMouseX;
	double mLastMouseY;

	// Prevents re-initializing on every frame
	bool mMouseCanBeUsed;

	float mFov;
};