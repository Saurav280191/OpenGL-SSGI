/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : OrthographicCamera.cpp
 * Description : OrthographicCamera class source
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "OrthographicCamera.h"
#include "Utility.h"
#include "Application.h"

OrthographicCamera::OrthographicCamera(): Camera(),
	mSize(1.0f),
	mLookAtPoint(0.0f)
{
	mCameraType = CameraType::ORTHOGRAPHIC;
	mNear = 10.0f;
	mFar = -10.0f;

	mTransform.SetPosition(0, 0, 5);
	mTransform.SetEulerAngles(glm::vec3(0));

	float aspectRatio = Application::GetInstance()->GetAspectRatio();
	float orthoHeight = mSize;
	float orthoWidth = orthoHeight * aspectRatio;

	mProjectionMatrix = glm::ortho(-orthoWidth, orthoWidth, -orthoHeight, orthoHeight, mNear, mFar);
	mViewMatrix = glm::lookAt(mTransform.GetPosition(), mLookAtPoint, glm::vec3(0, 1, 0));
}

OrthographicCamera::~OrthographicCamera()
{
#ifdef _DEBUG
	std::cout << "Deleted orthographic camera!" << std::endl;
#endif
}

void OrthographicCamera::SetSize(float _size)
{
	mSize = _size;

	float aspectRatio = Application::GetInstance()->GetAspectRatio();
	float orthoHeight = mSize;
	float orthoWidth = orthoHeight * aspectRatio;

	mProjectionMatrix = glm::ortho(-orthoWidth, orthoWidth, -orthoHeight, orthoHeight, mNear, mFar);
}

void OrthographicCamera::LookAt(glm::vec3 _lookAtPoint)
{
	mLookAtPoint = _lookAtPoint;
}

void OrthographicCamera::Input(GLFWwindow* _window, float _deltaTime)
{

}

void OrthographicCamera::Update(float _deltaTime)
{
	mViewMatrix = glm::lookAt(mTransform.GetPosition(), mLookAtPoint, glm::vec3(0, 1, 0));
	
	float aspectRatio = Application::GetInstance()->GetAspectRatio();
	float orthoHeight = mSize;
	float orthoWidth = orthoHeight * aspectRatio;
	mProjectionMatrix = glm::ortho(-orthoWidth, orthoWidth, -orthoHeight, orthoHeight, mNear, mFar);

	mTransform.Update(_deltaTime);
}

const float OrthographicCamera::GetSize() const
{
	return mSize;
}

const glm::vec3 OrthographicCamera::GetLookAtPoint() const
{
	return mLookAtPoint;
}

void OrthographicCamera::Zoom(float _zoomValue)
{
	mSize += _zoomValue * Application::GetInstance()->GetDeltaTime();
}
