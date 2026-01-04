#include "EditorMode.h"
#include "../Graphics/TextureManager.h"
#include <filesystem>
#include <algorithm>
#include "imgui.h"

namespace fs = std::filesystem;

EditorMode::EditorMode(Scene* s, Camera2D* cam)
    : Mode(s, cam), isPanning(false), lastMouseX(0), lastMouseY(0),
    currentMouseX(0), currentMouseY(0), window(nullptr),
    showSaveAsPopup(false), showLoadPopup(false)
{
    strcpy_s(sceneNameBuf, "Untitled");
    gizmo = new Gizmo(camera);
}

EditorMode::~EditorMode() {
    delete gizmo;
}

void EditorMode::Update(float deltaTime, GLFWwindow* window) {
    HandleCameraControls(deltaTime, window);
}

void EditorMode::HandleCameraControls(float deltaTime, GLFWwindow* window) {
    // Camera pan speed (scales with zoom - move slower when zoomed in)
    float panSpeed = 400.0f * deltaTime / camera->GetZoom();

    // Keyboard controls
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera->Move(0, panSpeed);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera->Move(0, -panSpeed);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera->Move(-panSpeed, 0);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera->Move(panSpeed, 0);
}

void EditorMode::Render(Renderer2D& renderer) {
    camera->ApplyToRenderer(renderer);
    scene->RenderAll(renderer);

    // FIRST: Draw glowing light source objects themselves (visible neon effect)
    for (const auto& obj : scene->GetObjects()) {
        if (obj->IsLight() && obj->IsActive()) {
            Light& light = obj->GetLight();

            // Draw bright colored core where the light source is
            float coreSize = std::max(obj->GetWidth(), obj->GetHeight()) * 1.2f;

            renderer.DrawQuad(
                nullptr,
                obj->GetX(),
                obj->GetY(),
                coreSize,
                coreSize,
                0.0f,
                1.0f,
                1.0f,
                Color(
                    light.color.r * light.intensity * 1.5f,
                    light.color.g * light.intensity * 1.5f,
                    light.color.b * light.intensity * 1.5f,
                    1.0f
                )
            );
        }
    }

    // THEN: Build lightmap with actual light spread
    Color ambient(0.05f, 0.05f, 0.05f);
    renderer.BeginLightmapPass(ambient);

    for (const auto& obj : scene->GetObjects()) {
        if (obj->IsLight() && obj->IsActive()) {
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
                light.intensity, 0.0f,
                segments, casters
            );
        }
    }

    renderer.EndLightmapPass();
    renderer.ApplyLightmap(ambient);

    // Draw gizmo and selection outline on top of everything
    if (scene->GetSelectedObject()) {
        gizmo->RenderSelectionOutline(renderer);
        gizmo->RenderGizmo(renderer);
    }
}

void EditorMode::RenderUI() {
    RenderMenuBar();
    RenderToolbar();
    RenderSceneHierarchy();
    RenderPropertiesPanel();
    RenderStatsPanel();
}

