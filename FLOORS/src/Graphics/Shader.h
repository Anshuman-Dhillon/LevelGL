#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>

class Shader {
private:
	unsigned int programID = 0;
public:
	Shader(const char* vertexShaderSource, const char* fragmentShaderSource);
	~Shader();

	void use() const noexcept;
	unsigned int GetProgramID() const noexcept;
	void SetInt(const std::string& name, int value);
	void SetFloat(const std::string& name, float value);
	void SetMat4(const std::string& name, const float* matrix);
	void SetVec2(const std::string& name, float x, float y) const;
	void SetVec3(const std::string& name, float x, float y, float z) const;
	void SetVec4(const std::string& name, float x, float y, float z, float w) const;
	void SetBool(const std::string& name, bool value) const;
};