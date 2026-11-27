/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : FullScreenQuad.cpp
 * Description : Source to create Quad mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "FullScreenQuad.h"

FullScreenQuad::FullScreenQuad(std::string _name):
	GameObject(_name)
{
	mMesh = new Mesh();
}

FullScreenQuad::~FullScreenQuad()
{
#ifdef _DEBUG
	std::cout << "Deleted Quad!" << std::endl;
#endif
}

void FullScreenQuad::Initialize(int _numInstances)
{
	// Vertices to create Quad
	std::vector<Vertex> vertices = {
		// Position               // Normal               // UV
		{{-1.0f, -1.0f, 0.0f},    {0.0f, 0.0f, 1.0f},     {0.0f, 0.0f}},
		{{-1.0f,  1.0f, 0.0f},    {0.0f, 0.0f, 1.0f},     {0.0f, 1.0f}},
		{{ 1.0f,  1.0f, 0.0f},    {0.0f, 0.0f, 1.0f},     {1.0f, 1.0f}},
		{{ 1.0f, -1.0f, 0.0f},    {0.0f, 0.0f, 1.0f},     {1.0f, 0.0f}},
	};

	// Indices to create Quad
	std::vector<GLuint> indices = {
		0, 2, 1,
		0, 3, 2
	};

	// Create mesh for Quad
	mMesh->Create(vertices, indices, _numInstances);
}

void FullScreenQuad::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	mMesh->Render(_shaderProgram);
}

void FullScreenQuad::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	mMesh->Render(_shaderProgram, _modelMatrices);
}