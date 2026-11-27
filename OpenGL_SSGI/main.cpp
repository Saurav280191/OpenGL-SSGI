/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : main.cpp
 * Description : Source to show GLTF-Model rendering with PBR
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
// Include Common Header
#include "afx.h"
#include "Application.h"

int main()
{
	Application::GetInstance()->Initialize();

	while (Application::GetInstance()->IsRunning())
	{
		Application::GetInstance()->Update();
	}

	// Cleanup before closing application
	Application::GetInstance()->Cleanup();

	return 0;
}