/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Scene.h
 * Description : Parent class for different scenes
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Node.h"
#include "GameObject.h"
#include "Camera/PerspectiveCamera.h"
#include "ShaderLoader.h"

class Scene
{
public:
	Scene(std::string _name, int _index);
	~Scene();

	virtual void Initialize() = 0;
	virtual void Update(float _deltaTime) = 0;
	virtual void Render(const Ref<Camera>& _camera) = 0;
	virtual void RenderGui(const Ref<Camera>& _camera) = 0;
	virtual void RenderSettingsGui() {};

	// Polling input
	virtual void Input(GLFWwindow* _window, float _deltaTime) = 0;
	// Key callback function. Gets called from SceneManager class.
	virtual void KeyCallback(int _key, int _action) = 0;
	// Mouse press callback function. Gets called from SceneManager class.
	virtual void MousePressCallback(double _mouseX, double _mouseY) = 0;
	// Mouse release callback function. Gets called from SceneManager class.
	virtual void MouseReleaseCallback() = 0;

	void SetName(std::string _name);
	std::string GetName();
	int GetIndex();
protected:
	std::string mName;
	int mIndex;
	Node mRootNode;
private:
};