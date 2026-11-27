/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Line.h
 * Description : Header to create Line mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Mesh.h"
#include "Texture.h"

class Line
{
public:
	Line();
	~Line();

	void Initialize(int _numInstances = 1);
	void Update(float _deltaTime);
	void Render(const Ref<ShaderProgram>& _shaderProgram);
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices);
	void Delete();

	Mesh* GetMesh();

	void SetStartPos(glm::vec2 _startPos);
	void SetEndPos(glm::vec2 _endPos);

	void SetLength(float _length);
	void SetHeading(glm::vec2 _heading);

	void SetColor(float _r, float _g, float _b);
	void SetColor32(float _r, float _g, float _b);
	
	const glm::vec2& GetStartPos();
	const glm::vec2& GetEndPos();
	const float& GetLength();
private:
	Mesh mMesh;

	glm::vec2 mStartPos;	// Start point of the line
	glm::vec2 mEndPos;		// End point of the line
	float mAngle;			// Angle(In Radians) to rotate on Z-Axis
	glm::vec2 mHeading;		// Direction of the line
	float mLength;			// Length of the line
	glm::mat4 mLocalMatrix; // Model matrix
	bool mActive;			// Update and Render only get called when mActive is true
};