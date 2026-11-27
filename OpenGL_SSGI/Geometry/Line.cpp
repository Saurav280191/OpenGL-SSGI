/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Line.cpp
 * Description : Source to create Line mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Line.h"

Line::Line():
	mStartPos(0.0f, 0.0f),
	mEndPos (0.0f, 1.0f),
	mAngle(0.0f),
	mHeading(0.0, 1.0f),
	mLength(1.0f),
	mLocalMatrix(1.0f),
	mActive(true)
{

}

Line::~Line()
{
#ifdef _DEBUG
	std::cout << "Destoying Quad!\n";
#endif
}

void Line::Initialize(int _numInstances)
{
	// Vertices to create a Line
	std::vector<Vertex> vertices = {
		// Position				// Normal			// UV
		{{ 0.0f, 0.0f, 0.0f},	{0.0f, 0.0f, 1.0f},	{0.0f, 0.0f}},
		{{ 0.0f, 1.0f, 0.0f},	{0.0f, 0.0f, 1.0f},	{0.0f, 1.0f}},
	};

	// Indices to create a Line
	std::vector<GLuint> indices = {
		0, 1
	};

	// Create mesh for a Line
	mMesh.Create(vertices, indices, _numInstances);

	// Change drawing mode to Line
	mMesh.ChangeDrawMode(DrawMode::LINES);
}

void Line::Update(float _deltaTime)
{
	mEndPos = mStartPos + (mHeading * mLength);

	glm::vec2 direction = glm::normalize(mHeading);
	mAngle = std::atan2(-direction.x, direction.y);

	// Calculate translation, rotation and scale matrix
	glm::mat4 translationMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(mStartPos, 0.0f));
	glm::mat4 rotationMatrix = glm::rotate(glm::mat4(1.0f), mAngle, glm::vec3(0.0f, 0.0f, 1.0f));
	glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, mLength, 1.0f));

	// Calculate model matrix
	mLocalMatrix = translationMatrix * rotationMatrix * scaleMatrix;
}

void Line::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mActive)
	{
		// Pass model matrix to shader		
		_shaderProgram->SetMat4("u_ModelMatrix", mLocalMatrix);
		mMesh.Render(_shaderProgram);
	}
}

void Line::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	if (mActive)
	{
		mMesh.Render(_shaderProgram, _modelMatrices);
	}
}

void Line::Delete()
{
	mMesh.Delete();
}

Mesh* Line::GetMesh()
{
	return &mMesh;
}

void Line::SetStartPos(glm::vec2 _startPos)
{
	mStartPos = _startPos;
}

void Line::SetEndPos(glm::vec2 _endPos)
{
	mEndPos = _endPos;
	glm::vec2 offset = mEndPos - mStartPos;
	mLength = glm::length(offset);
	mHeading = glm::normalize(offset);
}

void Line::SetLength(float _length)
{
	mLength = _length;
}

void Line::SetHeading(glm::vec2 _heading)
{
	mHeading = _heading;
}

void Line::SetColor(float _r, float _g, float _b)
{
	mMesh.GetMaterial()->SetAlbedoColor(_r, _g, _b);
}

void Line::SetColor32(float _r, float _g, float _b)
{
	mMesh.GetMaterial()->SetAlbedoColor32(_r, _g, _b);
}

const glm::vec2& Line::GetStartPos()
{
	return mStartPos;
}

const glm::vec2& Line::GetEndPos()
{
	return mEndPos;
}

const float& Line::GetLength()
{
	return mLength;
}