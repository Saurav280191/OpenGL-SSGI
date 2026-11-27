#pragma once
#include <iostream>
#include <vector>
#include <unordered_map>

// Include Imgui headers
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

// ImGuizmo header
#include "ImGuizmo/ImGuizmo.h"

// Include before glew and glfw
#include <windows.h>

// Windows and Graphics headers
#include <glew.h>
#include <glfw3.h>

// GLM headers
#define GLM_ENABLE_EXPERIMENTAL
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/type_ptr.hpp>
#include <gtc/quaternion.hpp>
#include <gtx/quaternion.hpp>
#include <gtx/matrix_decompose.hpp>
#include <gtx/matrix_interpolation.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtc/random.hpp>
