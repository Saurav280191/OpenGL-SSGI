#pragma once
#include "afx.h"
#include "Scene.h"
// Header for loading texture from path
#include "Texture.h"
#include "Camera/PerspectiveCamera.h"

// Headers for Geometry
#include "Quad.h"
#include "Cube.h"
#include "Cylinder.h"
#include "Circle.h"
#include "Lines.h"
#include "Sphere.h"
#include "Model.h"

#include "LightManager.h"
#include "Factory.h"

class SceneManager
{
public:
	static SceneManager* GetInstance();

	void SetCurrentScene(const Ref<Scene>& _scene);
	const Ref<Scene>& GetCurrentScene() const { return mCurrentScene; }

	// Initializes shaders and default camera
	void Initialize();
	void Update(float _deltaTime);
	// Renders global elements and current scene
	void Render();
	// Renders GUI
	void RenderGUI();

	void Delete();

	// Input for level objects
	void Input(GLFWwindow* _window, float _deltaTime);
	// Key callback function. Gets called from Application class.
	void KeyCallback(int _key, int _action);
	// Mouse press callback function. Gets called from Application class.
	void MousePressCallback(double _mouseX, double _mouseY);
	// Mouse release callback function. Gets called from Application class.
	void MouseReleaseCallback();
	// Mouse Scroll Callback
	void MouseScrollCallback(double _xOffset, double _yOffset);

	const Ref<Camera>& GetDefaultCamera() const { return mDefaultCameraPtr; }

	bool mAlbedoMapActive = true;
	bool mNormalMapActive = true;
	bool mRoughnessMapActive = true;
	bool mMetallicMapActive = true;
	bool mAoMapActive = true;

	float mNormalStrength = 1.0f;
	float mMetallicStrength = 1.0f;
	float mRoughnessStrength = 1.0f;
	float mAoStrength = 1.0f;
	float mExposure = 2.2f;
	float mRoughness = 1.0f;
	float mMetallic = 0.0f;

private:
	int mSelectedCameraModeFromDropDown = 0;	// For ImGui drop-down

	static SceneManager* mInstance;

	// Map of scenes added to scene manager
	std::unordered_map<std::string, Scene*> mScenes = {};
	
	Ref<Scene> mCurrentScene = nullptr;

	ImGuizmo::OPERATION mManipulateOperation = ImGuizmo::OPERATION::ROTATE;	// Translate or Rotate
	ImGuizmo::MODE mManipulateMode = ImGuizmo::MODE::LOCAL;					// Local or World

	// Default camera instance
	Ref<Camera> mDefaultCameraPtr = nullptr;
	
	bool mShowGui = true;
};