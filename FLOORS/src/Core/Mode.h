#pragma once

#include "../Gameplay/Scene.h"
#include "Camera.h"
#include "../Graphics/Renderer2D.h"
#include <GLFW/glfw3.h>

class Mode {
protected:
    Scene* scene;
    Camera2D* camera;

public:
    Mode(Scene* s, Camera2D* cam) : scene(s), camera(cam) {}
    virtual ~Mode() = default;

    // Called every frame
    virtual void Update(float deltaTime, GLFWwindow* window) = 0;
    virtual void Render(Renderer2D& renderer) = 0;
    virtual void RenderUI() = 0;  // ImGui

    // Input events
    virtual void OnMouseButton(int button, int action, double mouseX, double mouseY) = 0;
    virtual void OnScroll(double yOffset) = 0;
    virtual void OnKey(int key, int action) = 0;
};