/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Utility.h
 * Description : Helper class
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include <random>

// Header for windows file explorer
#include <commdlg.h>

// Header for filesystem
#include <filesystem>  // C++ 17 needed

namespace Utility
{
	// Return the transformation matrix
	inline glm::mat4 GetTransform(glm::vec3& _pos, const glm::quat& _rotation, const glm::vec3& _scale)
	{
		glm::mat4 translationMatrix = glm::translate(glm::mat4(1.0f), _pos);
		// Convert quaternion to Matrix4x4	
		glm::mat4 rotationMatrix = glm::toMat4(_rotation);
		glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), _scale);

		return translationMatrix * rotationMatrix * scaleMatrix;
	}

	// Returns the rotation matrix to look towards target
	inline glm::mat4 GetLookatAtRotationMatrix(const glm::vec3& _objPos, const glm::vec3& _targetPos, const glm::vec3& _up)
	{
		glm::vec3 forward = glm::normalize(_targetPos - _objPos);
		glm::vec3 right = glm::normalize(glm::cross(_up, forward));
		glm::vec3 newUp = glm::cross(forward, right);

		glm::mat4 rotationMatrix(1.0f);
		rotationMatrix[0] = glm::vec4(right, 0.0f);
		rotationMatrix[1] = glm::vec4(newUp, 0.0f);
		rotationMatrix[2] = glm::vec4(-forward, 0.0f);
		rotationMatrix[3] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

		return rotationMatrix;
	}

	// Returns linearly interpolated float value
	inline float Lerp(float _a, float _b, float _t)
	{
		return _a + (_b - _a) * _t;
	}

	// Returns linearly interpolated vec3 value
	inline glm::vec3 Lerp(const glm::vec3& _a, const glm::vec3& _b, float _t)
	{
		return _a + (_b - _a) * _t;
	}

	// Returns a random int value
	inline int GetRandomInt(int _min, int _max)
	{
		// Random engine using the default random device
		std::random_device rd;
		std::default_random_engine engine(rd());

		// Distribution in the range
		std::uniform_int_distribution<int> dist(_min, _max);

		return dist(engine);
	}

	// Returns a random float value
	inline float GetRandomFloat(float _min, float _max)
	{
		// Random engine using the default random device
		std::random_device rd;
		std::default_random_engine engine(rd());


		// Distribution in the range
		std::uniform_real_distribution<float> dist(_min, _max);

		return dist(engine);
	}

	// Returns a random vec3 value
	inline glm::vec3 GetRandomColor(float min = 0.0f, float max = 1.0f) 
	{
		return glm::vec3(
			GetRandomFloat(min, max),
			GetRandomFloat(min, max),
			GetRandomFloat(min, max)
		);
	}

	// Returns a random point in circle
	inline glm::vec2 GetRandomPointInCircle(glm::vec2 _center, float _radius)
	{
		float randAngle = GetRandomFloat(0, 360);
		float randAngleRad = glm::radians(randAngle);
		float randDistFromCenter = GetRandomFloat(0, _radius);

		glm::vec2 randPos = _center + glm::vec2(glm::cos(randAngleRad) * randDistFromCenter, glm::sin(randAngleRad));
		return randPos;
	}

	// Return Vec3 between 0.0 to 1.0
	inline glm::vec3 GetRandomNormalizedVec3() 
	{
		return glm::vec3(
			GetRandomFloat(0.0f, 1.0f),
			GetRandomFloat(0.0f, 1.0f),
			GetRandomFloat(0.0f, 1.0f) 
		);
	}


	// Returns RotatedVector
	inline glm::vec2 GetRotatedVector(glm::vec2 _vec, float _rotateAngle)
	{
		float rotateAngleInRad = glm::radians(_rotateAngle);

		return glm::vec2(
			_vec.x * cos(rotateAngleInRad) - _vec.y * sin(rotateAngleInRad),
			_vec.x * sin(rotateAngleInRad) + _vec.y * cos(rotateAngleInRad)
		);
	}

	// Returns CatmullRom spline points
	inline glm::vec2 CatmullRom(const glm::vec2& _p0, const glm::vec2& _p1, const glm::vec2& _p2, const glm::vec2& _p3, float _t)
	{
		return 0.5f * (
			(2.0f * _p1) +
			(-_p0 + _p2) * _t +
			(2.0f * _p0 - 5.0f * _p1 + 4.0f * _p2 - _p3) * _t * _t +
			(-_p0 + 3.0f * _p1 - 3.0f * _p2 + _p3) * _t * _t * _t
			);
	}

	// Ray Sphere Intersection
	inline bool CheckIntersection(glm::vec3 _rayOrigin, glm::vec3 _rayDir, glm::vec3 _spherePos, float _sphereRadius)
	{
		glm::vec3 L = _spherePos - _rayOrigin;
		float tca = glm::dot(L, _rayDir);
		float d2 = glm::dot(L, L) - tca * tca;

		if (d2 <= _sphereRadius * _sphereRadius)
			return true;
		else
			return false;
	}

	// Returns the absolute filepath for relativePath
	inline std::string GetAbsolutePath(const std::string& _relativePath)
	{
		std::filesystem::path absPath = std::filesystem::absolute(_relativePath);
		return absPath.string();
	}

	// Helper function to open window to pick a file 
	inline std::string OpenFileDialog(const char* _filter)
	{
		char filename[MAX_PATH] = "";

		OPENFILENAMEA ofn;
		ZeroMemory(&ofn, sizeof(ofn));

		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = nullptr;
		ofn.lpstrFilter = _filter;
		ofn.lpstrFile = filename;
		ofn.nMaxFile = MAX_PATH;
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

		if (GetOpenFileNameA(&ofn))
		{
			return std::string(filename);
		}

		return "";
	}

	inline void AlignItemWithWindowCenterHorizontally(const char* _label)
	{
		ImVec2 textSize = ImGui::CalcTextSize(_label);
		float padding = ImGui::GetStyle().FramePadding.x * 2.0f;
		float itemWidth = textSize.x + padding;

		ImGui::SetCursorPosX((ImGui::GetWindowWidth() - itemWidth) * 0.5f);
	}
}
