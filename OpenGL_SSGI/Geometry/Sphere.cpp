/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Sphere.cpp
 * Description : Source to create Sphere mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Sphere.h"

Sphere::Sphere():
    mActive(true)
{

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

    // Send data to mesh
    mMesh.ComputeTangents(vertices, indices);
    mMesh.Create(vertices, indices, _numInstances);
}

void Sphere::Update(float _deltaTime)
{
    if (mActive)
    {
        mTransform.Update(_deltaTime);
    }
}

void Sphere::Render(const Ref<ShaderProgram>& _shaderProgram)
{
    if (mActive)
    {
        // Pass model matrix to shader
        _shaderProgram->SetMat4("u_ModelMatrix", mTransform.GetModelMatrix());
        mMesh.Render(_shaderProgram);
    }
}

void Sphere::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
    mMesh.Render(_shaderProgram, _modelMatrices);
}

void Sphere::Delete()
{
	mMesh.Delete();
}

void Sphere::SetColor(float _r, float _g, float _b)
{
    mMesh.GetMaterial()->SetAlbedoColor(_r, _g, _b);
}

Mesh* Sphere::GetMesh()
{
	return &mMesh;
}

Transform* Sphere::GetTransform()
{
    return &mTransform;
}

void Sphere::SetActive(bool _active)
{
    mActive = _active;
}

bool Sphere::IsActive()
{
    return mActive;
}