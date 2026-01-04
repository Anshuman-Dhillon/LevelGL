#pragma once
#include "Mode.h"
#include "../Gameplay/Components/PlayerController.h"

class GameMode : public Mode {
private:
    GameObject* player;
    PlayerController* playerController;

public:
    GameMode(Scene* s, Camera2D* cam);
    ~GameMode();

    void Update(float deltaTime, GLFWwindow* window) override;
    void Render(Renderer2D& renderer) override;
    void RenderUI() override;

    void OnMouseButton(int button, int action, double mouseX, double mouseY) override;
    void OnScroll(double yOffset) override;
    void OnKey(int key, int action) override;

private:
    void FindPlayer();  // Find object tagged "Player"
    //void UpdatePlayerMovement(float deltaTime, GLFWwindow* window);
    void UpdateCameraFollow(float deltaTime);
};