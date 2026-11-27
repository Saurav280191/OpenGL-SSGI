/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Sphere.h
 * Description : Header to create Sphere mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Mesh.h"
#include "Transform.h"
#include "Texture.h"

class Sphere 
{
public:
	Sphere();
	~Sphere();

	void Initialize(int _numInstances = 1);
	void Update(float _deltaTime);
	void Render(const Ref<ShaderProgram>& _shaderProgram);
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices);
	void Delete();

	void SetColor(float _r, float _g, float _b);

	Mesh* GetMesh();
	Transform* GetTransform();

	void SetActive(bool _active);
	bool IsActive();
private:
	Mesh mMesh;				// Mesh
	Transform mTransform;	// Transform 
	bool mActive;			// Update and Render only get called when mActive is true
};