void EditorMode::RenderMenuBar() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New Scene")) {
                scene->Clear();
                scene->SetName("Untitled");
                gizmo->SetTarget(nullptr);
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Save Scene", "Ctrl+S")) {
                if (scene->GetName() == "Untitled") {
                    showSaveAsPopup = true;
                }
                else {
                    scene->SaveToFile("scenes/" + scene->GetName() + ".json");
                }
            }

            if (ImGui::MenuItem("Save Scene As...")) {
                showSaveAsPopup = true;
            }

            if (ImGui::MenuItem("Load Scene...", "Ctrl+O")) {
                showLoadPopup = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Mode")) {
            ImGui::Text("Press F5 to switch to Game Mode");
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    // Save popup
    if (showSaveAsPopup) {
        ImGui::OpenPopup("Save Scene As");
        showSaveAsPopup = false;
    }

    if (ImGui::BeginPopupModal("Save Scene As", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter scene name:");
        ImGui::InputText("##scenename", sceneNameBuf, 256);

        ImGui::Separator();

        if (ImGui::Button("Save", ImVec2(120, 0))) {
            std::string name = sceneNameBuf;
            if (!name.empty()) {
                scene->SetName(name);
                scene->SaveToFile("scenes/" + name + ".json");
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // Load popup
    if (showLoadPopup) {
        ImGui::OpenPopup("Load Scene");
        showLoadPopup = false;
    }

    if (ImGui::BeginPopupModal("Load Scene", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Select a scene to load:");

        ImGui::BeginChild("SceneList", ImVec2(300, 200), true);

        if (fs::exists("scenes")) {
            for (const auto& entry : fs::directory_iterator("scenes")) {
                std::string filename = entry.path().filename().string();
                std::string displayName = filename.substr(0, filename.find_last_of('.'));

                if (ImGui::Selectable(displayName.c_str())) {
                    scene->LoadFromFile("scenes/" + filename);
                    gizmo->SetTarget(nullptr);
                    ImGui::CloseCurrentPopup();
                }
            }
        }

        ImGui::EndChild();

        if (ImGui::Button("Cancel", ImVec2(-1, 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void EditorMode::RenderToolbar() {
    ImGui::Begin("Toolbar");

    ImGui::Text("Transform Mode:");

    GizmoMode currentMode = gizmo->GetMode();

    if (ImGui::RadioButton("Move (Q)", currentMode == GizmoMode::TRANSLATE)) {
        gizmo->SetMode(GizmoMode::TRANSLATE);
    }

    if (ImGui::RadioButton("Scale (E)", currentMode == GizmoMode::SCALE)) {
        gizmo->SetMode(GizmoMode::SCALE);
    }

    if (ImGui::RadioButton("Rotate (R)", currentMode == GizmoMode::ROTATE)) {
        gizmo->SetMode(GizmoMode::ROTATE);
    }

    ImGui::Separator();

    ImGui::Text("Shortcuts:");
    ImGui::BulletText("Q - Move tool");
    ImGui::BulletText("E - Scale tool");
    ImGui::BulletText("R - Rotate tool");
    ImGui::BulletText("Middle Mouse - Pan camera");
    ImGui::BulletText("Mouse Wheel - Zoom");

    ImGui::End();
}

void EditorMode::RenderSceneHierarchy() {
    ImGui::Begin("Scene Hierarchy");

    for (const auto& obj : scene->GetObjects()) {
        bool isSelected = (scene->GetSelectedObject() == obj.get());
        std::string label = "[L" + std::to_string(obj->GetLayer()) + "] " + obj->GetName();

        if (ImGui::Selectable(label.c_str(), isSelected)) {
            scene->SetSelectedObject(obj.get());
            gizmo->SetTarget(obj.get());
        }
    }

    ImGui::Separator();

    if (ImGui::Button("Add Object", ImVec2(-1, 0))) {
        GameObject* newObj = scene->AddObject();
        scene->SetSelectedObject(newObj);
        gizmo->SetTarget(newObj);
    }

    ImGui::End();
}

void EditorMode::RenderPropertiesPanel() {
    ImGui::Begin("Properties");

    GameObject* selected = scene->GetSelectedObject();
    if (selected) {
        // Name
        char nameBuf[256];
        strcpy_s(nameBuf, selected->GetName().c_str());
        if (ImGui::InputText("Name", nameBuf, 256)) {
            selected->SetName(nameBuf);
        }

        // Tag
        char tagBuf[256];
        strcpy_s(tagBuf, selected->GetTag().c_str());
        if (ImGui::InputText("Tag", tagBuf, 256)) {
            selected->SetTag(tagBuf);
        }

        ImGui::Separator();

        // Transform
        float pos[2] = { selected->GetX(), selected->GetY() };
        if (ImGui::DragFloat2("Position", pos, 1.0f)) {
            selected->SetPosition(pos[0], pos[1]);
        }

        float size[2] = { selected->GetWidth(), selected->GetHeight() };
        if (ImGui::DragFloat2("Size", size, 1.0f, 10.0f, 5000.0f)) {
            selected->SetSize(size[0], size[1]);
        }

        float rot = selected->GetRotation();
        if (ImGui::SliderFloat("Rotation", &rot, 0.0f, 360.0f)) {
            selected->SetRotation(rot);
        }

        //UI layer
        int layer = selected->GetLayer();
        if (ImGui::SliderInt("Layer", &layer, 0, 10)) {
            selected->SetLayer(layer);
        }

        ImGui::Separator();

        // Texture
        std::vector<std::string> textures;
        if (fs::exists("assets")) {
            for (const auto& entry : fs::directory_iterator("assets")) {
                textures.push_back(entry.path().filename().string());
            }
        }

        std::string currentTex = selected->GetTexturePath();
        const char* preview = currentTex.empty() ? "None" : currentTex.c_str();

        if (ImGui::BeginCombo("Texture", preview)) {
            if (ImGui::Selectable("None", currentTex.empty())) {
                selected->SetTexture(nullptr);
                selected->SetTexturePath("");
            }

            for (const auto& texName : textures) {
                bool isSelected = (texName == currentTex);
                if (ImGui::Selectable(texName.c_str(), isSelected)) {
                    Texture* tex = TextureManager::GetInstance().Load("assets/" + texName);
                    selected->SetTexture(tex);
                    selected->SetTexturePath("assets/" + texName);
                }
            }
            ImGui::EndCombo();
        }

        if (selected->GetTexture()) {
            ImGui::SameLine();
            ImTextureID texID = (ImTextureID)(intptr_t)selected->GetTexture()->GetTextureID();
            ImGui::Image(texID, ImVec2(64, 64), ImVec2(0, 1), ImVec2(1, 0));
        }

        float tiling[2] = { selected->GetTilingX(), selected->GetTilingY() };
        if (ImGui::DragFloat2("Tiling", tiling, 0.1f, 0.1f, 20.0f)) {
            selected->SetTiling(tiling[0], tiling[1]);
        }

        Color col = selected->GetColor();
        float color[4] = { col.r, col.g, col.b, col.a };
        if (ImGui::ColorEdit4("Color", color)) {
            selected->SetColor(Color(color[0], color[1], color[2], color[3]));
        }

        ImGui::Separator();

        // Properties
        bool active = selected->IsActive();
        if (ImGui::Checkbox("Active", &active)) {
            selected->SetActive(active);
        }

        bool collision = selected->CanCollide();
        if (ImGui::Checkbox("Can Collide", &collision)) {
            selected->SetCollision(collision);
        }

        bool shadows = selected->CastsShadows();
        if (ImGui::Checkbox("Casts Shadows", &shadows)) {
            selected->SetCastsShadows(shadows);

            // Auto-generate shadow geometry when enabled
            if (shadows) {
                selected->GenerateBoxShadow();
            }
        }
        ImGui::Text("Shadow Segments: %zu", selected->GetShadowSegments().size());

        ImGui::Separator();
        ImGui::Text("Light Component");

        bool isLight = selected->GetLight().enabled;
        if (ImGui::Checkbox("Is Light Source", &isLight)) {
            selected->GetLight().enabled = isLight;
        }

        if (isLight) {
            Light& light = selected->GetLight();

            float color[3] = { light.color.r, light.color.g, light.color.b };
            if (ImGui::ColorEdit3("Light Color", color)) {
                light.color = Color(color[0], color[1], color[2], 1.0f);
            }

            ImGui::DragFloat("Radius", &light.radius, 5.0f, 10.0f, 1000.0f);
            ImGui::SliderFloat("Intensity", &light.intensity, 0.0f, 2.0f);
        }

        ImGui::Separator();

        if (ImGui::Button("Delete Object", ImVec2(-1, 0))) {
            scene->RemoveObject(selected);
            gizmo->SetTarget(nullptr);
        }
    }
    else {
        ImGui::Text("No object selected");
    }

    ImGui::End();
}

void EditorMode::RenderStatsPanel() {
    ImGui::Begin("Stats");
    ImGui::Text("Mode: EDITOR");
    ImGui::Separator();
    ImGui::Text("Scene: %s", scene->GetName().c_str());
    ImGui::Text("Objects: %zu", scene->GetObjectCount());
    ImGui::Separator();
    ImGui::Text("Camera: (%.0f, %.0f)", camera->GetX(), camera->GetY());
    ImGui::Text("Zoom: %.2fx", camera->GetZoom());
    ImGui::Separator();
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Text("Frame: %.2fms", 1000.0f / ImGui::GetIO().Framerate);
    ImGui::End();
}

void EditorMode::ShowLightingDebug(Renderer2D& renderer,
    const std::vector<LineSegment>& segments,
    const std::vector<ShadowCaster>& casters,
    GameObject* lightObj) {
    ImGui::Begin("Lighting Debug");

    // Global Stats
    ImGui::Text("=== GLOBAL STATS ===");
    ImGui::Text("Total Lights: %d", debugLightsProcessed);
    ImGui::Text("Total Shadow Segments: %d", debugTotalSegments);
    ImGui::Text("Total Shadow Casters: %d", debugTotalCasters);
    ImGui::Separator();

    // Per-Light Stats
    if (lightObj) {
        ImGui::Text("=== FIRST LIGHT DETAILS ===");
        ImGui::Text("Light: %s (Layer %d)", lightObj->GetName().c_str(), lightObj->GetLayer());
        ImGui::Text("Position: (%.0f, %.0f)", lightObj->GetX(), lightObj->GetY());
        ImGui::Text("Radius: %.0f", lightObj->GetLight().radius);
        ImGui::Text("Segments for this light: %zu", segments.size());
        ImGui::Text("Casters for this light: %zu", casters.size());
    }
    ImGui::Separator();

    // All Scene Objects
    ImGui::Text("=== ALL SCENE OBJECTS ===");
    for (const auto& obj : scene->GetObjects()) {
        bool isCaster = obj->CastsShadows();
        ImGui::Text("[L%d] %s - Shadow:%s Segs:%zu",
            obj->GetLayer(),
            obj->GetName().c_str(),
            isCaster ? "YES" : "NO",
            obj->GetShadowSegments().size());
    }
    ImGui::Separator();

    // Lightmap Visualization
    ImGui::Text("=== LIGHTMAP BUFFER ===");
    ImTextureID texID = (ImTextureID)(intptr_t)renderer.GetLightmapTexture();
    ImGui::Image(texID, ImVec2(320, 200), ImVec2(0, 1), ImVec2(1, 0));

    ImGui::Separator();

    // Segment Details
    if (ImGui::CollapsingHeader("Shadow Segment Details")) {
        for (size_t i = 0; i < segments.size(); i++) {
            const auto& seg = segments[i];
            ImGui::Text("Seg %zu: (%.1f,%.1f) -> (%.1f,%.1f)",
                i, seg.x1, seg.y1, seg.x2, seg.y2);
        }
    }

    // Caster Details
    if (ImGui::CollapsingHeader("Caster Details")) {
        for (size_t i = 0; i < casters.size(); i++) {
            const auto& c = casters[i];
            ImGui::Text("Caster %zu: Pos(%.0f,%.0f) Size(%.0f,%.0f) Layer:%d",
                i, c.x, c.y, c.width, c.height, c.layer);
        }
    }

    ImGui::End();
}

void EditorMode::HandleObjectPicking(float worldX, float worldY) {
    // Check if clicking on an object
    GameObject* clickedObject = nullptr;

    // Iterate in reverse layer order (top to bottom)
    std::vector<GameObject*> sortedObjects;
    for (const auto& obj : scene->GetObjects()) {
        sortedObjects.push_back(obj.get());
    }
    std::sort(sortedObjects.begin(), sortedObjects.end(),
        [](GameObject* a, GameObject* b) {
            return a->GetLayer() > b->GetLayer();
        });

    for (GameObject* obj : sortedObjects) {
        if (!obj->IsActive()) continue;  // Skip inactive objects

        float objX = obj->GetX();
        float objY = obj->GetY();
        float hw = obj->GetWidth() * 0.5f;
        float hh = obj->GetHeight() * 0.5f;

        if (worldX >= objX - hw && worldX <= objX + hw &&
            worldY >= objY - hh && worldY <= objY + hh) {
            clickedObject = obj;
            break;
        }
    }

    if (clickedObject) {
        scene->SetSelectedObject(clickedObject);
        gizmo->SetTarget(clickedObject);
    }
    else {
        // Clicked on empty space - deselect
        scene->SetSelectedObject(nullptr);
        gizmo->SetTarget(nullptr);
    }
}

void EditorMode::OnMouseButton(int button, int action, double mouseX, double mouseY) {
    // Don't process if ImGui wants the mouse
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }

    // Get actual window size for coordinate conversion
    int windowWidth, windowHeight;
    if (window) {
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
    }
    else {
        // Fallback to camera's stored dimensions
        windowWidth = (int)camera->GetViewWidth();
        windowHeight = (int)camera->GetViewHeight();
    }

    // Adjust mouse coordinates if window size differs from camera view size
    float adjustedMouseX = mouseX * (camera->GetViewWidth() / windowWidth);
    float adjustedMouseY = mouseY * (camera->GetViewHeight() / windowHeight);

    // Convert screen to world coordinates
    float worldX, worldY;
    camera->ScreenToWorld(adjustedMouseX, adjustedMouseY, worldX, worldY);

    // Middle mouse button for panning
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS) {
            isPanning = true;
            lastMouseX = mouseX;
            lastMouseY = mouseY;
        }
        else if (action == GLFW_RELEASE) {
            isPanning = false;
        }
        return;  // Don't process further for middle mouse
    }

    // Left click handling
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            // Check if clicking on gizmo first
            if (gizmo->IsMouseOverGizmo(worldX, worldY)) {
                // Let gizmo handle it
                gizmo->OnMouseButton(button, action, worldX, worldY);
            }
            else {
                // Try to pick an object
                HandleObjectPicking(worldX, worldY);
            }
        }
        else if (action == GLFW_RELEASE) {
            // Always let gizmo handle release (to stop dragging)
            gizmo->OnMouseButton(button, action, worldX, worldY);
        }
    }
}

void EditorMode::OnMouseMove(double mouseX, double mouseY) {
    // Don't process if ImGui wants the mouse
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }

    currentMouseX = mouseX;
    currentMouseY = mouseY;

    // Get actual window size for coordinate conversion
    int windowWidth, windowHeight;
    if (window) {
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
    }
    else {
        windowWidth = (int)camera->GetViewWidth();
        windowHeight = (int)camera->GetViewHeight();
    }

    // Adjust mouse coordinates if window size differs from camera view size
    float adjustedMouseX = mouseX * (camera->GetViewWidth() / windowWidth);
    float adjustedMouseY = mouseY * (camera->GetViewHeight() / windowHeight);

    // Convert to world coordinates
    float worldX, worldY;
    camera->ScreenToWorld(adjustedMouseX, adjustedMouseY, worldX, worldY);

    // Handle gizmo dragging
    gizmo->OnMouseMove(worldX, worldY);

    // Handle camera panning
    if (isPanning) {
        float adjustedLastX = lastMouseX * (camera->GetViewWidth() / windowWidth);
        float adjustedLastY = lastMouseY * (camera->GetViewHeight() / windowHeight);

        float worldLastX, worldLastY;
        camera->ScreenToWorld(adjustedLastX, adjustedLastY, worldLastX, worldLastY);

        float deltaX = worldLastX - worldX;
        float deltaY = worldLastY - worldY;

        camera->Move(deltaX, deltaY);

        lastMouseX = mouseX;
        lastMouseY = mouseY;
    }
}

void EditorMode::OnScroll(double yOffset) {
    // Zoom with mouse wheel
    camera->Zoom((float)yOffset * 0.1f);
}

void EditorMode::OnKey(int key, int action) {
    if (action == GLFW_PRESS) {
        // Gizmo mode shortcuts
        if (key == GLFW_KEY_Q) {
            gizmo->SetMode(GizmoMode::TRANSLATE);
        }
        else if (key == GLFW_KEY_E) {
            gizmo->SetMode(GizmoMode::SCALE);
        }
        else if (key == GLFW_KEY_R) {
            gizmo->SetMode(GizmoMode::ROTATE);
        }
    }
}