/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Transform.h
 * Description : Class to store Transform params and update model matrix
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

class Transform
{
public :
	Transform();
	~Transform();

	// Sets Position
	void SetPosition(const glm::vec3& _position);
	void SetPosition(float _posX, float _posY, float _posZ);

	// Sets EulerAngles 
	void SetEulerAngles(const glm::vec3& _eulerAngles);
	void SetEulerAngles(float _eulerAnglesX, float _eulerAnglesY, float _eulerAnglesZ);

	// Set Scale
	void SetScale(const glm::vec3& _scale);
	void SetScale(float _scaleX, float _scaleY, float _scaleZ);
	void SetScale(float _scale);
	
	void SetYaw(float _yaw);
	void SetPitch(float _pitch);
	void SetRoll(float _roll);

	void RotateOnX(float _speed, float _deltaTime);
	void RotateOnY(float _speed, float _deltaTime);
	void RotateOnZ(float _speed, float _deltaTime);

	void MoveRight(float _speed, float _deltaTime);
	void MoveLeft(float _speed, float _deltaTime);
	void MoveUp(float _speed, float _deltaTime);
	void MoveDown(float _speed, float _deltaTime);
	void MoveForward(float _speed, float _deltaTime);
	void MoveBack(float _speed, float _deltaTime);

	// Use to move in assigned direction
	void Move(glm::vec3 _direction, float _speed, float _deltaTime);

	const glm::vec3& GetPosition() const;
	const glm::vec3& GetEulerAngles() const;
	const glm::vec3& GetScale() const;

	glm::vec3 GetRight() const;
	glm::vec3 GetUp() const;
	glm::vec3 GetForward() const;

	const glm::mat4& GetModelMatrix() const;

	void LookAt(const glm::vec3& _lookAtPoint);

	void MoveTo(glm::vec3 _targetPos);

	void RotateTo(glm::vec3 _targetEulerAngles);

	// Updated model matrix
	void Update(float _deltaTime);

	// Makes the Quad position to lerp from _initPos to _targetPos in a circular path
	void MoveTo(glm::vec3 _initPos, glm::vec3 _targetPos, float _moveProgress);

	glm::mat4 mLocalMatrix;
	glm::mat4 mWorldMatrix;
private:
	glm::vec3 mPosition;
	glm::vec3 mEulerAngles;
	glm::vec3 mScale;

	bool mIsMoving;
	glm::vec3 mTargetPosition;
	float mMoveSpeed;

	bool mIsRotating;
	glm::vec3 mTargetEulerAngles;
	float mRotateSpeed;
};

