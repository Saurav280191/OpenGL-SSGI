/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PerspectiveCamera.cpp
 * Description : Perspective camera class source
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "PerspectiveCamera.h"
#include "Utility.h"
#include "Application.h"

PerspectiveCamera::PerspectiveCamera() : Camera(),
mCurrentMouseX(0.0),
mCurrentMouseY(0.0),
mLastMouseX(0.0),
mLastMouseY(0.0),
mMouseCanBeUsed(false),
mFov(60.0f)
{
	mCameraType = CameraType::PERSPECTIVE;

	mViewMatrix = mTransform.GetModelMatrix();
	mViewMatrix = glm::inverse(mViewMatrix);
	
	float aspectRatio = Application::GetInstance()->GetAspectRatio();
	mNear = 0.1f;
	mFar = 1000.0f;
	mProjectionMatrix = glm::perspective(glm::radians(mFov), aspectRatio, mNear, mFar);
}

PerspectiveCamera::~PerspectiveCamera()
{
#ifdef _DEBUG
	std::cout << "Deleted perspective camera!" << std::endl;
#endif
}

void PerspectiveCamera::Input(GLFWwindow* _window, float _deltaTime)
{
	if (mCameraMode == CameraMode::FREE)
	{
		// Move Forward
		if (glfwGetKey(_window, GLFW_KEY_W) == GLFW_PRESS)
		{
			mTransform.MoveForward(10.0f, _deltaTime);
		}
		// Move Back
		if (glfwGetKey(_window, GLFW_KEY_S) == GLFW_PRESS)
		{
			mTransform.MoveBack(10.0f, _deltaTime);
		}
		// Move Left
		if (glfwGetKey(_window, GLFW_KEY_A) == GLFW_PRESS)
		{
			mTransform.MoveLeft(10.0f, _deltaTime);
		}
		// Move Right
		if (glfwGetKey(_window, GLFW_KEY_D) == GLFW_PRESS)
		{
			mTransform.MoveRight(10.0f, _deltaTime);
		}
		// Move Up
		if (glfwGetKey(_window, GLFW_KEY_SPACE) == GLFW_PRESS)
		{
			mTransform.MoveUp(10.0f, _deltaTime);
		}
		// Move Down
		if (glfwGetKey(_window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
		{
			mTransform.MoveDown(10.0f, _deltaTime);
		}
		// Rotate while holding right mouse button
		if (glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
		{
			glfwGetCursorPos(_window, &mCurrentMouseX, &mCurrentMouseY);

			if (mMouseCanBeUsed)
			{
				mLastMouseX = mCurrentMouseX;
				mLastMouseY = mCurrentMouseY;
				mMouseCanBeUsed = false;
			}

			double deltaX = mCurrentMouseX - mLastMouseX;
			double deltaY = mCurrentMouseY - mLastMouseY;

			mTransform.RotateOnY((float)(-30.0 * deltaX), _deltaTime);
			mTransform.RotateOnX((float)(-30.0 * deltaY), _deltaTime);

			// CLamp Pitch
			glm::vec3 eulerAngles = mTransform.GetEulerAngles();
			eulerAngles.x = glm::clamp(eulerAngles.x, -89.0f, 89.0f);
			mTransform.SetEulerAngles(eulerAngles);

			mLastMouseX = mCurrentMouseX;
			mLastMouseY = mCurrentMouseY;
		}
		else
		{
			mMouseCanBeUsed = true;
		}
	}
	else if (mCameraMode == CameraMode::ORBIT)
	{
		// Increase Height
		if (glfwGetKey(_window, GLFW_KEY_PERIOD) == GLFW_PRESS)
		{
			if (mTransform.GetPosition().y < mObitModeMaxHeight)
				mTransform.MoveUp(25.0f, _deltaTime);
		}
		// Decrease Height
		if (glfwGetKey(_window, GLFW_KEY_COMMA) == GLFW_PRESS)
		{
			if (mTransform.GetPosition().y > mObitModeMinHeight)
				mTransform.MoveDown(25.0f, _deltaTime);
		}
	}

	// Zoom in
	if (glfwGetKey(_window, GLFW_KEY_EQUAL) == GLFW_PRESS)
		Zoom(25.0f);

	// Zoom out
	if (glfwGetKey(_window, GLFW_KEY_MINUS) == GLFW_PRESS)
		Zoom(-25.0f);
	
}

void PerspectiveCamera::Update(float _deltaTime)
{
	if (mCameraMode == CameraMode::ORBIT)
	{
		if (mOrbiting)
		{
			mOrbitAngle -= 0.5f * _deltaTime;
		}

		float distance = glm::distance(mLookAtPoint, mDefaultPositionForOrbitMode);
		
		// Update posX and posZ
		glm::vec3 targetPos = mLookAtPoint + glm::vec3(
			(distance + mOrbitModeZoomOffset) * glm::sin(mOrbitAngle), 
			0.0f, 
			(distance + mOrbitModeZoomOffset) * glm::cos(mOrbitAngle)
		);

		if (mTransform.GetPosition().y > mObitModeMaxHeight)
		{
			targetPos.y = mObitModeMaxHeight;
		}
		else if (mTransform.GetPosition().y < mObitModeMinHeight)
		{
			targetPos.y = mObitModeMinHeight;
		}
		else
		{
			// Don't change posY
			targetPos.y = mTransform.GetPosition().y;
		}

		glm::vec3 pos = Utility::Lerp(mTransform.GetPosition(), targetPos, 0.1f);

		mTransform.SetPosition(pos);

		mTransform.LookAt(mLookAtPoint);
	}

	// Update transform
	mTransform.Update(_deltaTime);
	// Update view matrix
	mViewMatrix = mTransform.GetModelMatrix();
	mViewMatrix = glm::inverse(mViewMatrix);
}

void PerspectiveCamera::UpdateProjectionMatrix()
{
	float aspectRatio = Application::GetInstance()->GetAspectRatio();
	mProjectionMatrix = glm::perspective(glm::radians(mFov), aspectRatio, mNear, mFar);
}

void PerspectiveCamera::Zoom(float _zoomValue)
{
	if (mCameraMode == CameraMode::FREE)
	{
		// Zoom
		mFov -= _zoomValue * Application::GetInstance()->GetDeltaTime();
		// Clamp Range
		mFov = glm::clamp(mFov, mFreeModeZoomMin, mFreeModeZoomMax);
		UpdateProjectionMatrix();
	}
	else if (mCameraMode == CameraMode::ORBIT)
	{
		// Zoom
		mOrbitModeZoomOffset -= _zoomValue * Application::GetInstance()->GetDeltaTime();
		// Clamp Range
		mOrbitModeZoomOffset = glm::clamp(mOrbitModeZoomOffset, mOrbitModeZoomMinOffset, mOrbitModeZoomMaxOffset);
	}
}

void PerspectiveCamera::SetFov(float _fov)
{
	mFov = _fov;
	UpdateProjectionMatrix();
}

float PerspectiveCamera::GetFov()
{
	return mFov;
}