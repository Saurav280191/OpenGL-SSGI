/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Screenshot.cpp
 * Description : Saves the current frame (without UI) as a PNG in the Screenshots folder
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Screenshot.h"
#include "afx.h"
#include "stb_image_write.h"

#include <filesystem>
#include <ctime>
#include <vector>

void SaveScreenshot(int _width, int _height)
{
	std::filesystem::create_directories("Screenshots");

	std::time_t now = std::time(nullptr);
	std::tm localTime;
	localtime_s(&localTime, &now);

	char name[64];
	std::strftime(name, sizeof(name), "Screenshots/SSGI_%Y%m%d_%H%M%S.png", &localTime);

	std::vector<unsigned char> pixels(_width * _height * 3);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
	glReadBuffer(GL_BACK);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, _width, _height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

	stbi_flip_vertically_on_write(1);
	stbi_write_png(name, _width, _height, 3, pixels.data(), _width * 3);
}