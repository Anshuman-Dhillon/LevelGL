#include "GameMode.h"
#include "imgui.h"

GameMode::GameMode(Scene* s, Camera2D* cam)
    : Mode(s, cam), player(nullptr), playerController(nullptr)
{
    FindPlayer();
}

GameMode::~GameMode() {
    delete playerController;
}

void GameMode::FindPlayer() {
    auto players = scene->FindAllByTag("Player");

    if (!players.empty()) {
        player = players[0];
        playerController = new PlayerController(player, scene);
    }
}

void GameMode::Update(float deltaTime, GLFWwindow* window) {
    if (!player) {
        FindPlayer();
        return;
    }

    // Update player (includes movement and collision)
    playerController->Update(deltaTime, window);

    // Camera follows player
    UpdateCameraFollow(deltaTime);
}

void GameMode::UpdateCameraFollow(float deltaTime) {
    // Smooth camera follow (lerp)
    float smoothSpeed = 5.0f * deltaTime;

    float targetX = player->GetX();
    float targetY = player->GetY();

    float currentX = camera->GetX();
    float currentY = camera->GetY();

    float newX = currentX + (targetX - currentX) * smoothSpeed;
    float newY = currentY + (targetY - currentY) * smoothSpeed;

    camera->SetPosition(newX, newY);
}

void GameMode::Render(Renderer2D& renderer) {
    camera->ApplyToRenderer(renderer);
    scene->RenderAll(renderer);

    // Draw glowing sprites for light objects
    for (const auto& obj : scene->GetObjects()) {
        if (obj->IsLight() && obj->IsActive()) {
            Light& light = obj->GetLight();
            renderer.DrawGlowingSprite(
                obj->GetX(),
                obj->GetY(),
                obj->GetWidth() * 1.5f,
                obj->GetHeight() * 1.5f,
                light.color,
                light.intensity
            );
        }
    }

    // Build lightmap
    Color ambient(0.05f, 0.05f, 0.08f);
    renderer.BeginLightmapPass(ambient);

    for (const auto& obj : scene->GetObjects()) {
        if (obj->IsLight()) {
            Light& light = obj->GetLight();
            int lightLayer = obj->GetLayer();

            std::vector<LineSegment> segments;
            std::vector<ShadowCaster> casters;

            for (const auto& casterObj : scene->GetObjects()) {
                if (casterObj->CastsShadows() && casterObj->GetLayer() >= lightLayer) {
                    auto segs = casterObj->GetShadowSegments();
                    segments.insert(segments.end(), segs.begin(), segs.end());

                    casters.push_back({
                        casterObj->GetX(),
                        casterObj->GetY(),
                        casterObj->GetWidth(),
                        casterObj->GetHeight(),
                        casterObj->GetRotation(),
                        casterObj->GetLayer()
                        });
                }
            }

            renderer.DrawSingleLightWithOcclusion(
                obj->GetX(), obj->GetY(),
                light.radius, light.color,
                light.intensity, 0.05f,
                segments, casters
            );
        }
    }

    renderer.EndLightmapPass();
    renderer.ApplyLightmap(ambient);
}

void GameMode::RenderUI() {
    // this UI is for game mode
    ImGui::Begin("Game");
    ImGui::Text("Mode: GAME");
    ImGui::Text("Press F5 to return to Editor");
    ImGui::Separator();

    if (player) {
        ImGui::Text("Player: (%.0f, %.0f)", player->GetX(), player->GetY());
    }
    else {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "No player found!");
        ImGui::Text("Tag an object as 'Player' in editor");
    }

    ImGui::Separator();
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::End();
}

void GameMode::OnMouseButton(int button, int action, double mouseX, double mouseY) {
    // Game mode doesn't use mouse for now
}

void GameMode::OnScroll(double yOffset) {
    // Game mode doesn't zoom
}

void GameMode::OnKey(int key, int action) {
    // Handle game-specific keys (pause, inventory, etc.)
}