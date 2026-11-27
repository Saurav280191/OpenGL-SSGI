/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Node.cpp
 * Description : Node class source to manage transform for a GameObject and hierarchy
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Node.h"

Node::Node():
	mParentNode(nullptr),
	mChildren({}),
	mAttachedGameObject(nullptr)
{
	
}

Node::~Node()
{
#ifdef _DEBUG
	std::cout << "Deleting Node" << std::endl;
#endif

	for (Node* child : mChildren)
	{
		delete child;
	}

	mChildren.clear();

#ifdef _DEBUG
	std::cout << "Deleted Node" << std::endl;
#endif
}

void Node::Initialize()
{
#ifdef _DEBUG
	std::cout << "Node Initialized" << std::endl;
#endif
}

void Node::Update(float _deltaTime)
{
	// Update the attached gameObject
	if (mAttachedGameObject)
	{
		if (mAttachedGameObject->IsActive())
		{
			mTransform.Update(_deltaTime);
			
			if (mParentNode)
			{
				mTransform.mWorldMatrix = mParentNode->mTransform.mWorldMatrix * mTransform.mLocalMatrix;
			}
			else
			{
				mTransform.mWorldMatrix = mTransform.mLocalMatrix;
			}
		}
	}

	// Update children
	for (Node* child : mChildren)
	{
		child->Update(_deltaTime);
	}
}

void Node::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	// Render attached gameObject
	if (mAttachedGameObject)
	{
		if (mAttachedGameObject->IsActive())
		{
			// Disable instancing in shader
			_shaderProgram->SetInt("u_EnableInstancing", 0);

			// Only pass modelMatrix if there is a single instance
			_shaderProgram->SetMat4("u_ModelMatrix", mTransform.mWorldMatrix);

			mAttachedGameObject->Render(_shaderProgram);
		}
	}

	// Render children
	for (Node* child : mChildren)
	{
		child->Render(_shaderProgram);
	}
}

void Node::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	// Render attached gameObject
	if (mAttachedGameObject)
	{
		if (mAttachedGameObject->IsActive())
		{
			// Enable instancing in shader
			_shaderProgram->SetInt("u_EnableInstancing", 1);

			mAttachedGameObject->Render(_shaderProgram, _modelMatrices);
		}
	}

	// Render children
	for (Node* child : mChildren)
	{
		child->Render(_shaderProgram);
	}
}

void Node::Delete()
{
	for (Node* child : mChildren) 
	{
		delete child;
	}

	mChildren.clear();
}

void Node::AddChild(Node* _node)
{
	_node->mParentNode = this;
	mChildren.push_back(_node);
}

void Node::RemoveChild(Node* _node)
{
	auto it = std::find(mChildren.begin(), mChildren.end(), _node);
	
	if (it != mChildren.end()) 
	{
		mChildren.erase(it);
	}
}

void Node::AttachGameObject(const Ref<GameObject>& _gameObject)
{
	mAttachedGameObject = _gameObject;
}

void Node::DetachGameObject()
{
#ifdef _DEBUG
	assert(mAttachedGameObject);
#endif

	mAttachedGameObject = nullptr;
}

Transform& Node::GetTransform()
{
	return mTransform;
}

const Ref<GameObject>& Node::GetAttachedGameObject()
{
	return mAttachedGameObject;
}
