/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Lines.h
 * Description : Header to create Lines mesh
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "GameObject.h"

class Lines : public GameObject
{
public:
	Lines(std::string _name);
	~Lines();

	void Initialize(int _numInstances = 1) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices) override;

	// Adds points for lines
	void AddPoint(glm::vec3 _point);
	// Sets all the point for lines at once
	void SetPoints(std::vector<glm::vec3>& _points);
	
	void SetLinePoint(int _i, glm::vec3 _position);

	// Sets new vertices and indices for the Lines mesh
	void UpdateMesh(int _numInstances = 1);

	void ClearPoints();
private:
	std::vector<glm::vec3> mPoints;
};