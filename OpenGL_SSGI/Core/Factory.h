/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Factory.h
 * Description : Factory class header to create primitives
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "Base.h"
#include "afx.h"
#include "Node.h"
#include "Quad.h"
#include "FullScreenQuad.h"
#include "Cube.h"
#include "SPHERE.h"
#include "Model.h"

enum PrimitiveType
{
	QUAD,
	FULLSCREENQUAD,
	CUBE,
	SPHERE
	// TODO: Add more types
};

class Factory
{
public:
	static Factory* GetInstance();

	Ref<Node> InstantiatePrimitive(PrimitiveType _primitiveType, std::string _name);
	
	std::pair<Ref<Node>, Ref<Model>> InstantiateObjModel(std::string _filePath, std::string _modelPath, std::string _name, int _numInstances = 1);

	std::pair<Ref<Node>, Ref<Model>> InstantiateGLTFModel(std::string _filePath, std::string _name, int _numInstances = 1);
private:
	static Factory* mInstance;
};