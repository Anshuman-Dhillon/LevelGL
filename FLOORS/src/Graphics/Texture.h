#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "stb_image.h"

class Texture {
private:
	unsigned int textureID = 0;
	int width, height, channels;
public:
	Texture(const char* filepath);
	~Texture();

	void Bind(unsigned int slot) const noexcept;
	void Unbind() const noexcept;
	unsigned int GetTextureID() const noexcept;
};