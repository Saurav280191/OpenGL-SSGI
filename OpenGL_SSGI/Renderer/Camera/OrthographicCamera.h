/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : OrthographicCamera.h
 * Description : OrthographicCamera class header
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "Camera.h"

class OrthographicCamera : public Camera
{
public:
	OrthographicCamera();
	~OrthographicCamera();

	void SetSize(float _size);
	void LookAt(glm::vec3 _lookAtPoint);
	
	void Input(GLFWwindow* _window, float _deltaTime) override;
	void Update(float _deltaTime) override;

	const float GetSize() const;
	const glm::vec3 GetLookAtPoint() const;
private:
	float mSize;
	glm::vec3 mLookAtPoint;	
	void Zoom(float _zoomValue) override;
};