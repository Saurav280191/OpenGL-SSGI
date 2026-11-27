/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Transform.cpp
 * Description : Class to store Transform params and update model matrix
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Transform.h"

Transform::Transform() :
	mPosition(0.0f),
	mEulerAngles(0.0f),
	mScale(1.0f),
	mLocalMatrix(1.0f),
	mWorldMatrix(1.0f),
	mIsMoving(false),
	mTargetPosition(0.0f),
	mMoveSpeed(20.0f),
	mIsRotating(false),
	mTargetEulerAngles(0.0f),
	mRotateSpeed(20.0f)
{

}

Transform::~Transform()
{
#ifdef _DEBUG
	std::cout << "Deleted transform!" << std::endl;
#endif
}


#pragma region Transform Setters 

void Transform::SetPosition(const glm::vec3& _position)
{
	mPosition = _position;
}

void Transform::SetPosition(float _posX, float _posY, float _posZ)
{
	mPosition = glm::vec3(_posX, _posY, _posZ);
}

void Transform::SetEulerAngles(const glm::vec3& _eulerAngles)
{
	mEulerAngles = _eulerAngles;
}

void Transform::SetEulerAngles(float _eulerAnglesX, float _eulerAnglesY, float _eulerAnglesZ)
{
	mEulerAngles = glm::vec3(_eulerAnglesX, _eulerAnglesY, _eulerAnglesZ);
}

void Transform::SetScale(const glm::vec3& _scale)
{
	mScale = _scale;
}

void Transform::SetScale(float _scaleX, float _scaleY, float _scaleZ)
{
	mScale = glm::vec3(_scaleX, _scaleY, _scaleZ);
}

void Transform::SetScale(float _scale)
{
	mScale = glm::vec3(_scale);
}

void Transform::SetYaw(float _yaw)
{
	mEulerAngles.y = _yaw;
}

void Transform::SetPitch(float _pitch)
{
	mEulerAngles.x = _pitch;
}

void Transform::SetRoll(float _roll)
{
	mEulerAngles.z = _roll;
}

void Transform::RotateOnX(float _speed, float _deltaTime)
{
	mEulerAngles.x += _speed * _deltaTime;
}

void Transform::RotateOnY(float _speed, float _deltaTime)
{
	mEulerAngles.y += _speed * _deltaTime;
}

void Transform::RotateOnZ(float _speed, float _deltaTime)
{
	mEulerAngles.z += _speed * _deltaTime;
}

void Transform::MoveRight(float _speed, float _deltaTime)
{
	mPosition += GetRight() * _speed * _deltaTime;
}

void Transform::MoveLeft(float _speed, float _deltaTime)
{
	mPosition -= GetRight() * _speed * _deltaTime;
}

void Transform::MoveUp(float _speed, float _deltaTime)
{
	mPosition += GetUp() * _speed * _deltaTime;
}

void Transform::MoveDown(float _speed, float _deltaTime)
{
	mPosition -= GetUp() * _speed * _deltaTime;
}

void Transform::MoveForward(float _speed, float _deltaTime)
{
	mPosition += GetForward() * _speed * _deltaTime;
}

void Transform::MoveBack(float _speed, float _deltaTime)
{
	mPosition -= GetForward() * _speed * _deltaTime;
}

void Transform::Move(glm::vec3 _direction, float _speed, float _deltaTime)
{
	mPosition -= _direction * _speed * _deltaTime;
}

#pragma endregion

#pragma region Transform Getters

const glm::vec3& Transform::GetPosition() const
{
	return mPosition;
}

const glm::vec3& Transform::GetEulerAngles() const
{
	return mEulerAngles;
}

const glm::vec3& Transform::GetScale() const
{
	return mScale;
}

glm::vec3 Transform::GetRight() const
{
	return glm::normalize(glm::vec3(mLocalMatrix[0]));
}

glm::vec3 Transform::GetUp() const
{
	return glm::normalize(glm::vec3(mLocalMatrix[1]));
}

