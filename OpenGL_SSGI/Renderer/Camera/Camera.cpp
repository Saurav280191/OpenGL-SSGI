/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Camera.cpp
 * Description : Parent class for Orthographic and Perspective camera
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Camera.h"
#include "Application.h"

Camera::Camera() :
	mCameraType(CameraType::ORTHOGRAPHIC),// Default type is ORTHOGRAPHIC
	mCameraMode(CameraMode::FREE),		  // Default is FREE mode
	mTransform(),
	mViewMatrix(glm::mat4(1)),
	mProjectionMatrix(glm::mat4(1)),
	mLookAtPoint(0.0f),
	mDefaultPositionForOrbitMode(25.0f, 15.0f, 25.0f),
	mOrbitAngle(31.7927742f),
	mOrbitModeZoomOffset(10.0f),
	mOrbitModeZoomMinOffset(-10.0f),
	mOrbitModeZoomMaxOffset(15.0f),
	mObitModeMaxHeight(25.0f),
	mObitModeMinHeight(10.0f),
	mOrbiting(false),
	mFreeModeZoomMin(30.0f),
	mFreeModeZoomMax(90.0f)
{
	mTransform.SetPosition(0.0f, 1.0f, 2.74f);
	mTransform.SetEulerAngles(0.0f, 0.0f, 0.0f);
}

Camera::~Camera()
{
	std::cout << "Deleting Camera" << std::endl;
}

void Camera::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	_shaderProgram->SetMat4("u_ViewMatrix", mViewMatrix);
	_shaderProgram->SetMat4("u_ProjectionMatrix", mProjectionMatrix);
}

#pragma region Transform functions 

void Camera::SetPosition(glm::vec3 _position)
{
	mTransform.SetPosition(_position);
}

void Camera::SetPosition(float _x, float _y, float _z)
{
	mTransform.SetPosition(_x, _y, _z);
}

void Camera::SetEulerAngles(float _x, float _y, float _z)
{
	mTransform.SetEulerAngles(_x, _y, _z);
}

void Camera::SetYaw(float _yaw)
{
	mTransform.SetYaw(_yaw);
}

void Camera::SetPitch(float _pitch)
{
	mTransform.SetPitch(_pitch);
}

void Camera::SetRoll(float _roll)
{
	mTransform.SetRoll(_roll);
}

void Camera::RotateOnX(float _speed, float _deltaTime)
{
	mTransform.RotateOnX(_speed, _deltaTime);
}

void Camera::RotateOnY(float _speed, float _deltaTime)
{
	mTransform.RotateOnY(_speed, _deltaTime);
}

void Camera::RotateOnZ(float _speed, float _deltaTime)
{
	mTransform.RotateOnZ(_speed, _deltaTime);
}

glm::vec3 Camera::GetRight() const
{
	return -glm::vec3(mViewMatrix[0][0], mViewMatrix[1][0], mViewMatrix[2][0]);
}

glm::vec3 Camera::GetUp() const
{
	return glm::vec3(mViewMatrix[0][1], mViewMatrix[1][1], mViewMatrix[2][1]);
}

glm::vec3 Camera::GetForward() const
{
	return glm::vec3(mViewMatrix[0][2], mViewMatrix[1][2], mViewMatrix[2][2]);
}

#pragma endregion

#pragma region Orbit functions

void Camera::SetDefaultPositionForOrbitMode(float _x, float _y, float _z)
{
	mDefaultPositionForOrbitMode = glm::vec3(_x, _y, _z);
}

void Camera::SetLookAtTarget(float _x, float _y, float _z)
{
	mLookAtPoint = glm::vec3(_x, _y, _z);
}

void Camera::ToggleOrbiting()
{
	mOrbiting = !mOrbiting;
}
#pragma endregion

void Camera::ChangeMode(CameraMode _cameraMode)
{
	mCameraMode = _cameraMode;

	// Turn off orbiting when not in ORBIT mode
	if (mCameraMode != CameraMode::ORBIT)
	{
		mOrbiting = false;
	}
}

const CameraType Camera::GetType() const
{
	return mCameraType;
}

const CameraMode Camera::GetMode() const
{
	return mCameraMode;
}

const glm::vec3& Camera::GetPosition() const
{
	return mTransform.GetPosition();
}

const glm::vec3& Camera::GetEulerAngles() const
{
	return mTransform.GetEulerAngles();
}

const glm::mat4& Camera::GetViewMatrix() const
{
	return mViewMatrix;
}

const glm::mat4& Camera::GetProjectionMatrix() const
{
	return mProjectionMatrix;
}

void Camera::MoveTo(glm::vec3 _position)
{
	mTransform.MoveTo(_position);
}

void Camera::RotateTo(glm::vec3 _eulerAngles)
{
	mTransform.RotateTo(_eulerAngles);
}

float Camera::GetNearClip()
{
	return mNear;
}

float Camera::GetFarClip()
{
	return mFar;
}
