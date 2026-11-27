/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Lines.cpp
 * Description : Source to create Lines mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Lines.h"

Lines::Lines(std::string _name) : GameObject(_name)
{

}

Lines::~Lines()
{
#ifdef _DEBUG
	std::cout << "Destoying Lines!\n";
#endif
}

void Lines::Initialize(int _numInstances)
{
	// Vertices to create Lines
	std::vector<Vertex> vertices = {
		// Position				// Normal				// UV
		{{-0.5f,-0.5f, 0.0f},	{0.0f, 0.0f, 1.0f},		{0.0f, 0.0f}},
		{{-0.5f, 0.5f, 0.0f},	{0.0f, 0.0f, 1.0f},		{0.0f, 0.0f}},
		{{ 0.5f, 0.5f, 0.0f},	{0.0f, 0.0f, 1.0f},		{0.0f, 0.0f}},
		{{ 0.5f,-0.5f, 0.0f},	{0.0f, 0.0f, 1.0f},		{0.0f, 0.0f}},
	};

	// Indices to create Lines
	std::vector<GLuint> indices = {
		0, 1, 2, 3
	};

	// Create mesh for Lines
	mMesh = new Mesh();	
	mMesh->Create(vertices, indices, _numInstances);

	// Change drawing mode to Lines
	mMesh->ChangeDrawMode(DrawMode::LINE_STRIP);
}

void Lines::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mMesh)
		mMesh->Render(_shaderProgram);
	
}

void Lines::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	if (mMesh)
		mMesh->Render(_shaderProgram, _modelMatrices);
}

void Lines::AddPoint(glm::vec3 _point)
{
	mPoints.push_back(_point);
}

void Lines::SetPoints(std::vector<glm::vec3>& _points)
{
	mPoints = _points;
}

void Lines::SetLinePoint(int _i, glm::vec3 _position)
{
	mPoints[_i] = _position;
}

void Lines::UpdateMesh(int _numInstances)
{
	std::vector<Vertex> vertices;
	std::vector<GLuint> indices;

	for (GLint i = 0; i < mPoints.size(); ++i)
	{
		vertices.push_back({ mPoints[i], {0.0f, 0.0f, 1.0f}, glm::vec2(0.0f) });
		indices.push_back(i);
	}

	// Updates mesh
	if (mMesh)
	{
		mMesh->Create(vertices, indices, _numInstances);
	}
}

void Lines::ClearPoints()
{
	mPoints.clear();
}