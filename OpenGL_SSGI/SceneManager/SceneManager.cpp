#include "SceneManager.h"
#include "Utility.h"
#include "Application.h"
#include "TextureManager.h"
#include "LightManager.h"

#define NUM_INSTANCES 1000

SceneManager* SceneManager::mInstance = nullptr;

SceneManager* SceneManager::GetInstance()
{
	if (!mInstance)
		mInstance = new SceneManager();

	return mInstance;
}

void SceneManager::SetCurrentScene(const Ref<Scene>& _scene)
{
	mCurrentScene = _scene;
}

void SceneManager::Initialize()
{
	// Set default values for global variables
	{
		mSelectedCameraModeFromDropDown = 1;
		mManipulateOperation = ImGuizmo::OPERATION::TRANSLATE;
		mManipulateMode = ImGuizmo::MODE::LOCAL;
	}

	// Set default camera
	mDefaultCameraPtr = CreateRef<PerspectiveCamera>();

	if (mCurrentScene)
	{
		mCurrentScene->Initialize();
	}
}

void SceneManager::Update(float _deltaTime)
{
	SceneManager::GetInstance()->GetDefaultCamera()->Update(_deltaTime);

	// Update transforms for current scene
	if (mCurrentScene)
	{
		mCurrentScene->Update(_deltaTime);
	}
}

void SceneManager::Render()
{
	// Render current scene
	if(mCurrentScene)
	{
		mCurrentScene->Render(mDefaultCameraPtr);
	}
}

