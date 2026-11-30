/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Factory.cpp
 * Description : Factory class source to create primitives
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Factory.h"

Factory* Factory::mInstance = nullptr;

Factory* Factory::GetInstance()
{
	if (!mInstance)
		mInstance = new Factory();

	return mInstance;
}

Ref<Node> Factory::InstantiatePrimitive(PrimitiveType _primitiveType, std::string _name)
{
	Ref<Node> node = CreateRef<Node>();
	Ref<GameObject> gameObject = nullptr;

	switch (_primitiveType)
	{
		case PrimitiveType::QUAD:
		{
			gameObject = CreateRef<Quad>(_name);
		}
		break;

		case PrimitiveType::FULLSCREENQUAD:
		{
			gameObject = CreateRef<FullScreenQuad>(_name);
		}
		break;

		case PrimitiveType::CUBE:
		{
			gameObject = CreateRef<Cube>(_name);
		}
		break;

		case PrimitiveType::SPHERE:
		{
			gameObject = CreateRef<Sphere>(_name);
		}
		break;

		// TODO: Add more case for more primitive types
	}
	
	gameObject->Initialize();
	node->AttachGameObject(gameObject);
	return node;
}

std::pair<Ref<Node>, Ref<Model>> Factory::InstantiateObjModel(std::string _filePath, std::string _modelPath, std::string _name, int _numInstances)
{
	Ref<Node> modelNode = CreateRef<Node>();

	Ref<Model> model = CreateRef<Model>(_name);
	model->LoadObj(_filePath, _modelPath, _numInstances);

	modelNode->AttachGameObject(model);

	return std::pair<Ref<Node>, Ref<Model>>(modelNode, model);
}

std::pair<Ref<Node>, Ref<Model>> Factory::InstantiateGLTFModel(std::string _filePath, std::string _name, int _numInstances)
{
	Ref<Node> modelNode = CreateRef<Node>();

	Ref<Model> model = CreateRef<Model>(_name);
	model->LoadGLTF(_filePath, _numInstances);

	modelNode->AttachGameObject(model);

	return std::pair<Ref<Node>, Ref<Model>>(modelNode, model);
}