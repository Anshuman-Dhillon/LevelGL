#pragma once
#include <vector>
#include "../Gameplay/GameObject.h"
#include "../Gameplay/Scene.h"
#include "Renderer2D.h"
#include "Shader.h"

class Lighting {
private:
    Shader* lightShader;
    Shader* shadowShader;

public:
    Lighting();
    ~Lighting();

    // Called once per frame in GameMode
    void RenderLighting(Scene& scene, const Renderer2D& renderer);

private:
    void RenderLight(GameObject* light, const Scene& scene);
    void RenderShadows(GameObject* light, const std::vector<GameObject*>& shadowCasters);
};