void SceneManager::RenderGUI()
{
	// Start a new ImGui frame
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	ImGuizmo::BeginFrame();

	// ImGuizmo
	if (LightManager::GetInstance()->GetSelectedLightIndex() != -1)
		{
			// Setup the gizmo viewport size
			ImGuizmo::SetRect(0, 0, (float)Application::GetInstance()->GetWindowWidth(), (float)Application::GetInstance()->GetWindowHeight());

			// Model matrix from the selected light position
			glm::mat4 model = LightManager::GetInstance()->GetSelectedLightModelMatrix();

			// Call ImGuizmo to manipulate the model matrix
			ImGuizmo::Manipulate(glm::value_ptr(mDefaultCameraPtr->GetViewMatrix()),
				glm::value_ptr(mDefaultCameraPtr->GetProjectionMatrix()),
				mManipulateOperation, mManipulateMode, glm::value_ptr(model));

			// Update selected light position
			if (ImGuizmo::IsUsing())
			{
				glm::vec3 translation, eulerAngles, scale;

				ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(model),
					glm::value_ptr(translation),
					glm::value_ptr(eulerAngles),
					glm::value_ptr(scale));

				// Update light position
				LightManager::GetInstance()->UpdateSelectedLightTransform(translation, eulerAngles);
			}
		}

	// Properties GUI
	ImGui::SetNextWindowPos(ImVec2(Application::GetInstance()->GetWindowWidth() - 300.0f, 0));
	ImGui::SetNextWindowSize(ImVec2(300, 250));

	ImGui::Begin("Game Settings", nullptr, ImGuiWindowFlags_NoResize);
	{
		ImGui::Separator();
		ImGui::Text("			CONTROLS");
		ImGui::Separator();
		ImGui::Text("Arrow Keys       : Move Free Camera");
		ImGui::Text("Space/LeftShift  : Adjust Height");
		ImGui::Text("RightMouseButton : Rotate");

		ImGui::Text("\n");
		ImGui::Separator();

		ImGui::Text("			  STATS");
		ImGui::Separator();
		
		ImGui::Text("%.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
		ImGui::Text("V-Sync");
		ImGui::SameLine();
		ImGui::Spacing();
		ImGui::SameLine();
		
		if (ImGui::Checkbox("##V-Sync", &Application::GetInstance()->mVSync))
		{
			Application::GetInstance()->UpdateVSync();
		}

		ImGui::Separator();
	}
	ImGui::End();
	
	{
		/*ImGui::SetNextWindowPos(ImVec2(0.0f, Application::GetInstance()->GetWindowHeight() - 300.0f));
		ImGui::SetNextWindowSize(ImVec2(300, 300));
		ImGui::Begin("Object Properties", nullptr, ImGuiWindowFlags_NoResize);

		ImGui::Text("Albedo Map");
		ImGui::SameLine();
		ImGui::Checkbox("##AlbedoMap", &mAlbedoMapActive);

		ImGui::Text("Normal Map");
		ImGui::SameLine();
		ImGui::Checkbox("##NormalMap", &mNormalMapActive);

		ImGui::Text("Roughness Map");
		ImGui::SameLine();
		ImGui::Checkbox("##RoughnessMap", &mRoughnessMapActive);

		ImGui::Text("Metallic Map");
		ImGui::SameLine();
		ImGui::Checkbox("##MetallicMap", &mMetallicMapActive);

		ImGui::Text("Ambient Occlusion Map");
		ImGui::SameLine();
		ImGui::Checkbox("##AmbientOcclusionMap", &mAoMapActive);

		ImGui::Text("Normal Strength");
		ImGui::SliderFloat("##Normal Strength", &mNormalStrength, 0.0f, 10.0f);

		ImGui::Text("Metallic Strength");
		ImGui::SliderFloat("##Metallic Strength", &mMetallicStrength, 0.0f, 1.0f);

		ImGui::Text("Roughness Strength");
		ImGui::SliderFloat("##Roughness Strength", &mRoughnessStrength, 0.0f, 1.0f);

		ImGui::Text("Ambient-Occlusion Strength");
		ImGui::SliderFloat("##Ambient-Occlusion Strength", &mAoStrength, 0.0f, 1.0f);

		ImGui::Text("Exposure");
		ImGui::SliderFloat("##Exposure Strength", &mExposure, 0.5f, 2.2f);

		ImGui::Text("Roughness");
		ImGui::SliderFloat("##Roughness", &mRoughness, 0.0f, 1.0f);

		ImGui::Text("Metallic");
		ImGui::SliderFloat("##Metallic", &mMetallic, 0.0f, 1.0f);

		ImGui::End();*/
	}

	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(ImVec2(300, Application::GetInstance()->GetWindowHeight() * 0.4f));
	// Renders ImGui elements to select and manipulate light params
	ImGui::Begin("Light Properties", nullptr, ImGuiWindowFlags_NoResize);
	ImVec2 lightWindowSize = ImGui::GetWindowSize();
	LightManager::GetInstance()->RenderGui();
	ImGui::End();

	//ImGui::SetNextWindowPos(ImVec2(0, lightWindowSize.y));
	//ImGui::SetNextWindowSize(ImVec2(300, Application::GetInstance()->GetWindowHeight() - lightWindowSize.y));
		
	// Render current scene's GUI
	if (mCurrentScene)
	{
		mCurrentScene->RenderGui(mDefaultCameraPtr);
	}

	// Render ImGui
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void SceneManager::Delete()
{
	// Delete Lights
	LightManager::GetInstance()->Delete();
}

void SceneManager::Input(GLFWwindow* _window, float _deltaTime)
{
	mDefaultCameraPtr->Input(_window, _deltaTime);

	if (mCurrentScene)
	{
		mCurrentScene->Input(_window, _deltaTime);
	}
}

void SceneManager::KeyCallback(int _key, int _action)
{
	// Key inputs for Camera Mode
	{
		//if (_key == GLFW_KEY_TAB && _action == GLFW_PRESS)
		//{
		//	if (mSelectedCameraModeFromDropDown == CameraMode::ORBIT)
		//		mDefaultCameraPtr->ToggleOrbiting();
		//}

		//// V to switch between Free and Orbit camera modes
		//if (_key == GLFW_KEY_V && _action == GLFW_PRESS)
		//{
		//	if (mSelectedCameraModeFromDropDown == (int)CameraMode::FREE)
		//	{
		//		mDefaultCameraPtr->ChangeMode(CameraMode::ORBIT);
		//		mSelectedCameraModeFromDropDown = (int)CameraMode::ORBIT;
		//	}
		//	else
		//	{
		//		mDefaultCameraPtr->ChangeMode(CameraMode::FREE);
		//		mSelectedCameraModeFromDropDown = (int)CameraMode::FREE;
		//	}
		//}
	}

	// Key inputs for Manipulator
	{
		// Toggle between Rotation and Translation operation for manipulator  
		if (_key == GLFW_KEY_R && _action == GLFW_PRESS)
		{
			if (mManipulateOperation == ImGuizmo::OPERATION::ROTATE)
				mManipulateOperation = ImGuizmo::OPERATION::TRANSLATE;
			else if (mManipulateOperation == ImGuizmo::OPERATION::TRANSLATE)
				mManipulateOperation = ImGuizmo::OPERATION::ROTATE;
		}

		// Toggle between Local and World mode for manipulator  
		if (_key == GLFW_KEY_T && _action == GLFW_PRESS)
		{
			if (mManipulateMode == ImGuizmo::MODE::LOCAL)
				mManipulateMode = ImGuizmo::MODE::WORLD;
			else if (mManipulateMode == ImGuizmo::MODE::WORLD)
				mManipulateMode = ImGuizmo::MODE::LOCAL;

		}
	}

	LightManager::GetInstance()->KeyCallback(_key, _action);
	
	if (mCurrentScene)
	{
		mCurrentScene->KeyCallback(_key, _action);
	}
}

void SceneManager::MousePressCallback(double _mouseX, double _mouseY)
{
	if (mCurrentScene)
	{
		mCurrentScene->MousePressCallback(_mouseX, _mouseY);
	}

	// Raycast Intersection For Selecting Lights
	{
		float x = (2.0f * (float)_mouseX) / Application::GetInstance()->GetWindowWidth() - 1.0f;
		float y = 1.0f - (2.0f * (float)_mouseY) / Application::GetInstance()->GetWindowHeight();

		glm::vec4 rayStartClip = glm::vec4(x, y, -1.0f, 1.0f);
		glm::vec4 rayEndClip = glm::vec4(x, y, 1.0f, 1.0f);

		glm::mat4 invVP = glm::inverse(mDefaultCameraPtr->GetProjectionMatrix() * mDefaultCameraPtr->GetViewMatrix());

		glm::vec4 rayStartWorld = invVP * rayStartClip;
		rayStartWorld /= rayStartWorld.w;

		glm::vec4 rayEndWorld = invVP * rayEndClip;
		rayEndWorld /= rayEndWorld.w;

		glm::vec3 rayOrigin = glm::vec3(rayStartWorld);
		glm::vec3 rayDir = glm::normalize(glm::vec3(rayEndWorld - rayStartWorld));

		LightManager::GetInstance()->PickLights(rayOrigin, rayDir);
	}
}

void SceneManager::MouseReleaseCallback()
{
	if (mCurrentScene)
		mCurrentScene->MouseReleaseCallback();
}

void SceneManager::MouseScrollCallback(double _xOffset, double _yOffset)
{
	mDefaultCameraPtr->Zoom(static_cast<float>(-_yOffset * 300.0f));
}