glm::vec3 Transform::GetForward() const
{
	return -glm::normalize(glm::vec3(mLocalMatrix[2]));
}

const glm::mat4& Transform::GetModelMatrix() const
{
	return mLocalMatrix;
}

#pragma endregion

void Transform::LookAt(const glm::vec3& _lookAtPoint)
{
	// Update eulerAngles according to the lookAtDirection
	glm::vec3 lookAtDir = glm::normalize(_lookAtPoint - mPosition);

	float yaw = glm::degrees(atan2(-lookAtDir.x, -lookAtDir.z));
	float pitch = glm::degrees(asin(lookAtDir.y));
	float roll = 0.0f;

	mEulerAngles = glm::vec3(pitch, yaw, roll);
}

void Transform::Update(float _deltaTime)
{
	if (mIsMoving)
	{
		glm::vec3 currentPos = mPosition;
		glm::vec3 direction = mTargetPosition - currentPos;
		float distance = glm::length(direction);

		if (distance < 0.1f)
		{
			mPosition = mTargetPosition;
			mIsMoving = false;
			return;
		}

		glm::vec3 moveStep = glm::normalize(direction) * mMoveSpeed * _deltaTime;

		// Clamp if we're going to overshoot
		if (glm::length(moveStep) > distance)
			moveStep = direction;

		mPosition = currentPos + moveStep;
	}

	if (mIsRotating)
	{
		glm::vec3 currentEulerAngles = mEulerAngles;
		glm::vec3 diff = mTargetEulerAngles - currentEulerAngles;
		float diffMag = glm::length(diff);

		if (diffMag < 0.1f)
		{
			mEulerAngles = mTargetEulerAngles;
			mIsRotating = false;
			return;
		}

		glm::vec3 rotateStep = glm::normalize(diff) * mRotateSpeed * _deltaTime;

		// Clamp if we're going to overshoot
		if (glm::length(rotateStep) > diffMag)
			rotateStep = diff;

		mEulerAngles = currentEulerAngles + rotateStep;
	}

	// Translation Matrix
	glm::mat4 translationMatrix = glm::translate(glm::mat4(1.0f), mPosition);

	// Rotation Matrix
	glm::mat4 rotX = glm::rotate(glm::mat4(1.0f), glm::radians(mEulerAngles.x), glm::vec3(1.0f, 0.0f, 0.0f));
	glm::mat4 rotY = glm::rotate(glm::mat4(1.0f), glm::radians(mEulerAngles.y), glm::vec3(0.0f, 1.0f, 0.0f));
	glm::mat4 rotZ = glm::rotate(glm::mat4(1.0f), glm::radians(mEulerAngles.z), glm::vec3(0.0f, 0.0f, 1.0f));
	glm::mat4 rotationMatrix =  rotZ * rotY * rotX;

	// Scale Matrix
	glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), mScale);

	// Update Model Matrix
	mLocalMatrix = translationMatrix * rotationMatrix * scaleMatrix;
}

void Transform::MoveTo(glm::vec3 _targetPos)
{
	mTargetPosition = _targetPos;
	mIsMoving = true;
}

void Transform::RotateTo(glm::vec3 _targetEulerAngles)
{
	mTargetEulerAngles = _targetEulerAngles;
	mIsRotating = true;
}

void Transform::MoveTo(glm::vec3 _initPos, glm::vec3 _targetPos, float _moveProgress)
{
	glm::vec3 midPoint = (_targetPos + _initPos) * 0.5f;
	float radius = glm::distance(_targetPos, _initPos) * 0.5f;

	// Calculate start angle from midPoint
	float startAngle = atan2(_initPos.y - midPoint.y, _initPos.x - midPoint.x);
	// From startAngle to startAngle + PI ~ 180 degree
	float angle = startAngle + _moveProgress * glm::pi<float>();

	// Apply position for moving on circular path
	mPosition = midPoint + glm::vec3(radius * glm::cos(angle),
		radius * glm::sin(angle),
		0.0f);
}