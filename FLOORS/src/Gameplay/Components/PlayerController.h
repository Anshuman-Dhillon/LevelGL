#pragma once
#include "../GameObject.h"
#include "../Scene.h"
#include <GLFW/glfw3.h>

class PlayerController {
private:
    GameObject* player;
    Scene* scene;

    float moveSpeed;
    float flashlightAngle;  // Direction player is facing

public:
    PlayerController(GameObject* player, Scene* scene);

    void Update(float deltaTime, GLFWwindow* window);

    float GetFlashlightAngle() const { return flashlightAngle; }

private:
    void HandleMovement(float deltaTime, GLFWwindow* window);
    void UpdateFlashlightDirection(GLFWwindow* window);
};