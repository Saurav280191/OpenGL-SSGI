/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Camera.h
 * Description : Parent class header for Orthographic and Perspective camera
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Base.h"
#include "Transform.h"
#include "ShaderProgram.h"

enum CameraType
{
	ORTHOGRAPHIC,
	PERSPECTIVE
};

enum CameraMode
{
	ORBIT,
	FREE
};

class Camera
{
public:
	Camera();
	virtual ~Camera();

	virtual void Input(GLFWwindow* _window, float _deltaTime) = 0;

	virtual void Update(float _deltaTime) = 0;

	void Render(const Ref<ShaderProgram>& _shaderProgram);

	// Added transform functions specifically for camera to keep mTransform protected
	// The direction for camera will not be retrived from transform's model matrix but using viewMatrix(Since it's inverted)
#pragma region Transform function
	void SetPosition(glm::vec3 _position);
	void SetPosition(float _x, float _y, float _z);
	void SetEulerAngles(float _x, float _y, float _z);

	void SetYaw(float _yaw);
	void SetPitch(float _pitch);
	void SetRoll(float _roll);

	void RotateOnX(float _speed, float _deltaTime);
	void RotateOnY(float _speed, float _deltaTime);
	void RotateOnZ(float _speed, float _deltaTime);

	glm::vec3 GetRight() const;
	glm::vec3 GetUp() const;
	glm::vec3 GetForward() const;
#pragma endregion

#pragma region Orbit functions	
	void SetDefaultPositionForOrbitMode(float _x, float _y, float _z);
	// Use this function to update mLookAtPoint for ORBIT mode. Default is (0, 0, 0)
	void SetLookAtTarget(float _x, float _y, float _z);
	void ToggleOrbiting();
	virtual void Zoom(float _zoomValue) = 0;
#pragma endregion 

	// Use this function to switch between FREE and ORBIT modes
	void ChangeMode(CameraMode _cameraMode);

	const CameraType GetType() const;
	const CameraMode GetMode() const;

	const glm::vec3& GetPosition() const;
	const glm::vec3& GetEulerAngles() const;
	const glm::mat4& GetViewMatrix() const;
	const glm::mat4& GetProjectionMatrix() const;

	void MoveTo(glm::vec3 _position);
	void RotateTo(glm::vec3 _eulerAngles);

	float GetNearClip();
	float GetFarClip();

	bool mOrbiting;
	float mOrbitModeZoomOffset;
	float mOrbitModeZoomMinOffset;
	float mOrbitModeZoomMaxOffset;
	float mObitModeMaxHeight;
	float mObitModeMinHeight;

	float mFreeModeZoomMin;
	float mFreeModeZoomMax;
protected:
	CameraType mCameraType;			// (Orthographic, Perspective)
	CameraMode mCameraMode;			// (FREE, ORBIT)

	Transform mTransform;			// Transform for camera
	glm::mat4 mProjectionMatrix;	// Projection Matrix
	glm::mat4 mViewMatrix;			// View Matrix
	
	// Variables for ORBIT mode
	glm::vec3 mDefaultPositionForOrbitMode;
	glm::vec3 mLookAtPoint; 
	float mOrbitAngle;

	float mNear;
	float mFar;
};