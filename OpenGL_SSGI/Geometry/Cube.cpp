/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Cube.cpp
 * Description : Source to create Quad mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Cube.h"

Cube::Cube(std::string _name) :
	GameObject(_name)
{
	mMesh = new Mesh();
}

Cube::~Cube()
{
#ifdef _DEBUG
	std::cout << "Deleted Cube!" << std::endl;
#endif
}

void Cube::Initialize(int _numInstances)
{
	// Vertices to create Quad
	std::vector<Vertex> vertices = {
		// Position				 // Normal				// UV
		// Front
		{{-0.5f, -0.5f,  0.5f },  { 0.0f, 0.0f, -1.0f },  { 0.0f, 0.0f }, { 1, 0, 0, -1 }},
		{{ 0.5f, -0.5f,  0.5f },  { 0.0f, 0.0f, -1.0f },  { 1.0f, 0.0f }, { 1, 0, 0, -1 }},
		{{ 0.5f,  0.5f,  0.5f },  { 0.0f, 0.0f, -1.0f },  { 1.0f, 1.0f }, { 1, 0, 0, -1 }},
		{{-0.5f,  0.5f,  0.5f },  { 0.0f, 0.0f, -1.0f },  { 0.0f, 1.0f }, { 1, 0, 0, -1 }},

		// Back					   
		{{ 0.5f, -0.5f, -0.5f },  { 0.0f, 0.0f, 1.0f },  { 0.0f, 0.0f }, { -1, 0, 0, 1 }},
		{{-0.5f, -0.5f, -0.5f },  { 0.0f, 0.0f, 1.0f },  { 1.0f, 0.0f }, { -1, 0, 0, 1 }},
		{{-0.5f,  0.5f, -0.5f },  { 0.0f, 0.0f, 1.0f },  { 1.0f, 1.0f }, { -1, 0, 0, 1 }},
		{{ 0.5f,  0.5f, -0.5f },  { 0.0f, 0.0f, 1.0f },  { 0.0f, 1.0f }, { -1, 0, 0, 1 }},

		// Right					   
		{{ 0.5f, -0.5f,  0.5f },  { -1.0f, 0.0f, 0.0f },  { 0.0f, 0.0f }, { 0, 0, -1, 1 }},
		{{ 0.5f, -0.5f, -0.5f },  { -1.0f, 0.0f, 0.0f },  { 1.0f, 0.0f }, { 0, 0, -1, 1 }},
		{{ 0.5f,  0.5f, -0.5f },  { -1.0f, 0.0f, 0.0f },  { 1.0f, 1.0f }, { 0, 0, -1, 1 }},
		{{ 0.5f,  0.5f,  0.5f },  { -1.0f, 0.0f, 0.0f },  { 0.0f, 1.0f }, { 0, 0, -1, 1 }},

		// Left				  	   
		{{-0.5f, -0.5f, -0.5f },  { 1.0f, 0.0f, 0.0f },  { 0.0f, 0.0f }, { 0, 0, 1, 1 }},
		{{-0.5f, -0.5f,  0.5f },  { 1.0f, 0.0f, 0.0f },  { 1.0f, 0.0f }, { 0, 0, 1, 1 }},
		{{-0.5f,  0.5f,  0.5f },  { 1.0f, 0.0f, 0.0f },  { 1.0f, 1.0f }, { 0, 0, 1, 1 }},
		{{-0.5f,  0.5f, -0.5f },  { 1.0f, 0.0f, 0.0f },  { 0.0f, 1.0f }, { 0, 0, 1, 1 }},

		// Top						   
		{{-0.5f,  0.5f,  0.5f },  { 0.0f, -1.0f, 0.0f },  { 0.0f, 0.0f }, { 1, 0, 0, 1 }},
		{{ 0.5f,  0.5f,  0.5f },  { 0.0f, -1.0f, 0.0f },  { 1.0f, 0.0f }, { 1, 0, 0, 1 }},
		{{ 0.5f,  0.5f, -0.5f },  { 0.0f, -1.0f, 0.0f },  { 1.0f, 1.0f }, { 1, 0, 0, 1 }},
		{{-0.5f,  0.5f, -0.5f },  { 0.0f, -1.0f, 0.0f },  { 0.0f, 1.0f }, { 1, 0, 0, 1 }},

		// Bottom
		{{-0.5f, -0.5f, -0.5f },  { 0.0f, 1.0f, 0.0f },  { 0.0f, 0.0f }, { 1, 0, 0, 1 }},
		{{ 0.5f, -0.5f, -0.5f },  { 0.0f, 1.0f, 0.0f },  { 1.0f, 0.0f }, { 1, 0, 0, 1 }},
		{{ 0.5f, -0.5f,  0.5f },  { 0.0f, 1.0f, 0.0f },  { 1.0f, 1.0f }, { 1, 0, 0, 1 }},
		{{-0.5f, -0.5f,  0.5f },  { 0.0f, 1.0f, 0.0f },  { 0.0f, 1.0f }, { 1, 0, 0, 1 }},
	};

	// Indices to create Quad
	std::vector<GLuint> indices = {
		0, 1, 2, 2, 3, 0,       // Front
		4, 5, 6, 6, 7, 4,       // Back
		8, 9,10,10,11, 8,       // Right
		12,13,14,14,15,12,      // Left
		16,17,18,18,19,16,      // Top
		20,21,22,22,23,20       // Bottom
	};

	//mMesh->ComputeTangents(vertices, indices);

	// Create mesh for Quad
	mMesh->Create(vertices, indices, _numInstances);
}

void Cube::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	mMesh->Render(_shaderProgram);
}

void Cube::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	mMesh->Render(_shaderProgram, _modelMatrices);
}