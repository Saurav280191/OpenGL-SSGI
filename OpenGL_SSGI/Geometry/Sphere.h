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
#include "GameObject.h"

class Sphere : public GameObject
{
public:
	Sphere(std::string _name);
	~Sphere();

	void Initialize(int _numInstances = 0) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices) override;
private:
	
};