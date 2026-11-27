/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Circle.cpp
 * Description : Source to create Circle mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Circle.h"

Circle::Circle(std::string _name): GameObject(_name),
mFilled(true)
{

}

Circle::~Circle()
{
#ifdef _DEBUG
	std::cout << "Destoying Circle!" << std::endl;
#endif
}

void Circle::SetFilled(bool _filled)
{
    mFilled = _filled;
}

void Circle::Initialize(int _numInstances)
{
    const int numSegments = 64; 
    const float radius = 1.0f; 

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    glm::vec3 normal { 0.0f, 0.0f, 1.0f };

    // If filled, add center vertex to create solid circle using triangles
    if (mFilled)
    {
        vertices.push_back({ { 0.0f, 0.0f, 0.0f }, normal, { 0.5f, 0.5f } });
    }
    else// If not filled(Only outline), set draw mode to LineLoop
    {
        mMesh->ChangeDrawMode(DrawMode::LINE_LOOP);
    }

    // Vertices around the circle
    for (int i = 0; i <= numSegments; ++i)
    {
        float angle = (2.0f * glm::pi<float>() * i) / numSegments;
        float x = radius * cos(angle);
        float y = radius * sin(angle);

        glm::vec3 position = { x, y, 0.0f };
        glm::vec2 uv = { (x + 0.5f), (y + 0.5f) };

        vertices.push_back({ position, normal, uv });

        // If not filled, set indices for circumference to be drawn using LineLoop
        if (!mFilled)
        {           
            indices.push_back(i);
        }
    }

    // If filled set triangle indices for filled circle
    if (mFilled)
    {
        for (int i = 1; i <= numSegments; ++i)
        {
            indices.push_back(0);        // Center
            indices.push_back(i);        // Current edge
            indices.push_back(i + 1);    // Next edge
        }
    }

    // Create the mesh
    mMesh->Create(vertices, indices, _numInstances);
}

void Circle::Render(const Ref<ShaderProgram>& _shaderProgram)
{
    mMesh->Render(_shaderProgram);
}

void Circle::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
    mMesh->Render(_shaderProgram, _modelMatrices);
}