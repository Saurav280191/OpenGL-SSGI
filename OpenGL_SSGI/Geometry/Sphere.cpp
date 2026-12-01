/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Sphere.cpp
 * Description : Source to create Sphere mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Sphere.h"

Sphere::Sphere(std::string _name):
    GameObject(_name)
{
    mMesh = new Mesh();
}

Sphere::~Sphere()
{
#ifdef _DEBUG
	std::cout << "Destoying Circle!\n";
#endif
}

void Sphere::Initialize(int _numInstances)
{
    const int numLatitude = 32;
    const int numLongitude = 64;
    const float radius = 1.0f;

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    for (int lat = 0; lat <= numLatitude; ++lat)
    {
        float theta = lat * glm::pi<float>() / numLatitude;  // [0, PI]
        float sinTheta = sin(theta);
        float cosTheta = cos(theta);

        for (int lon = 0; lon <= numLongitude; ++lon)
        {
            float phi = lon * 2.0f * glm::pi<float>() / numLongitude;  // [0, 2PI]
            float sinPhi = sin(phi);
            float cosPhi = cos(phi);

            float x = cosPhi * sinTheta;
            float y = cosTheta;
            float z = sinPhi * sinTheta;

            glm::vec3 position = radius * glm::vec3(x, y, z);
            glm::vec3 normal = glm::normalize(position);
            glm::vec2 uv = {
                static_cast<float>(lon) / numLongitude,
                static_cast<float>(lat) / numLatitude
            };

            vertices.push_back({ position, normal, uv });
        }
    }

    // Create indices
    for (int lat = 0; lat < numLatitude; ++lat)
    {
        for (int lon = 0; lon < numLongitude; ++lon)
        {
            int current = lat * (numLongitude + 1) + lon;
            int next = current + numLongitude + 1;

            indices.push_back(current);
            indices.push_back(next);
            indices.push_back(current + 1);

            indices.push_back(current + 1);
            indices.push_back(next);
            indices.push_back(next + 1);
        }
    }

    mMesh->ComputeTangents(vertices, indices);
    mMesh->Create(vertices, indices, _numInstances);
}

void Sphere::Render(const Ref<ShaderProgram>& _shaderProgram)
{
    mMesh->Render(_shaderProgram);
}

void Sphere::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
    mMesh->Render(_shaderProgram, _modelMatrices);
}