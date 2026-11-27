/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Cylinder.cpp
 * Description : Source to create Cylindrical mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Cylinder.h"

Cylinder::Cylinder(std::string _name) : GameObject(_name),
mSegments(32),
mRadius(0.5f),
mHeight(1.0f)
{

}

Cylinder::~Cylinder()
{
#ifdef _DEBUG
	std::cout << "Destoying Cylinder!\n";
#endif
}

void Cylinder::Set(int _segments, float _radius, float _height)
{
	mSegments = _segments;
	mRadius = _radius;
	mHeight = _height;
}

void Cylinder::Initialize(int _numInstances)
{
	std::vector<Vertex> vertices;
	std::vector<GLuint> indices;

	float halfHeight = mHeight * 0.5f;

	glm::vec3 topNormal{ 0.0f, 0.0f, 1.0f };
	glm::vec3 bottomNormal{ 0.0f, 0.0f, -1.0f };

	// Top and bottom center vertices
	vertices.push_back({ glm::vec3(0.0f, halfHeight, 0.0f), topNormal, glm::vec2(0.5f, 0.5f) });     // index 0
	vertices.push_back({ glm::vec3(0.0f, -halfHeight, 0.0f), bottomNormal, glm::vec2(0.5f, 0.5f) });    // index 1

	// Side ring vertices
	for (int i = 0; i <= mSegments; ++i)
	{
		float theta = 2.0f * glm::pi<float>() * i / mSegments;
		float x = mRadius * glm::cos(theta);
		float z = mRadius * glm::sin(theta);
		float u = static_cast<float>(i) / mSegments;

		glm::vec3 sideNormal = glm::normalize(glm::vec3(x, 0.0f, z));

		// Top cap ring vertex (for top face)
		vertices.push_back({
			{ x, halfHeight, z },
			sideNormal,
			{ x / (mRadius * 2.0f) + 0.5f, z / (mRadius * 2.0f) + 0.5f }
			});

		// Bottom cap ring vertex (for bottom face)
		vertices.push_back({
			{ x, -halfHeight, z},
			sideNormal,
			{ x / (mRadius * 2.0f) + 0.5f, z / (mRadius * 2.0f) + 0.5f}
			});
	}

	// Top face indices
	for (int i = 0; i < mSegments; ++i)
	{
		indices.push_back(0);
		indices.push_back(2 + ((i + 1) % mSegments) * 2);
		indices.push_back(2 + i * 2);
	}

	// Bottom face indices
	for (int i = 0; i < mSegments; ++i)
	{
		indices.push_back(1);
		indices.push_back(3 + i * 2);
		indices.push_back(3 + ((i + 1) % mSegments) * 2);
	}

	// Side faces
	for (int i = 0; i < mSegments; ++i)
	{
		int top1 = 2 + i * 2;
		int bottom1 = top1 + 1;
		int top2 = 2 + ((i + 1) % mSegments) * 2;
		int bottom2 = top2 + 1;

		// Triangle 1
		indices.push_back(top1);
		indices.push_back(top2);
		indices.push_back(bottom1);

		// Triangle 2
		indices.push_back(top2);
		indices.push_back(bottom2);
		indices.push_back(bottom1);
	}

	mMesh->Create(vertices, indices, _numInstances);
}

void Cylinder::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	mMesh->Render(_shaderProgram);
}

void Cylinder::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	mMesh->Render(_shaderProgram, _modelMatrices);
}