/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Scene.cpp
 * Description : Parent class for TerrainRendering and PerlinNoiseGeneration scenes
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Scene.h"

Scene::Scene(std::string _name, int _index):
	mName(_name),
	mIndex(_index)
{
#ifdef _DEBUG
	std::cout << "\nCreated scene named: " + _name << std::endl;
#endif
}

Scene::~Scene()
{
#ifdef _DEBUG
	std::cout << "Deleting scene: " << mName << std::endl;
#endif

#ifdef _DEBUG
	std::cout << "Deleted scene: " << mName << "!" << std::endl;
#endif
}

void Scene::SetName(std::string _name)
{
	mName = _name;
}

std::string Scene::GetName()
{
	return mName;
}

int Scene::GetIndex()
{
	return mIndex;
}