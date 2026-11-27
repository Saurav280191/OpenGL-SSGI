/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Application.cpp
 * Description : Single class to Create and maintain application
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Application.h"
#include "SceneManager/SceneManager.h"

#include "Quad.h"
#include "Cube.h"

Application* Application::mInstance = nullptr;
bool Application::mWireframeModeEnabled = false;
bool Application::mCursorHidden = false;
bool Application::mMsaaEnabled = false;

Ref<DeferredRenderingScene> Application::mDeferredRenderingScene = nullptr;

Application* Application::GetInstance()
{
	if (!mInstance)
		mInstance = new Application();

	return mInstance;
}

int Application::Initialize()
{
	mApplicationDir = std::filesystem::current_path();

	// Initializing GLFW and setting the version to 4.6 with compatibility profile
	glfwInit();
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	
	// Set GLFW Samples to 4 for MSAA
	//glfwWindowHint(GLFW_SAMPLES, 4);
	
	// Don't allow maximizing
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	// Create a GLFW controlled context window
	mWindowWidth = 1920;
	mWindowHeight = 1080;
	mWindowPtr = glfwCreateWindow(mWindowWidth, mWindowHeight, "SSGI_Demo", NULL, NULL);

	if (!mWindowPtr)
	{
		std::cout << "GLFW failed to initialize properly. Terminating program." << std::endl;
		system("pause");

		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(Application::GetInstance()->GetWindowPtr());
	// Control V-Sync
	glfwSwapInterval(mVSync);

	// initialize GLEW to populate OpenGL function pointers
	if (glewInit() != GLEW_OK)
	{
		std::cout << "GLEW failed to initialize properly. Terminating program." << std::endl;
		system("pause");

		glfwTerminate();
		return -1;
	}

	// Initialize ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	// Setup ImGui backends
	ImGui_ImplGlfw_InitForOpenGL(mWindowPtr, true);
	ImGui_ImplOpenGL3_Init("#version 460");

	// Sets the color fo the window for when the buffer is cleared
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// Maps the range of the window size to NDC(-1 -> 1)
	glViewport(0, 0, mWindowWidth, mWindowHeight);
	
	// Enable Depth test
	glEnable(GL_DEPTH_TEST);
	
	// Enable face culling 
	glEnable(GL_CULL_FACE);
	// Specify which face to cull
	glCullFace(GL_BACK);
	// Define the vertex winding order
	glFrontFace(GL_CCW);

	// Enable changing point size
	glEnable(GL_PROGRAM_POINT_SIZE);
	
	// Enable Blending
	glEnable(GL_BLEND);
	// Set Blending Mode To 1 - Alpha Of Source Color Vector
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Enable MSAA
	glEnable(GL_MULTISAMPLE);
	mMsaaEnabled = true;

	// Set up window size callback for adjusting Viewport
	glfwSetWindowSizeCallback(mWindowPtr, SetWindowSize);

	// Set the key callback function
	glfwSetKeyCallback(mWindowPtr, KeyCallback);

	// Set the mouse callback function
	glfwSetMouseButtonCallback(mWindowPtr, MousePressCallback);
	
	// Set the mouse scroll callback function
	glfwSetScrollCallback(mWindowPtr, MouseScrollCallback);

	// Initialize scene manager
	SceneManager::GetInstance()->Initialize();

	// Load Deferred Rendering Scene
	LoadDeferredRenderingScene();

	return 0;
}

void Application::Update()
{
	// Process input and window events
	glfwPollEvents();

	// Controls
	ProcessInput();

	// Update current elapsed time
	mCurrentElapsedTime = static_cast<float>(glfwGetTime());

	// Calculate Delta time
	mDeltaTime = mCurrentElapsedTime - mLastElapsedTime;

	// Update level
	SceneManager::GetInstance()->Update(mDeltaTime);

	// Store last elapsed time for deltaTime calculation
	mLastElapsedTime = mCurrentElapsedTime;

	// Clear the screen at the start of the frame
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Render all the objects
	Render();

	// Swap buffers to present the frame
	glfwSwapBuffers(mWindowPtr);
}

void Application::Render()
{
	// Render global element from scene manager and the current scene
	SceneManager::GetInstance()->Render();	

	// Render UI using ImGui
	SceneManager::GetInstance()->RenderGUI();

	// Disable Shader
	glUseProgram(0);
}

void Application::LoadDeferredRenderingScene()
{	
	// 1. Change camera properties for Deferred Rendering.
	if (SceneManager::GetInstance()->GetDefaultCamera())
	{
		//SceneManager::GetInstance()->GetDefaultCamera()->SetPosition(17.0f, 6.5f, -6.5f);
		//SceneManager::GetInstance()->GetDefaultCamera()->SetEulerAngles(-10.0f, 50.0f, 0.0f);

		//SceneManager::GetInstance()->GetDefaultCamera()->MoveTo(glm::vec3(17.0f, 6.5f, -6.5f));
		//SceneManager::GetInstance()->GetDefaultCamera()->RotateTo(glm::vec3(-10.0f, 50.0f, 0.0f));
	}

	// 2. Initialize Deferred Rendering scene.
	mDeferredRenderingScene = CreateRef<DeferredRenderingScene>("Deferred Rendering Scene", 1);
	mDeferredRenderingScene->Initialize();

	// 3. Set Deferred Rendering scene as current scene.
	SceneManager::GetInstance()->SetCurrentScene(mDeferredRenderingScene);
}

void Application::FlushCurrentScene()
{
	Ref<Scene> currentScene = SceneManager::GetInstance()->GetCurrentScene();

	if (currentScene)
	{
		LightManager::GetInstance()->Delete();
		SceneManager::GetInstance()->SetCurrentScene(nullptr);
	}
}

void Application::ProcessInput()
{
	// Close window for pressing Escape
	if (glfwGetKey(mWindowPtr, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(mWindowPtr, true);
	}

	// Input for scene
	SceneManager::GetInstance()->Input(mWindowPtr, mDeltaTime);
}

void Application::SetWindowSize(GLFWwindow* _window, int _width, int _height)
{
#ifdef _DEBUG
	assert(mInstance);
#endif

	mInstance->mWindowWidth = _width;
	mInstance->mWindowHeight = _height;

#ifdef _DEBUG
	std::cout << "Window size changes to: " << _width << ", " << _height << std::endl;
#endif

	// Maps the range of the window size to NDC(-1 -> 1)
	glViewport(0, 0, _width, _height);
}

void Application::KeyCallback(GLFWwindow* _window, int _key, int _scancode, int _action, int _mods)
{
#ifdef _DEBUG
	assert(mInstance);
#endif
	
	// Toggle Wireframe Mode
	if (_key == GLFW_KEY_GRAVE_ACCENT && _action == GLFW_PRESS)
	{
		if (!mWireframeModeEnabled)
		{
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			std::cout << "Wireframe Mode Enabled\n";
			mWireframeModeEnabled = true;
		}
		else
		{
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			std::cout << "Wireframe Mode Disabled\n";
			mWireframeModeEnabled = false;
		}
	}
	
	// Toggle MSAA
	if (_key == GLFW_KEY_M && _action == GLFW_PRESS)
	{
		mMsaaEnabled = !mMsaaEnabled;
		
		if(mMsaaEnabled)
			glEnable(GL_MULTISAMPLE);
		else
			glDisable(GL_MULTISAMPLE);
	}

	// KeyCallback for scene objects
	SceneManager::GetInstance()->KeyCallback(_key, _action);
}

void Application::MousePressCallback(GLFWwindow* _window, int _button, int _action, int _mods)
{
	// If not on an ImGui element
	if (!ImGui::GetIO().WantCaptureMouse)
	{
		if (_button == GLFW_MOUSE_BUTTON_LEFT && _action == GLFW_PRESS)
		{
			double mouseX, mouseY;
			glfwGetCursorPos(_window, &mouseX, &mouseY);

			int screenWidth, screenHeight;
			glfwGetWindowSize(_window, &screenWidth, &screenHeight);

			SceneManager::GetInstance()->MousePressCallback(mouseX, mouseY);
		}

		if (_button == GLFW_MOUSE_BUTTON_LEFT && _action == GLFW_RELEASE)
		{
			SceneManager::GetInstance()->MouseReleaseCallback();
		}
	}

	// Set ImGui mouse callback
	ImGui_ImplGlfw_MouseButtonCallback(_window, _button, _action, _mods);
}

void Application::MouseScrollCallback(GLFWwindow* _window, double _xOffset, double _yOffset)
{
	SceneManager::GetInstance()->MouseScrollCallback(_xOffset, _yOffset);
}

bool Application::IsWireframeModeEnabled()
{
	return mWireframeModeEnabled;
}

#pragma region Function to set and get deferred rendering status 

bool Application::IsDeferredRenderingEnabled()
{
	return mDeferredRenderingEnabled;
}

void Application::EnableDeferredRendering()
{
	mDeferredRenderingEnabled = true;
}

void Application::DisableDeferredRendering()
{
	mDeferredRenderingEnabled = false;
}

#pragma endregion

std::string Application::GetApplicationDir()
{
	return mApplicationDir.string();
}

void Application::UpdateVSync()
{
	glfwMakeContextCurrent(mWindowPtr);

	while (glGetError() != GL_NO_ERROR) {}

	int interval = mVSync ? 1 : 0;	
	glfwSwapInterval(mVSync);

	// Check for GL error
	GLenum err = glGetError();
	if (err != GL_NO_ERROR) 
	{
		std::cout << "glfwSwapInterval error: " << err << std::endl;
	}
	else 
	{
		std::cout << "VSync set to " << interval << std::endl;
	}
}

GLFWwindow* Application::GetWindowPtr()
{
	return mWindowPtr;
}

int Application::GetWindowWidth()
{
	return mWindowWidth;
}

int Application::GetWindowHeight()
{
	return mWindowHeight;
}

float Application::GetAspectRatio()
{
	return (float)mWindowWidth / (float)mWindowHeight;
}

float Application::GetDeltaTime()
{
	return mDeltaTime;
}

double Application::GetElapsedTime()
{
	return glfwGetTime();
}

bool Application::IsRunning()
{
	if (!mWindowPtr)
		return false;

	return !glfwWindowShouldClose(mWindowPtr);
}

void Application::Cleanup()
{
	// Delete scenes
	SceneManager::GetInstance()->Delete();

	// Destroy window and terminate application
	glfwDestroyWindow(mWindowPtr);
	glfwTerminate();
}