#include "PlayerController.h"
#include "../../Physics/CollisionSystem.h"
#include <cmath>

PlayerController::PlayerController(GameObject* p, Scene* s)
    : player(p), scene(s), moveSpeed(300.0f), flashlightAngle(0.0f)
{
}

void PlayerController::Update(float deltaTime, GLFWwindow* window) {
    if (!player || !player->IsActive()) return;

    HandleMovement(deltaTime, window);
    UpdateFlashlightDirection(window);
}

void PlayerController::HandleMovement(float deltaTime, GLFWwindow* window) {
    float speed = moveSpeed * deltaTime;

    float currentX = player->GetX();
    float currentY = player->GetY();
    float newX = currentX;
    float newY = currentY;

    // Input
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        newY += speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        newY -= speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        newX -= speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        newX += speed;

    // Only move if no collision
    std::vector<GameObject*> allObjects;
    for (const auto& obj : scene->GetObjects()) {
        allObjects.push_back(obj.get());
    }

    if (!CollisionSystem::HandleCollision(player, newX, newY, allObjects)) {
        player->SetPosition(newX, newY);
    }
}

void PlayerController::UpdateFlashlightDirection(GLFWwindow* window) {
    // Get mouse position
    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    // Convert to world space (TODO: use Camera2D::ScreenToWorld)
    // For now, simple conversion
    float playerScreenX = player->GetX();
    float playerScreenY = player->GetY();

    // Calculate angle from player to mouse
    float dx = mouseX - playerScreenX;
    float dy = mouseY - playerScreenY;

    flashlightAngle = atan2(dy, dx);
}