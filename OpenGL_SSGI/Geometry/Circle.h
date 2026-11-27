/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Circle.h
 * Description : Header to create Circle mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "GameObject.h"

class Circle : public GameObject
{
public:
	Circle(std::string _name);
	~Circle();

	void SetFilled(bool _filled);

	void Initialize(int _numInstances = 1) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices) override;
private:
	bool mFilled;
};