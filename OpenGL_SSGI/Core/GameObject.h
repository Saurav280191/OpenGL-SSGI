/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GameObject.h
 * Description : Manager class for textures
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Transform.h"
#include "Mesh.h"
#include "Texture.h"
#include "ShaderProgram.h"

class GameObject
{
public:
	GameObject(std::string _name);
	virtual ~GameObject();

	// Creates mesh data
	virtual void Initialize(int _numInstances = 0) = 0;
	// Renders mesh
	virtual void Render(const Ref<ShaderProgram>& _shaderProgram) = 0;
	// Renders multiple instances of mesh
	virtual void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices) = 0;
	
	Mesh* GetMesh();
	
	void SetActive(bool _active);
	bool IsActive();
protected:
	std::string mName;		// Will have a Name
	Mesh* mMesh;			// Can have a Mesh
	bool mActive;			// Update and Render only get called when mActive is true
private:
};