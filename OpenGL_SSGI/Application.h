/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Application.h
 * Description : Single class to Create and maintain application
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "ShaderLoader.h"
#include "SceneManager.h"
#include "Camera/OrthographicCamera.h"
#include <time.h>

#include "DeferredRenderingScene.h"

class Application
{
public:
	static Application* GetInstance();
	
	// Returns true, if windows is not closed
	bool IsRunning();

	// Initializes background color, sets Viewport size, and sets up objects
	int Initialize();
	// Update object transformations
	void Update();

	// Handles user input
	void ProcessInput();
	
	// Released allocated resources and cleans up before closing the application
	void Cleanup();

	// Returns GLFW window pointer
	GLFWwindow* GetWindowPtr();

	int GetWindowWidth();
	int GetWindowHeight();

	float GetAspectRatio();
	float GetDeltaTime();
	double GetElapsedTime();

	bool IsWireframeModeEnabled();

#pragma region Function to set and get deferred rendering status 
	bool IsDeferredRenderingEnabled();
	void EnableDeferredRendering();
	void DisableDeferredRendering();
#pragma endregion

	std::string GetApplicationDir();
	
	void UpdateVSync();
	bool mVSync = true;
private:
	static Application* mInstance;		// Application instance

	// Renders all the objects on the screen
	void Render();

	// Loads Deferred Rendering scene
	static void LoadDeferredRenderingScene();

	// Function to flush current scene
	static void FlushCurrentScene();

	// Window resize callback
	static void SetWindowSize(GLFWwindow* _window, int _width, int _height);
	// Key callback
	static void KeyCallback(GLFWwindow* _window, int _key, int _scancode, int _action, int _mods);
	// Mouse click callback
	static void MousePressCallback(GLFWwindow* _window, int _button, int _action, int _mods);
	// Mouse scroll callback
	static void MouseScrollCallback(GLFWwindow* _window, double _xOffset, double _yOffset);
	
	GLFWwindow* mWindowPtr = nullptr;	// GLFW Window Instance
	int mWindowWidth = 1920;			// Window Width
	int mWindowHeight = 1080;			// Window Height
	

	// Variable for deltaTime calculation
	float mCurrentElapsedTime = 0.0f;	// Current Elapsed Time
	float mLastElapsedTime = 0.0f;		// Last Elapsed Time
	float mDeltaTime = 0.0f;			// Delta time

	static bool mCursorHidden;
	static bool mWireframeModeEnabled;
	static bool mMsaaEnabled;

	bool mDeferredRenderingEnabled = false;

	static Ref<DeferredRenderingScene> mDeferredRenderingScene;

	// Used to create absolute path for resource files
	std::filesystem::path mApplicationDir;
};