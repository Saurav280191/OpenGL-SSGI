/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Node.h
 * Description : Node class header to manage transform for a GameObject and hierarchy
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Base.h"
#include "GameObject.h"

class Node
{
public:
	Node();
	~Node();

	void Initialize();
	void Update(float _deltaTime);
	void Render(const Ref<ShaderProgram>& _shaderProgram);
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices);
	void Delete();

	void AddChild(Node* _node);
	void RemoveChild(Node* _node);
	
	void AttachGameObject(const Ref<GameObject>& _gameObject);
	void DetachGameObject();

	Transform& GetTransform();
	const Ref<GameObject>& GetAttachedGameObject();
private:
	Node* mParentNode;					// Can have a parent
	std::vector<Node*> mChildren;		// Can have children nodes
	Transform mTransform;				// Will have a Transform
	Ref<GameObject> mAttachedGameObject;	// Can have a GameObject
};