/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GameObject.cpp
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "GameObject.h"

GameObject::GameObject(std::string _name):
	mName(_name),
	mMesh(nullptr),
	mActive(true)
{
	
}

GameObject::~GameObject()
{
#ifdef _DEBUG
	std::cout << "Deleting gameObject named " << mName << std::endl;
#endif

	if (mMesh)
	{
		delete mMesh;
		mMesh = nullptr;
	}

#ifdef _DEBUG
	std::cout << "Deleted gameObject named " << mName << "!" << std::endl;
#endif
}

Mesh* GameObject::GetMesh()
{
	return mMesh;
}

void GameObject::SetActive(bool _active)
{
	mActive = _active;
}

bool GameObject::IsActive()
{
	return mActive;
}